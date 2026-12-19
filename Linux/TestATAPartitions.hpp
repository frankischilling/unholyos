#pragma once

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
     "Device setup FFF DONE\n",device_setup_exceptions,true}};

static int TestATAPartitions(int argc, char **argv, bool reference)
{
  char path[] = "/tmp/unholyos-ata-partitions-XXXXXX";
  if (argc == 5 && !mkdtemp(path))
    return 1;
  auto dir = argc == 6 ? fs::absolute(argv[5]) : fs::path(path);
  try {
    if (argc == 6)
      Check(fs::create_directory(dir), "ATA capture directory already exists");
    constexpr size_t blk = 512, first = 2048, part_size = 132130, gap = 63;
    constexpr size_t last_size = 63 * 255 - gap;
    constexpr size_t ebr1 = first + part_size, logical1 = ebr1 + gap,
                     ebr2 = logical1 + part_size, logical2 = ebr2 + gap,
                     end = logical2 + last_size;

    const auto original = FileRead(argv[4]);
    Check(original.size() == ebr1 * blk, "Wrong primary FAT32 image size");
    auto initial = original;
    initial.resize(end * blk);
    std::copy(original.begin() + first * blk, original.end(),
              initial.begin() + logical1 * blk);
    WriteLE(initial, logical1 * blk + 28, logical1, 4);
    WriteLE(initial, (logical1 + 6) * blk + 28, logical1, 4);
    auto partition = [](Bytes &image, size_t table, size_t index, uint8_t type,
                        size_t offset, size_t size) {
      size_t p = table * blk + 446 + index * 16;
      image[p + 4] = type;
      WriteLE(image, p + 8, offset, 4);
      WriteLE(image, p + 12, size, 4);
      WriteLE(image, table * blk + 510, 0xAA55, 2);
    };
    // DskPrt can leave the last cylinder outside the extended size field.
    partition(initial, 0, 1, 15, ebr1, ebr2 - ebr1);
    partition(initial, ebr1, 0, 0x8C, gap, part_size);
    partition(initial, ebr1, 1, 5, ebr2 - ebr1, gap + last_size);
    partition(initial, ebr2, 0, 1, gap, last_size);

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
      }
      vm.Quit();
    };
    if (!reference) {
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/AtaPartitionsProbe.HC",
                            "AtaPartitionsProbe.HC");
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DeviceSetupProbe.HC",
                            "DeviceSetupProbe.HC");
    }
    save(initial);
    boot("format", ata_layout_probes);
    auto formatted = FileRead(disk);
    auto expected_table = initial.begin() + ebr2 * blk;
    expected_table[446] = 0x80;
    expected_table[450] = 0x0B;
    Check(formatted.size() == initial.size() &&
              std::equal(initial.begin(), initial.begin() + logical2 * blk,
                         formatted.begin()),
          "Format changed bytes outside the selected logical partition and its "
          "type");
    Check(ReadLE(formatted, logical2 * blk + 510, 2) == 0xAA55 &&
              ReadLE(formatted, logical2 * blk + 32, 4) == last_size,
          "Incorrect logical FAT32 boot sector");
    size_t fat1 = (logical2 + 32) * blk,
           fat_sects = ReadLE(formatted, logical2 * blk + 36, 4);
    Check(fat_sects == 126 &&
              std::equal(formatted.begin() + fat1,
                         formatted.begin() + fat1 + fat_sects * blk,
                         formatted.begin() + fat1 + fat_sects * blk),
          "Logical FAT32 mirrors differ");
    boot("reboot", ata_layout_probes);
    Check(FileRead(disk) == formatted,
          "The reboot probes left changes on the logical volume");
    if (!reference) {
      expected_table[446] = 0;
      expected_table[450] = 1;
      initial[logical2 * blk] = 0x42;
      partition(initial, ebr2, 1, 5, ebr2 - ebr1, gap + last_size);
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
