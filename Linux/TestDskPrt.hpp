#pragma once

constexpr CTextProbe dsk_prt_probe{
    "dsk-prt",       "/DskPrtProbe.HC",        "", "DskPrt 64260 ",
    "DskPrt 64260 ", "DskPrt 64260 0F DONE\n", {}, true};
constexpr CTextProbe dsk_prt_rollback{
    "dsk-prt-rollback", "/DskPrtProbe.HC",           "", "DskPrt rollback ",
    "DskPrt rollback ", "DskPrt rollback 0F DONE\n", {}, true};

static int TestDskPrt(int argc,char **argv,std::string_view mode)
{
  bool reference=mode.ends_with("-reference"),source=mode.ends_with("-source");
  char path[] = "/tmp/unholyos-dsk-prt-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  auto dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    if (argc == 5)
      Check(fs::create_directory(dir), "Disk capture directory already exists");
    constexpr size_t blk = 512, cylinder = 63 * 255, blocks = 4 * cylinder;
    const auto disk = dir / "owned.img";
    std::ofstream blank(disk, std::ios::binary);
    blank.seekp(blocks * blk - 1);
    blank.put('\0');
    blank.close();
    Check(bool(blank), "Could not create the blank ATA image");
    if (!reference)
      VerifyHostModuleMedia(argv[3], source ? "Linux/Fixtures/DskPrtSourceProbe.HC" :
                            "Linux/Fixtures/DskPrtProbe.HC",
                            "DskPrtProbe.HC");
    if (source) {
      VerifyHostModuleMedia(argv[3], "Adam/ABlkDev/DskPrt.HC", "DskPrt.HC", "Adam/ABlkDev");
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DskPrtProbe.HC", "DskPrtProbe.HC",
                            "Linux/Fixtures");
    }

    auto boot = [&](const char *phase, const fs::path &image,
                    const CTextProbe &probe, const fs::path &fault = {}) {
      auto run = dir / phase;
      fs::create_directory(run);
      CMonitor vm(argv[2], argv[3], run, "pc", "512", false, image, true,
                  reference, false, fault);
      vm.Connect();
      if (reference)
        DriveCharacterGraphics(vm, run, "", true, false, false, false, false,
                               false, false, false, false,
                               std::span(&probe, 1));
      else {
        auto output=vm.Boot(run / "serial.log");
        CheckBootSourceProbe(output, probe, run);
        if (std::string_view(phase)!="reboot")
          Check(output.find("to repartition with other operating\n"
                            "until you set block zero to zero\n")!=output.npos,
                "Partition warning differs from DskPrt.HC");
      }
      vm.Quit();
    };
    if (!reference && !source) {
      const auto failure = dir / "failure.img";
      const auto fault = dir / "ebr-error.conf";
      fs::copy_file(disk, failure);
      WriteQemuDiskFault(fault, "write_aio", 3 * cylinder, false);
      boot("rollback", failure, dsk_prt_rollback, fault);
      Check(FileRead(failure) == FileRead(disk),
            "An EBR write failure changed the partition table");
    }
    boot("partition", disk, dsk_prt_probe);
    const auto data = FileRead(disk);
    const size_t ebr = 3 * cylinder * blk, entry = 446;
    Check(data.size() == blocks * blk && ReadLE(data, 510, 2) == 0xAA55 &&
              ReadLE(data, ebr + 510, 2) == 0xAA55,
          "Missing MBR or EBR signature");
    for (size_t i = 0; i < 4; i++) {
      const size_t p = i < 3 ? entry + i * 16 : ebr + entry;
      Check(data[p] == 0x80 && data[p + 1] == (i == 3) &&
                ReadLE(data, p + 2, 2) == 0x101 && data[p + 4] == 0x0B &&
                data[p + 5] == 0xFE && ReadLE(data, p + 6, 2) == 0xFFFF &&
                ReadLE(data, p + 8, 4) == (i < 3 ? i * cylinder + 63 : 63) &&
                ReadLE(data, p + 12, 4) == cylinder - 63,
            "Unexpected FAT32 partition entry");
      const size_t b = (i * cylinder + 63) * blk;
      Check(ReadLE(data, b + 510, 2) == 0xAA55 &&
                ReadLE(data, b + 32, 4) == cylinder - 63,
            "Missing FAT32 boot record");
    }
    const size_t link = entry + 3 * 16;
    Check(data[link] == 0x80 && data[link + 4] == 0x0F &&
              ReadLE(data, link + 8, 4) == 3 * cylinder &&
              ReadLE(data, link + 12, 4) == 0,
          "Unexpected extended partition entry");
    boot("reboot", disk, dsk_prt_probe);
    Check(FileRead(disk) == data, "Cold boot changed the new partition table");
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
