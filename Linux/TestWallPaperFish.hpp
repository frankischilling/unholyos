#pragma once

struct CWallPaperFishTest {
  uint64_t callback,counter,previous,critter;
};

static CWallPaperFishTest InstallWallPaperFish(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.enter_setup(
      R"("WPF %X %X %X\n",&gr.fp_wall_paper,&winmgr.updates,&gr.dc2;)");
  const auto hook = test.addresses("WPF ");
  const auto old = ReadPhysical<1>(vm, hook[0]);
  test.enter_setup(
      test.reference
          ? R"hc(Adam("ExeFile(\"::/Demo/Graphics/WallPaperFish.HC.Z\");");)hc"
          : R"hc(Adam("ExeFile(\"::/Demo/Graphics/WallPaperFish.HC\");");)hc");
  test.wait(
      [&](const auto &) {
        const auto installed = ReadPhysical<1>(vm, hook[0]);
        return installed[0] && installed != old;
      },
      "Wallpaper animation did not install in Adam");
  test.enter_setup(R"("CRITTER %X %X %X\n",wall_crits,imgs,&old_wall_paper;)");
  const auto [critter, sprites, saved] =
      test.addresses("CRITTER ", {48, 96, 8});
  Check(ReadPhysical<1>(vm, saved) == old,
        "Wallpaper did not save the Adam callback");
  const auto images = ReadPhysical<12>(vm, sprites);
  for (auto address : images)
    Check(test.in_memory(address, 16),
          "Wallpaper animation lost an embedded sprite");
  for (size_t i = 0; i < images.size(); i += 4)
    Check(ReadPhysical<2>(vm, images[i + 1]) ==
              ReadPhysical<2>(vm, images[i + 3]),
          "Wallpaper animation lost its repeated sprite frame");
  test.cmd("WinHorz(1,34);WinVert(6,48);");
  return {hook[0],hook[1],old[0],critter};
}

static void VerifyWallPaperFish(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  const auto [callback,counter,previous,critter]=InstallWallPaperFish(test);
  const auto first = ReadPhysical<5>(vm, critter);
  const auto updates = ReadPhysical<1>(vm, counter)[0];
  const auto start = Clock::now();
  test.snapshot("wallpaper-fish-first");
  std::this_thread::sleep_until(start + 2s);
  const auto last = ReadPhysical<5>(vm, critter);
  const auto frames = ReadPhysical<1>(vm, counter)[0] - updates;
  const auto seconds =
      std::chrono::duration<double>(Clock::now() - start).count();
  test.snapshot("wallpaper-fish-second");

  const auto dx = int64_t(first[2]), dy = int64_t(first[3]);
  const auto x = int64_t(last[0] - first[0]), y = int64_t(last[1] - first[1]);
  Check(dx && x / dx > 0 && x % dx == 0 && y == (x / dx) * dy &&
            std::equal(first.begin() + 2, first.end(), last.begin() + 2),
        "Wallpaper callback did not advance the first fish at its loaded "
        "velocity");
  const auto before = ReadVGA(test.dir / "wallpaper-fish-first.ppm");
  const auto after = ReadVGA(test.dir / "wallpaper-fish-second.ppm");
  constexpr auto from = 640 * 400 * 3, to = 640 * 470 * 3;
  Check(!std::equal(before.begin() + from, before.begin() + to,
                    after.begin() + from),
        "The exposed wallpaper pixels did not animate");
  test.cmd("gr.fp_wall_paper=old_wall_paper;");
  test.wait([&](const auto &) { return ReadPhysical<1>(vm, callback)[0] == previous; },
            "Could not restore the previous wallpaper");
  std::cout << "Original wallpaper advanced " << x / dx << " fish steps in "
            << frames << " window updates, " << frames / seconds
            << " updates/s\n";
}
