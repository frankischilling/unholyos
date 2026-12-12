#pragma once

static void VerifyWindowPoints(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.type("WinMax;AutoComplete(0);", false);
  test.key("ret");
  test.upload(fs::absolute("Linux/Fixtures/WindowPointsProbe.HC"), true, true,
              true);
  const auto fields = test.addresses("WINDOWPTS ", {72, 104, 72}, 1200);
  const auto pixels = ReadPhysical<9>(test.vm, fields[0]);
  const auto sums = ReadPhysical<13>(test.vm, fields[1]);
  const auto depth = ReadPhysical<9>(test.vm, fields[2]);
  // GrPlot ignores depth. GrPlot3B ignores thickness. DCF_ON_TOP and
  // the top task both bypass the checkerboard of covered cells.
  constexpr struct
  {
    uint64_t pixels, sums, depth;
  } stock[2][2]{
      {{0xC4F044F3395EAA49, 0x490013205CC7, 0x4543BC291BE11600},
       {0x9AF7CF12F895351C, 0x370011F05D42, 0x0F12B91B74DEEF52}},
      {{0x1580C8A9DAB03A25, 0x49002630B4BF, 0x4543BC291BE11600},
       {0xE5F6D45032873B65, 0x370023B0B5DB, 0xB727F28FB9766A57}}};
  for (unsigned i = 0; i < 9; i++) {
    const auto expected = stock[i >= 3][i % 3 != 0];
    Check(pixels[i] == expected.pixels && depth[i] == expected.depth,
          "Window point colors or depth differ from TempleOS");
    Check(sums[i] == expected.sums,
          "Window point reads, collisions or final depth differ from TempleOS");
  }
  Check(sums[12] == YELLOW, "Window dither ignored an odd scroll offset");
  std::cout << "65536 window plot and peek pairs in us";
  for (unsigned i = 9; i < 12; i++) {
    Check(sums[i] != UINT64_MAX, "Window point readback failed");
    std::cout << ' ' << sums[i];
  }
  std::cout << '\n';
}
