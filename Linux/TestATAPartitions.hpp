#pragma once

#include "TestATADisk.hpp"

constexpr CTextProbe ata_partitions_probe{
    "ata-partitions",      "/AtaPartitionsProbe.HC",  "", "Logical ATA layout ",
    "Logical ATA layout ", "Logical ATA layout 3F\n", {}, true};
constexpr CTextProbe ata_cycle_probe{
    "ata-partition-cycle", "/AtaPartitionsProbe.HC", "", "Cyclic ATA layout ",
    "Cyclic ATA layout ",  "Cyclic ATA layout 0F\n", {}, true};
constexpr std::string_view device_setup_exceptions[]{"Drv"};
constexpr CTextProbe ata_layout_probes[]{
    ata_partitions_probe,
    {"device-setup","/DeviceSetupProbe.HC","","Device setup ","DONE",
     "Device setup FFF DONE\n",device_setup_exceptions,true},
    {"ata-limits","/AtaPartitionLimits.HC","","ATA limits ","DONE",
     "ATA limits FF DONE\n",{},true}};

static int TestATAPartitions(int argc, char **argv, bool reference)
{
  char path[] = "/tmp/unholyos-ata-partitions-XXXXXX";
  if (argc == 5 && !mkdtemp(path))
    return 1;
  auto dir = argc == 6 ? fs::absolute(argv[5]) : fs::path(path);
  try {
    if (argc == 6)
      Check(fs::create_directory(dir), "ATA capture directory already exists");
    const auto original = FileRead(argv[4]);
    auto initial = ATATest::Initial(original);

    auto disk = dir / "owned.img";
    auto save = [&](const Bytes &image) {
      std::ofstream out(disk, std::ios::binary | std::ios::trunc);
      out.write(reinterpret_cast<const char *>(image.data()), image.size());
      out.close();
      Check(bool(out), "Could not write ATA partition image");
    };
    auto boot = [&](const char *phase, std::span<const CTextProbe> probes) {
      auto run = dir / phase;
      fs::create_directory(run);
      CMonitor vm(argv[2], argv[3], run, "pc", "512", false, disk, true,
                  reference);
      vm.Connect();
      vm.ResetDeadline(180s);
      if (reference)
        DriveCharacterGraphics(vm, run, "", true, false, false, false, false,
                               false, false, false, false,
                               probes);
      else {
        const auto output=vm.Boot(run/"serial.log");
        for (const auto &item:probes)
          CheckBootSourceProbe(output,item,run);
        if (probes.data()==ata_layout_probes)
          ATATest::TypeCaller(output);
      }
      vm.Quit();
    };
    if (!reference)
      for (const auto &probe:ata_layout_probes) {
        const char *name=probe.source+1;
        VerifyHostModuleMedia(argv[3],fs::path("Linux/Fixtures")/name,name);
      }
    save(initial);
    boot("format", ata_layout_probes);
    auto formatted = FileRead(disk);
    ATATest::VerifyFormat(initial,formatted);
    boot("reboot", ata_layout_probes);
    Check(FileRead(disk) == formatted,
          "The reboot probes left changes on the logical volume");
    if (!reference) {
      ATATest::Cycle(initial);
      save(initial);
      boot("cycle", std::span(&ata_cycle_probe,1));
      Check(FileRead(disk) == initial, "Cyclic partition layout was modified");
    }
    Check(FileRead(argv[4]) == original, "Original ATA fixture was modified");
    if (argc == 5)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
