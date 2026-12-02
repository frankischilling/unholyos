#pragma once

static void VerifyWinZBuf(CCharacterGraphicsTest &test,
                          const std::array<uint64_t, 3> &mouse)
{
  test.vm.ResetDeadline(90s);
  test.cmd(R"("DEPTH %X %X %X\n",Fs,gr.win_z_buf,&Fs->draw_it;)");
  const auto [task, depth, draw] = test.addresses("DEPTH ");
  const auto previous = ReadPhysical<1>(test.vm, draw)[0];
  test.cmd("WinHorz(1,38);WinVert(2,52);WinToTop;DocClear(,1);");
  test.wait(
      [&](const auto &) {
        const auto box =
            ReadPhysical<4>(test.vm, task + offsetof(CTask, win_left));
        return box == std::array<uint64_t, 4>{1, 38, 2, 52};
      },
      "WinZBuf terminal did not reach its starting position");
  test.cmd(R"(ExeFile("::/Demo/Graphics/WinZBuf.HC");)");
  test.wait(
      [&](const auto &) {
        return ReadPhysical<1>(test.vm, draw)[0] != previous;
      },
      "WinZBuf did not install its draw callback");

  auto map = [&](const char *name) {
    const auto image = test.dir / (std::string(name) + ".ppm");
    for (unsigned attempt = 0; attempt < 80; attempt++) {
      const auto box =
          ReadPhysical<8>(test.vm, task + offsetof(CTask, pix_left));
      const int64_t x0 = box[0] + box[6], y0 = box[3] + box[7] + 8;
      Check(x0 >= 0 && x0 + 80 <= 640 && y0 >= 0 && y0 + 60 <= 480,
            "WinZBuf map lies outside the screen");
      const auto z = CaptureCompilerMemory(
          test.vm, test.dir / (std::string(name) + ".bin"), depth, 80 * 60 * 2);
      test.vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                      image.string() + R"("}})");
      const auto rgb = ReadVGA(image);
      unsigned same = 0;
      for (int y = 0; y < 60; y++)
        for (int x = 0; x < 80; x++) {
          const auto color = z[2 * (y * 80 + x)] & 15;
          const auto *p = &rgb[((y0 + y) * 640 + x0 + x) * 3];
          same +=
              std::equal(vga_colors[color].begin(), vga_colors[color].end(), p);
        }
      if (same == 80 * 60)
        return z;
      std::this_thread::sleep_for(25ms);
    }
    throw std::runtime_error(
        "WinZBuf VGA pixels differ from the window depth map");
  };
  const auto before = map("map-before");
  const auto old_left =
      ReadPhysical<1>(test.vm, task + offsetof(CTask, pix_left))[0];
  test.move_pointer(155, 12, mouse, 2);
  test.pointer_button(true, mouse);
  test.move_pointer(203, 44, mouse, 2);
  test.wait(
      [&](const auto &) {
        return ReadPhysical<1>(test.vm, task + offsetof(CTask, pix_left))[0] !=
               old_left;
      },
      "The drag did not move the WinZBuf window");
  test.pointer_button(false, mouse);
  Check(map("map-after") != before,
        "The window move did not change the depth map");
  test.key("spc");
  test.wait(
      [&](const auto &cells) {
        return ReadPhysical<1>(test.vm, draw)[0] == previous &&
               test.visible(cells).find("T:/Home>") != std::string::npos;
      },
      "WinZBuf did not return to the terminal");
  std::cout
      << "WinZBuf drew all 4800 depth cells before and after a window drag\n";
}
