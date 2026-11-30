#pragma once

constexpr CTextProbe ata_whole_probe{
    "ata-whole-device",  "/AtaWholeProbe.HC",     "", "Whole ATA device ",
    "Whole ATA device ", "Whole ATA device 0F\n", {}, true};

static int TestATAWhole(int argc, char **argv, bool reference)
{
  char path[] = "/tmp/unholyos-ata-whole-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  auto dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    if (argc == 5)
      Check(fs::create_directory(dir), "ATA capture directory already exists");
    constexpr size_t blk = 512, blocks = 12000;
    Bytes image(blk * blocks);
    image[3 * blk] = 0x42;
    image[4 * blk - 1] = 0x81;
    const auto disk = dir / "owned.img";
    std::ofstream out(disk, std::ios::binary);
    out.write(reinterpret_cast<const char *>(image.data()), image.size());
    out.close();
    Check(bool(out), "Could not create the blank ATA image");
    if (!reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/AtaWholeProbe.HC",
                            "AtaWholeProbe.HC");
    std::fill(image.end() - blk, image.end(), 0xA5);
    for (const char *phase : {"write", "reboot"}) {
      auto run = dir / phase;
      fs::create_directory(run);
      CMonitor vm(argv[2], argv[3], run, "pc", "512", false, disk, true,
                  reference);
      vm.Connect();
      if (reference)
        DriveCharacterGraphics(vm, run, "", true, false, false, false, false,
                               false, false, false, false,
                               std::span(&ata_whole_probe, 1));
      else
        CheckBootSourceProbe(vm.Boot(run / "serial.log"), ata_whole_probe, run);
      vm.Quit();
      Check(FileRead(disk) == image,
            "The whole-device write changed other sectors");
    }
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
