#pragma once

constexpr std::string_view boot_read_exceptions[]{"Drv","Compress"};
constexpr std::string_view ata_mount_exceptions[]{"BlkDev","BlkDev","Drv","BlkDev"};
constexpr std::string_view drive_replacement_exceptions[]{"Drv"};
constexpr std::string_view optical_setup_exceptions[]{"Drv"};
constexpr std::string_view optical_block_exceptions[]{
    "Drv","BlkDev","Drv","Drv","Drv","Drv","Drv","BlkDev","BlkDev"};
constexpr std::string_view boot_write_exceptions[]{"Drv","BlkDev","StrPrint","Drv","BlkDev","StrPrint"};
constexpr CTextProbe ata_report_probes[]{
    {"ata-report", "/ATAReportProbe.HC", "", "ATA report ",
     "ATA report ", "ATA report FF FF 03 0F DONE\n", {}, true},
    {"ata-identify", "/ATAIdentifyProbe.HC", "", "ATA identify ",
     "DONE", "ATA identify 1FF 1F 1F F DONE\n", {}, true},
    {"ata-mount-slots", "/ATAMountSlots.HC", "", "ATA slots ",
     "DONE", "ATA slots FF 1F 3F 1 DONE\n", ata_mount_exceptions, true},
    {"drive-replacement", "/DriveReplacement.HC", "", "Drive replacement ",
     "DONE", "Drive replacement 3F 1F F 1F DONE\n", drive_replacement_exceptions, true},
    {"optical-setup", "/OpticalSetup.HC", "", "Optical setup ",
     "DONE", "Optical setup F 3F 3F 3F 3F 1F DONE\n", optical_setup_exceptions, true},
    {"optical-blocks", "/OpticalBlocks.HC", "", "Optical blocks ",
     "DONE", "Optical blocks FFFFFFFF FF DONE\n", optical_block_exceptions, true},
    {"ata-capacity", "/ATACapacityProbe.HC", "", "ATA capacity ",
     "DONE", "ATA capacity 7F FF F DONE\n", {}, true},
    {"ata-command", "/ATACommandProbe.HC", "", "ATA command ",
     "DONE", "ATA command FFF FF FF 7F DONE\n", {}, true},
    {"ata-poll", "/ATAPoll.HC", "", "ATA polling ",
     "DONE", "ATA polling FFF DONE\n", {}, true},
    {"ata-track", "/ATAPITrackProbe.HC", "", "ATA track ",
     "DONE", "ATA track 3F F DONE\n", {}, true},
    {"boot-dvd-probe", "/BootDVDProbe.HC", "", "DVD identity ",
     "DONE", "DVD identity 1F DONE\n", {}, true},
    {"boot-read", "/BootRead.HC", "", "Boot readers ",
     "DONE", "Boot readers 7F 7F 3 3 DONE\n", boot_read_exceptions, true},
    {"boot-write", "/BootWrite.HC", "", "Boot writes ",
     "DONE", "Boot writes 3FF 3FF DONE\n", boot_write_exceptions, true}};

static int TestATAReport(int argc, char **argv, bool reference)
{
  char temp[] = "/tmp/unholyos-ata-report-XXXXXX";
  if (argc == 4 && !mkdtemp(temp))
    return 1;
  auto dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(temp);
  try {
    if (argc == 5)
      Check(fs::create_directory(dir), "ATA capture directory already exists");
    const auto disk = dir / "owned.img";
    std::ofstream blank(disk, std::ios::binary);
    blank.seekp(4 * 1024 * 1024 - 1);
    blank.put('\0');
    blank.close();
    Check(bool(blank), "Could not create the blank ATA image");
    if (!reference)
      for (const auto &probe:ata_report_probes) {
        const char *name=probe.source+1;
        VerifyHostModuleMedia(argv[3],fs::path("Linux/Fixtures")/name,name);
      }
    const auto expected = FileRead(disk);
    CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, disk, true,
                reference);
    vm.Connect();
    if (reference)
      DriveCharacterGraphics(vm, dir, "", true, false, false, false, false,
                             false, false, false, false,
                             ata_report_probes);
    else {
      const auto output=vm.Boot(dir/"serial.log");
      for (const auto &probe:ata_report_probes)
        CheckBootSourceProbe(output,probe,dir);
    }
    vm.Quit();
    Check(FileRead(disk) == expected, "ATA probe changed the disk");
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
