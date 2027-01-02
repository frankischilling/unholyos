#pragma once

static void VerifyInstalledConfig(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd(R"(ExeFile2("::/Kernel/KCfg.HC.Z");)");
  test.cmd(R"("Packer loaded %d DONE\n",!!Load("::/Compiler/Native/NativeKernelImage.BIN");)");
  test.wait_text("Packer loaded 1 DONE");
  test.cmd("extern I64 NativeKernelConfigFile(U8 *src,U8 *dst,CKCfg *c,CHeapCtrl *heap);");
  test.cmd(R"("Packer entry %d DONE\n",!!&NativeKernelConfigFile;)");
  test.wait_text("Packer entry 1 DONE");
  test.cmd("CKCfg *dvd_cfg;CKCfg *(*dvd_new)();U0 (*dvd_del)(CKCfg *);");
  // A long drive prompt can pan the document past the first letters of
  // the result. Reset the view after KCfgNew has consumed every answer.
  test.cmd("U0 DvdAnswers(){U8 *p=STD_DISTRO_DVD_CFG;"
           "while (*p) TaskMsg(Fs,NULL,MSG_KEY_DOWN,*p++,0,0);dvd_cfg=(*dvd_new)();"
           "DocPut->line_start_col=0;}");
  test.cmd("dvd_new=&KCfgNew;dvd_del=&KCfgDel;");
  auto configure=[&](const std::string &tag) {
    test.cmd("DvdAnswers;\""+tag+R"( prompts %d DONE\n",dvd_cfg->boot_drv_let=='T';)");
    test.wait_text(tag+" prompts 1 DONE",400);
    auto file="B:/"+tag+".BIN.C";
    test.cmd("\""+tag+R"( config %d DONE\n",NativeKernelConfigFile("::/0000Boot/0000Kernel.BIN.C",")"+
             file+R"(",dvd_cfg,Fs->data_heap);)");
    test.wait_text(tag+" config 0 DONE");
    test.cmd(R"((*dvd_del)(dvd_cfg);native_data=FileRead(")"+file+R"(",&native_len);)");
    auto marker=tag+" kernel ";
    test.cmd("\""+marker+R"(%X %X %X\n",native_data,&native_len,&native_data;)");
    auto fields=test.addresses(marker,{1,8,8});
    auto size=ReadPhysical<1>(test.vm,fields[1])[0];
    Check(size && test.in_memory(fields[0],size) && ReadPhysical<1>(test.vm,fields[2])[0]==fields[0],
          "Invalid configured kernel");
    auto bytes=FileRead(CaptureGuestFile(test.vm,test.dir/(tag+".BIN.C"),fields[0],size));
    test.cmd("Free(native_data);");
    return bytes;
  };
  auto original=configure("Configured");
  test.cmd(R"("Prompts loaded %d DONE\n",!!Load("::/Kernel/KCfg.BIN");)");
  test.wait_text("Prompts loaded 1 DONE");
  test.cmd("CHashExport *dvd_entry;");
  test.cmd(R"(dvd_entry=HashFind("KCfgNew",Fs->hash_table,HTT_EXPORT_SYS_SYM);dvd_new=dvd_entry->val;)");
  test.cmd(R"(dvd_entry=HashFind("KCfgDel",Fs->hash_table,HTT_EXPORT_SYS_SYM);dvd_del=dvd_entry->val;)");
  Check(configure("Native")==original,"Native and HolyC prompts produced different DVD kernels");
  std::cout<<"Native and HolyC KCfgNew produced identical DVD kernels with STD_DISTRO_DVD_CFG\n";
}

static void VerifyBootFiles(CCharacterGraphicsTest &test,const fs::path &media)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;DocClear(,1);");
  // Keep each path on one command line. The guest owns the buffer until
  // the host has captured it, even when a read takes several transfers.
  test.cmd("I64 native_len;U8 *native_data=NULL;");
  test.cmd("U0 ReadBoot(I64 i,U8 *name){Free(native_data);"
           "native_data=FileRead(name,&native_len);DocPut->line_start_col=0;"
           R"("BootFile%d %X %X %X\n",i,native_data,&native_len,&native_data;})");
  unsigned next=0;
  auto verify=[&](const std::string &name,const fs::path &source,const fs::path &output) {
    const auto expected=FileRead(source);
    const auto id=std::to_string(next++);
    test.cmd("ReadBoot("+id+",\"::/"+name+"\");");
    const auto fields=test.addresses("BootFile"+id+" ",{1,8,8},600);
    const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
    Check(size && size==expected.size() && test.in_memory(fields[0],size) &&
          ReadPhysical<1>(test.vm,fields[2])[0]==fields[0],
          ("Invalid guest buffer for "+name).c_str());
    auto captured=CaptureGuestFile(test.vm,test.dir/output,fields[0],size);
    Check(FileRead(captured)==expected,("Guest file differs: "+name).c_str());
  };

  VerifySupplementalGuest(verify);
  for (const char *name:{"Compiler/Native/NativeLink.BIN","Compiler/Native/NativeKernelImage.BIN",
                         "Kernel/KCfg.BIN"})
    verify(name,media.parent_path()/name,fs::path(name).filename());
  test.cmd("Free(native_data);native_data=NULL;");
  std::cout<<"Guest read the native build tools and kernel configuration module\n";
}

static void VerifyDistroStorage(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(90s);
  test.cmd("WinMax;DocClear(,1);");
  test.cmd("U8 *boot_cfg=STD_DISTRO_DVD_CFG;");
  test.cmd("CDrv *boot_b=Let2Drv('B');");
  test.cmd(R"("    BOOTRAM %X %X %X\n",boot_b,boot_b->bd,&blkdev;)");
  const auto [dv, bd, globals] = test.addresses(
      "BOOTRAM ", {sizeof(CDrv), sizeof(CBlkDev), sizeof(CBlkDevGlbls)});
  auto field = [&](uint64_t addr) { return ReadPhysical<1>(vm, addr)[0]; };
  const auto first = field(dv + offsetof(CDrv, drv_offset));
  const auto blocks = field(dv + offsetof(CDrv, size));
  const auto ram = field(bd + offsetof(CBlkDev, RAM_dsk));
  const auto last = field(bd + offsetof(CBlkDev, max_blk));
  const auto cache = field(globals + offsetof(CBlkDevGlbls, cache_size));
  const auto root = field(dv + offsetof(CDrv, root_clus));
  const auto data = field(dv + offsetof(CDrv, data_area));
  std::ofstream out(test.dir / "boot-storage.txt");
  out << "RAM B " << first << ' ' << blocks << ' ' << last << ' ' << data << ' '
      << root << "\nCache " << cache << '\n';
  Check(ReadPhysical<1>(vm, bd + offsetof(CBlkDev, type), 'w')[0] == BDT_RAM &&
            ReadPhysical<1>(vm, dv + offsetof(CDrv, fs_type), 'h')[0] ==
                FSt_REDSEA &&
            field(dv + offsetof(CDrv, bd)) == bd &&
            field(bd + offsetof(CBlkDev, drv_offset)) == first,
        "Drive B is not a mounted RedSea RAM drive");
  // Both standard requests at 512 MiB land in the same page bucket.
  Check(first == 88 && last == 0x20000 && first + blocks == last + 1 &&
            data == 120 && root == data + 1 &&
            test.in_memory(ram, (last + 1) * BLK_SIZE),
        "Unexpected drive B geometry at 512 MiB");
  const auto sector = FileRead(CaptureGuestFile(
      vm, test.dir / "ram-boot.bin", ram + first * BLK_SIZE, BLK_SIZE));
  Check(sector[3] == MBR_PT_REDSEA && ReadLE(sector, 510, 2) == 0xaa55 &&
            ReadLE(sector, offsetof(CRedSeaBoot, drv_offset), 8) == first &&
            ReadLE(sector, offsetof(CRedSeaBoot, sects), 8) == blocks &&
            ReadLE(sector, offsetof(CRedSeaBoot, root_clus), 8) == root &&
            ReadLE(sector, offsetof(CRedSeaBoot, bitmap_sects), 8) ==
                data - first,
        "Drive B disagrees with its RedSea boot record");
  test.cmd("I64 boot_space=DrvUnused('B');");
  test.cmd("I64 boot_cache=MSize(blkdev.cache_base);");
  test.cmd(
      R"("    BOOTFREE %X %X %X\n",&boot_space,&boot_cache,boot_cfg;)");
  const auto addr = test.addresses("BOOTFREE ", {8, 8, 64});
  Check(ReadGuestName(vm, addr[2]) == "TB\nScale2Mem(2048,0x40000)\nT \n\n\n\n",
        "Unexpected distribution DVD configuration");
  const auto free = field(addr[0]), bytes = field(addr[1]);
  out << "Free " << free << "\nAllocation " << bytes << '\n';
  const auto payload=0x4000400-sizeof(CMemBlk)-(test.reference ? 16 : sizeof(CMemUsed));
  Check(bytes == payload && bytes / sizeof(CCacheBlk) * BLK_SIZE == cache,
        "Unexpected disk cache at 512 MiB");
  Check(free == (last - root) * BLK_SIZE, "Unexpected free space on drive B");
  test.enter_setup(R"("RAM write %d\n",!!FileWrite("B:/DriveProbe.TXT","RedSea",6);)");
  test.wait_text("RAM write 1");
  test.enter_setup(R"(U8 *boot_s=FileRead("B:/DriveProbe.TXT");)");
  test.enter_setup(R"(Bool boot_ok=boot_s && !StrCmp(boot_s,"RedSea");)");
  test.cmd(R"("    RAM file %d %d\n",boot_ok,boot_space-DrvUnused('B');)");
  test.wait_text("RAM file 1 512");
  test.enter_setup(R"(Free(boot_s);"RAM del %d\n",Del("B:/DriveProbe.TXT");)");
  test.wait_text("RAM del 1");
  test.cmd(R"("    RAM freed %d\n",DrvUnused('B')==boot_space;)");
  test.wait_text("RAM freed 1");
  std::cout << "Verified drive B, RedSea allocation and " << cache
            << " bytes of disk cache\n";
}
