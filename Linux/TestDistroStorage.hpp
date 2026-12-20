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
  test.cmd("CKCfg *dvd_cfg;");
  test.cmd("U0 DvdAnswers(){U8 *p=STD_DISTRO_DVD_CFG;"
           "while (*p) TaskMsg(Fs,NULL,MSG_KEY_DOWN,*p++,0,0);dvd_cfg=KCfgNew;}");
  test.cmd(R"(DvdAnswers;"DVD prompts %d DONE\n",dvd_cfg->boot_drv_let=='T';)");
  test.wait_text("DVD prompts 1 DONE",400);
  test.cmd(R"("DVD config %d DONE\n",NativeKernelConfigFile("::/0000Boot/0000Kernel.BIN.C","B:/Configured.BIN.C",dvd_cfg,Fs->data_heap);)");
  test.wait_text("DVD config 0 DONE");
  test.cmd(R"(KCfgDel(dvd_cfg);"DVD file %d DONE\n",!!FileFind("B:/Configured.BIN.C");)");
  test.wait_text("DVD file 1 DONE");
  std::cout<<"Installed KCfg.HC and packer applied STD_DISTRO_DVD_CFG to the DVD kernel\n";
}

static void VerifyNativeBuildTools(CCharacterGraphicsTest &test,
                                   const fs::path &media)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;DocClear(,1);");
  test.cmd("I64 native_len;U8 *native_data;");
  const auto directory=media.parent_path()/"Compiler/Native";
  constexpr const char *names[]{"NativeLink.BIN","NativeKernelImage.BIN"};
  for (size_t i=0;i<std::size(names);i++) {
    const auto expected=FileRead(directory/names[i]);
    const auto marker="NATIVETOOL"+std::to_string(i)+" ";
    test.cmd((i?std::string("Free(native_data);"):std::string{})+
             "native_data=FileRead(\"::/Compiler/Native/"+names[i]+"\",&native_len);\""+
             marker+R"(%X %X %X\n",native_data,&native_len,&native_data;)");
    const auto fields=test.addresses(marker,{1,8,8});
    const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
    Check(!expected.empty() && size==expected.size() && test.in_memory(fields[0],size),
          "Invalid native build tool extent");
    const auto captured=CaptureGuestFile(test.vm,test.dir/names[i],fields[0],size);
    Check(FileRead(captured)==expected,"Packaged native build tool differs from host image");
  }
  test.cmd("Free(native_data);");
  std::cout<<"Guest read both native build tools under Compiler/Native\n";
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
  Check(bytes == 0x40003d8 && bytes / sizeof(CCacheBlk) * BLK_SIZE == cache,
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
