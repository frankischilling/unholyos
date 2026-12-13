#pragma once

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
  test.cmd(R"(FileWrite("B:/DriveProbe.TXT","RedSea",6);)");
  test.cmd(R"(U8 *boot_s=FileRead("B:/DriveProbe.TXT");)");
  test.cmd(R"(Bool boot_ok=!StrCmp(boot_s,"RedSea");)");
  test.cmd(R"("    RAM file %d %d\n",boot_ok,boot_space-DrvUnused('B');)");
  test.wait_text("RAM file 1 512");
  test.cmd(R"(Free(boot_s);Del("B:/DriveProbe.TXT");)");
  test.cmd(R"("    RAM freed %d\n",DrvUnused('B')==boot_space;)");
  test.wait_text("RAM freed 1");
  std::cout << "Verified drive B, RedSea allocation and " << cache
            << " bytes of disk cache\n";
}
