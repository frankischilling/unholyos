#pragma once

constexpr CTextProbe ata_report_probe{
    "ata-report",  "/ATAReportProbe.HC",         "", "ATA report ",
    "ATA report ", "ATA report 0F 0F 03 0F DONE\n", {}, true};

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
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ATAReportProbe.HC",
                            "ATAReportProbe.HC");
    const auto expected = FileRead(disk);
    CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, disk, true,
                reference);
    vm.Connect();
    if (reference)
      DriveCharacterGraphics(vm, dir, "", true, false, false, false, false,
                             false, false, false, false,
                             std::span(&ata_report_probe, 1));
    else
      CheckBootSourceProbe(vm.Boot(dir / "serial.log"), ata_report_probe, dir);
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
