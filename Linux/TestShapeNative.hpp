#pragma once

static void VerifyShapeNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(270s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/ShapeNativeProbe.HC"), true, true,
              true);
  test.cmd("    ShapeRun;");
  constexpr struct
  {
    const char *name;
    uint64_t hash;
  } expected[]{
      {"circle", 0xf57a5b39c6e1e25cULL},
      {"ellipse", 0x596f7523a98e135fULL},
      {"regular polygon", 0x482ea5ade816660dULL},
      {"quadratic Bezier", 0xc4e9980e5062deb8ULL},
      {"cubic Bezier", 0xbc4ae55cced03ce0ULL},
      {"quadratic spline", 0x43570579570d0582ULL},
      {"cubic spline", 0xc0fa31b83c9bb412ULL},
      {"3D circle", 0x83726f8222005315ULL},
      {"3D ellipse", 0x2a0dfc740849f337ULL},
      {"3D polygon", 0x14a74c897e28aabfULL},
      {"3D quadratic Bezier", 0x7fe7be1d688fb836ULL},
      {"3D cubic Bezier", 0x34b3d7fe2f17cb8dULL},
      {"3D quadratic spline", 0x31179e48f7edfd4cULL},
      {"3D cubic spline", 0x625c935b39af3a12ULL},
      {"projected circle", 0xa54fdf157e6dec5ULL},
      {"projected ellipse", 0xe442920f0a510993ULL},
      {"projected polygon", 0xe24c72d638666068ULL},
      {"callback Bezier", 0x4e3b9187254d4298ULL},
      {"callback spline", 0xa3c22e5cfbd59f94ULL},
      {"callback fill", 0x21af166404b88cafULL},
      {"depth fill", 0xb8760ba58b775a6fULL},
      {"flat fill", 0x6a0ebef49245aa40ULL},
      {"line", 0x99ce126c350684b3ULL},
      {"clamp", 0x3d253612710b3b45ULL},
      {"line clipping", 0x7d4c76bff954f942ULL},
      {"semicircle", 0xc66150999b7b8ef9ULL},
      {"fat line", 0xe920e3c207248828ULL},
      {"plot", 0x7e88d4f3c42211d7ULL},
      {"line plot", 0x9a49a24ffe4341b3ULL},
      {"clipped line plot", 0xec2d5332773a3337ULL},
      {"fill ray", 0xa13a7250183e06cULL},
      {"window spline", 0x9a8cf21586f2dab4ULL},
      {"flat quadratic depth", 0x18fd99ffdaf87b1aULL},
      {"flat cubic depth", 0x0b1d00eee500fe5aULL},
  };
  constexpr size_t group = 32 * 10 * sizeof(uint64_t),
                   size = group * std::size(expected);
  const auto [values, times, entry] =
      test.addresses("SHAPEDATA ", {size, 96, 1}, 2200);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "shape.bin", values, size));
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == expected[i].hash,
          (std::string("Shape mismatch in ") + expected[i].name).c_str());
  }
  const auto us = ReadPhysical<12>(vm, times);
  std::cout << "Shape 256 projected ellipses in us " << us[0] << " " << us[1]
            << " " << us[2] << " and 64 cubic splines in us " << us[3] << " "
            << us[4] << " " << us[5] << " and 128 fills in us " << us[6] << " "
            << us[7] << " " << us[8] << " and 64 flat splines in us " << us[9]
            << " " << us[10] << " " << us[11] << std::endl;
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    Check(entry == symbols.exports.at("Gr2BSpline3"),
          "Wrong native spline entry");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
