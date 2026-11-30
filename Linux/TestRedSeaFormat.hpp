#pragma once

static void CheckRedSeaFormatted(Bytes &before, const Bytes &after,
                                 size_t table, size_t start, size_t size,
                                 size_t roots, bool quick)
{
  constexpr size_t blk = BLK_SIZE;
  const size_t bitmap = (size + 8 * blk - 1) / (8 * blk),
               root = start + bitmap + 1;
  const size_t end = start + size, changed_end = quick ? root + roots : end;
  before[table * blk + 446] = 0x80;
  before[table * blk + 450] = 0x0B;
  Check(before.size() == after.size() &&
            std::equal(before.begin(), before.begin() + start * blk,
                       after.begin()) &&
            std::equal(before.begin() + changed_end * blk, before.end(),
                       after.begin() + changed_end * blk),
        "RedSea format changed unrelated sectors");

  Bytes expected((changed_end - start) * blk);
  expected[3] = MBR_PT_REDSEA;
  WriteLE(expected, 8, start, 8);
  WriteLE(expected, 16, size, 8);
  WriteLE(expected, 24, root, 8);
  WriteLE(expected, 32, bitmap, 8);
  WriteLE(expected, 40, ReadLE(after, start * blk + 40, 8), 8);
  WriteLE(expected, 510, 0xAA55, 2);
  expected[blk] = (1U << (roots + 1)) - 1;
  const size_t root_pos = (root - start) * blk;
  for (size_t i : {0, 64}) {
    WriteLE(expected, root_pos + i, RS_ATTR_DIR | RS_ATTR_CONTIGUOUS, 2);
    expected[root_pos + i + 2] = '.';
    if (i)
      expected[root_pos + i + 3] = '.';
    WriteLE(expected, root_pos + i + 40, root, 8);
    WriteLE(expected, root_pos + i + 48, i ? 0 : roots * blk, 8);
    WriteLE(expected, root_pos + i + 56, ReadLE(after, root * blk + i + 56, 8),
            8);
  }
  Check(
      std::equal(expected.begin(), expected.end(), after.begin() + start * blk),
      "RedSea boot record, bitmap or root directory differ from the reference "
      "layout");
}

static int TestRedSeaFormat(const char *qemu, const fs::path &iso,
                            const fs::path &seed, const fs::path &root_dir,
                            bool reference, std::string_view initial_prompt)
{
  fs::path dir = root_dir;
  try {
    fs::create_directories(root_dir);
    auto pattern = (root_dir / "run-XXXXXX").string();
    Check(mkdtemp(pattern.data()),
          "Could not create the RedSea test directory");
    dir = pattern;
    constexpr size_t blk = BLK_SIZE, first = 2048, part_size = 132130, gap = 63;
    constexpr size_t ebr = first + part_size, logical = ebr + gap,
                     logical_size = 16002;
    const auto original = FileRead(seed);
    Check(original.size() == ebr * blk, "Incorrect FAT32 seed size");
    if (!reference)
      VerifyHostModuleMedia(iso, "Linux/Fixtures/RedSeaFormatProbe.HC",
                            "RedSeaFormatProbe.HC");
    for (bool quick : {true, false}) {
      const auto run = dir / (quick ? "quick" : "full");
      fs::create_directory(run);
      const auto disk = run / "owned.img";
      const size_t start = quick ? first : logical,
                   size = quick ? part_size + 2 : logical_size;
      auto image = original;
      if (quick) {
        // Keep a tail outside the BPB volume but inside its partition entry.
        image.resize((start + size + 2) * blk, 0xA7);
        WriteLE(image, 458, size, 4);
      } else {
        image.resize((logical + size + 2) * blk, 0xA7);
        auto entry = [&](size_t at, uint8_t type, size_t offset,
                         size_t length) {
          std::fill_n(image.begin() + at, 16, 0);
          image[at + 4] = type;
          WriteLE(image, at + 8, offset, 4);
          WriteLE(image, at + 12, length, 4);
        };
        entry(446 + 16, 15, ebr, gap + size);
        std::fill_n(image.begin() + ebr * blk, blk, 0);
        entry(ebr * blk + 446, 1, gap, size);
        WriteLE(image, ebr * blk + 510, 0xAA55, 2);
      }
      std::fill_n(image.begin() + (start + size - 1) * blk, blk, 0xA5);
      std::ofstream out(disk, std::ios::binary);
      out.write(reinterpret_cast<const char *>(image.data()), image.size());
      out.close();
      Check(bool(out), "Could not seed the RedSea format test disk");

      auto boot = [&](const char *phase, std::string_view expected) {
        auto capture = run / phase;
        fs::create_directory(capture);
        const auto serial = capture / "serial.log";
        CMonitor vm(qemu, iso, capture, "pc", "512", false, disk, true,
                    reference);
        vm.Connect();
        vm.ResetDeadline(180s);
        CTextProbe probe{"redsea-format",
                         "/RedSeaFormatProbe.HC",
                         "",
                         "RedSea ",
                         "RedSea ",
                         expected,
                         {},
                         true};
        if (reference) {
          CCharacterGraphicsTest test{vm,
                                      capture,
                                      "",
                                      true,
                                      false,
                                      false,
                                      false,
                                      false,
                                      false,
                                      false,
                                      false,
                                      false,
                                      std::span(&probe, 1),
                                      {},
                                      0x20000000,
                                      {},
                                      CStockStartup::None,
                                      CDesktopTest::None};
          test.RunDesktop(initial_prompt);
        } else
          CheckBootSourceProbe(vm.Boot(serial), probe, capture);
        vm.Quit();
      };
      boot("format", quick ? "RedSea 1 0 1F\n" : "RedSea 0 0 1F\n");
      const auto formatted = FileRead(disk);
      CheckRedSeaFormatted(image, formatted, quick ? 0 : ebr, start, size,
                           quick ? 1 : 3, quick);
      boot("reboot", quick ? "RedSea 1 1 3F\n" : "RedSea 0 1 1F\n");
      const auto rebooted = FileRead(disk);
      if (quick) {
        Check(ReadLE(rebooted, start * blk, 3) == 0x9058EB &&
                  ReadLE(rebooted, start * blk + 510, 2) == 0xAA55 &&
                  ReadLE(rebooted, start * blk + 32, 4) == size &&
                  ReadLE(rebooted, start * blk + 44, 4) == 2 &&
                  rebooted.size() == formatted.size() &&
                  std::equal(formatted.begin(), formatted.begin() + start * blk,
                             rebooted.begin()) &&
                  std::equal(formatted.begin() + (start + size) * blk,
                             formatted.end(),
                             rebooted.begin() + (start + size) * blk),
              "RedSea to FAT32 conversion did not publish the expected "
              "partition");
      } else
        Check(rebooted == formatted, "Cold RedSea mount changed the disk");
    }
    Check(FileRead(seed) == original, "RedSea format changed the source image");
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
