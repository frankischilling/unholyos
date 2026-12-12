#pragma once

static void VerifySupplementalBMPView(CCharacterGraphicsTest &test,
                                      const fs::path &boot_media)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);ms.show=FALSE;");
  std::string root = "T:/Home/Supplemental/";
  if (test.reference) {
    const char *media_dir = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media_dir,
          "Set UNHOLYOS_SUPPLEMENTAL_MEDIA to the original disc directory");
    test.cmd("CBlkDev *vbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.cmd("vbd->max_blk=4095;BlkDevAdd(vbd,,0,1);");
    test.enter_setup("Drv('B');");
    ChangeDVD(vm, fs::path(media_dir) / "TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');Drv('B');");
    test.enter_setup(R"(DirMk("B:/Sup1Graphics");DirMk("B:/Sup1Utils");)");
    test.enter_setup(
        R"(I64 vc=CopyTree("T:/Sup1Graphics/VanGogh","B:/Sup1Graphics/VanGogh");)");
    test.enter_setup(
        R"(vc+=Copy("T:/Sup1Utils/FileBMP.HC.Z","B:/Sup1Utils/FileBMP.HC.Z");)");
    test.wait_text("ans=0x00000005=5");
    ChangeDVD(vm, boot_media);
    test.enter_setup("DskChg('T');");
    root = "B:/";
  }
  test.cmd(R"(CHash **vslot=HashBucketFind("cafe_dc",Fs->hash_table);)");
  test.cmd(R"("VIEW TASK %X %X %X\n",vslot,Fs,&winmgr.updates;)");
  const auto [bucket, task, updates] = test.addresses("VIEW TASK ");
  auto read = [&](uint64_t addr) { return ReadPhysical<1>(vm, addr)[0]; };
  const auto draw = task + offsetof(CTask, draw_it),
             settings = task + offsetof(CTask, next_settings);
  const auto old_draw = read(draw), old_settings = read(settings);
  test.cmd("Seed(12345);ExeFile(\"" + root +
           "Sup1Graphics/VanGogh/BMPView.HC.Z\");");

  // BMP24View keeps the four live images in cafe_dc until GetChar returns.
  for (unsigned view = 0; view < 2; view++) {
    const std::string name = view ? "Elephants" : "Cafe";
    const uint64_t w = view ? 299 : 481, h = view ? 135 : 599;
    uint64_t array = 0;
    test.wait(
        [&](const auto &) {
          if (read(draw) == old_draw || read(settings) == old_settings)
            return false;
          const auto flags =
              ReadPhysical<1>(vm, task + offsetof(CTask, task_flags), 'w')[0];
          if ((flags & (TASKF_IDLE | TASKF_CMD_LINE_PMT)) != TASKF_IDLE)
            return false;
          auto entry = read(bucket);
          for (unsigned n = 0; entry && n < 256; n++) {
            Check(test.in_memory(entry, sizeof(CHash)),
                  "Invalid bitmap viewer symbol");
            const auto hash = ReadPhysical<3>(vm, entry);
            if ((hash[2] & HTT_GLBL_VAR) &&
                ReadGuestName(vm, hash[1]) == "cafe_dc") {
              array = read(entry + offsetof(CHashGlblVar, data_addr));
              Check(test.in_memory(array, 32), "Missing bitmap view contexts");
              const auto dc = read(array);
              return test.in_memory(dc, sizeof(CDC)) &&
                     uint32_t(read(dc + offsetof(CDC, width))) == w;
            }
            entry = hash[0];
          }
          return false;
        },
        "BMP24View did not reach the expected image", 1200);
    constexpr uint64_t images[2][4]{{0x4987BDDC68149ACE, 0x7A64B421AB26B71F,
                                     0xDF7B9D34B29D4C7E, 0x4C303E1FD38613F5},
                                    {0x688163CC58FDDA4B, 0xB20CA8B7AF595DF8,
                                     0x538A8754B7F037BC, 0x1A9C203543BC1EF2}};
    const auto contexts = ReadPhysical<4>(vm, array);
    for (unsigned i = 0; i < 4; i++) {
      const auto dc = contexts[i];
      Check(test.in_memory(dc, sizeof(CDC)), "Invalid bitmap viewer context");
      const auto size = ReadPhysical<2>(vm, dc + offsetof(CDC, width));
      const uint64_t stride = (w + 7) & ~7ULL;
      Check(uint32_t(size[0]) == w && size[0] >> 32 == stride &&
                uint32_t(size[1]) == h,
            "Unexpected BMPRead dimensions");
      const auto body = read(dc + offsetof(CDC, body));
      Check(test.in_memory(body, stride * h), "Invalid BMPRead pixels");
      const auto file = test.dir / (name + "-" + std::to_string(i) + ".bin");
      const auto data = FileRead(CaptureGuestFile(vm, file, body, stride * h));
      uint64_t hash = 0;
      for (auto pixel : data)
        hash = hash * 31 + pixel;
      Check(data.size() == stride * h && hash == images[view][i],
            "Dithered bitmap differs from stock BMPView");
    }
    const auto first = read(updates);
    const auto start = Clock::now();
    std::this_thread::sleep_for(2s);
    const auto frames = read(updates) - first;
    const double seconds =
        std::chrono::duration<double>(Clock::now() - start).count();
    std::cout << name << " " << frames << " window updates in " << seconds
              << " s" << std::endl;
    // A live VGA read can span two refreshes. Wait for each complete phase
    // in the common interior of both scaled images, clear of the desktop.
    constexpr uint64_t pixels[2][4]{{0x721673DA92049CFC, 0xC0A506FA440B9E62,
                                     0xC4F73AC6B25A68A8, 0xE991F8F051468CF2},
                                    {0x3C0E58525889F438, 0x60F69137A4CA4048,
                                     0x6A020ED0804A9F68, 0xF2B5DC3DADF58717}};
    unsigned phases = 0;
    test.wait(
        [&](const auto &) {
          test.snapshot(name.c_str());
          const auto rgb = ReadVGA(test.dir / (name + ".ppm"));
          uint64_t hash = 0;
          for (unsigned y = 40; y < 255; y++)
            for (unsigned x = 40 * 3; x < 340 * 3; x++)
              hash = hash * 31 + rgb[y * 640 * 3 + x];
          for (unsigned i = 0; i < 4; i++)
            if (hash == pixels[view][i])
              phases |= 1U << i;
          return phases == 15;
        },
        "Missing stock BMP24View display phases", 240);
    test.key("spc");
  }
  test.wait(
      [&](const auto &cells) {
        return read(draw) == old_draw && read(settings) == old_settings &&
               test.visible(cells).find("VanGogh>") != std::string::npos;
      },
      "Bitmap viewer did not restore the terminal", 600);
  test.cmd("6*7;");
  test.wait_text("=42");
}
