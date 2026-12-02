#pragma once

static void VerifyRainDrops(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);MsSet(15,20);");
  test.cmd(R"("RAIN %X %X %X\n",Fs,&winmgr.updates,&Fs->animate_task;)");
  const auto [task, updates, animate] = test.addresses("RAIN ");
  const auto old_child = ReadPhysical<1>(test.vm, animate)[0];
  test.cmd(R"(ExeFile("::/Demo/Games/RainDrops.HC");)");
  test.wait(
      [&](const auto &) {
        const auto child = ReadPhysical<1>(test.vm, animate)[0];
        return child && child != old_child;
      },
      "RainDrops did not start its animation task", 400);

  const auto box = ReadPhysical<8>(test.vm, task + offsetof(CTask, pix_left));
  const int64_t cx = box[0] + box[2] / 2 + box[6],
                cy = box[3] + box[5] / 2 + box[7];
  const int64_t top = static_cast<int64_t>(box[3]) + 2;
  Check(cx >= 220 && cx + 220 <= 640 && top >= 0 && top < cy - 150 &&
            cy + 102 < 480,
        "RainDrops sample region is outside VGA");
  const auto image = test.dir / "raindrops.ppm";
  auto frame = [&]() {
    test.vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                    image.string() + R"("}})");
    return ReadVGA(image);
  };
  auto wait_gate = [&](int y, bool open) {
    for (unsigned attempt = 0; attempt < 100; attempt++) {
      const auto rgb = frame();
      unsigned red = 0, white = 0;
      for (int dy = -2; dy <= 2; dy++)
        for (int dx = -2; dx <= 2; dx++) {
          const auto *p = &rgb[((y + dy) * 640 + cx + dx) * 3];
          red += p[0] > p[1] && p[0] > p[2];
          white += p[0] > 200 && p[0] == p[1] && p[1] == p[2];
        }
      if (open ? white >= 20 && !red : red >= 3)
        return;
      std::this_thread::sleep_for(25ms);
    }
    throw std::runtime_error("RainDrops gate did not respond at row " +
                             std::to_string(y));
  };
  wait_gate(cy, false);
  for (int gate = 0; gate < 2; gate++) {
    const auto key = std::to_string(gate + 1);
    KeyboardKey(test.vm, key.c_str(), true);
    wait_gate(cy + gate * 100, true);
    KeyboardKey(test.vm, key.c_str(), false);
    wait_gate(cy + gate * 100, false);
  }
  test.key("ret");
  const auto first = ReadPhysical<1>(test.vm, updates)[0];
  const auto start = Clock::now();
  std::vector<uint8_t> previous;
  unsigned moving = 0;
  for (unsigned i = 0; i < 20; i++) {
    std::this_thread::sleep_until(start + (i + 1) * 150ms);
    const auto rgb = frame();
    // Only sample blue drops above the first red line.
    std::vector<uint8_t> drops;
    for (int y = top; y < cy - 150; y++)
      for (int x = cx - 220; x < cx + 220; x++) {
        const auto *p = &rgb[(y * 640 + x) * 3];
        drops.push_back(p[2] > p[0] && p[2] > p[1]);
      }
    if (!previous.empty() && drops != previous &&
        std::find(drops.begin(), drops.end(), 1) != drops.end())
      moving++;
    previous = std::move(drops);
  }
  const auto last = ReadPhysical<1>(test.vm, updates)[0];
  const auto seconds =
      std::chrono::duration<double>(Clock::now() - start).count();
  Check(moving >= 3 && last > first, "RainDrops did not animate after restart");
  std::cout << "RainDrops: " << last - first << " window updates in " << seconds
            << " s (" << (last - first) / seconds << " updates/s), " << moving
            << " changed samples\n";
  test.key("esc");
  test.wait(
      [&](const auto &cells) {
        return test.visible(cells).find("T:/Home>") != std::string::npos &&
               ReadPhysical<1>(test.vm, animate)[0] == old_child;
      },
      "RainDrops did not restore the task on exit");
  test.cmd("6*7;");
  test.wait_text("=42");
}
