#pragma once

static void VerifyCurveNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(260s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/CurveNativeProbe.HC"), true, true,
              true);
  test.cmd("CVRun;");
  constexpr struct
  {
    const char *name;
    uint64_t hash;
  } expected[]{{"line", 0xae60cd7de48296e5ULL},
               {"clipping", 0x0bb06977495d94c0ULL},
               {"circle", 0xa24abf0e42dc30cdULL},
               {"ellipse", 0x3cd16b59395c4b27ULL},
               {"full polygon", 0xa74424fff2cb1d7fULL},
               {"partial polygon", 0xa5bd80d74d971711ULL},
               {"quadratic Bezier", 0x4a4e0dac0755e407ULL},
               {"cubic Bezier", 0x8ca5d97cb2c1e570ULL},
               {"open quadratic spline", 0xb4c08b9541d930b5ULL},
               {"closed quadratic spline", 0x41917ef612c3cfc5ULL},
               {"open cubic spline", 0xd59e88bffad7f098ULL},
               {"closed cubic spline", 0xc8f98c668ffb5ae1ULL},
               {"line cancellation", 0x8f9720dae59c0a15ULL},
               {"polygon cancellation", 0xb90fed79a110d4b1ULL},
               {"Bezier cancellation", 0x5d8e5789dd5416e8ULL},
               {"spline cancellation", 0x717aaf0079b6a0ecULL},
               {"spline heap usage", 0xc1cdd4e1b9c22644ULL},
               {"wide cubic", 0xc9ef39c7683be3cbULL},
               {"large radius", 0x18f1362c4466e4f0ULL},
               {"wide quadratic", 0x07e17b9bf9b693baULL},
               {"outer line", 0x402bc43a24d8072aULL},
               {"nested endpoint", 0x51454e87299ce8b1ULL}};
  constexpr size_t group = 32 * 8 * sizeof(uint64_t),
                   size = group * std::size(expected);
  const auto [values, times, count] =
      test.addresses("CVDATA ", {size, 48, 8}, 1800);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "curve.bin", values, size));
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == expected[i].hash,
          (std::string("Curve mismatch in ") + expected[i].name).c_str());
  }
  Check(ReadPhysical<1>(vm, count)[0] == 340608,
        "Curve callback count changed");
  const auto us = ReadPhysical<6>(vm, times);
  std::cout << "Curve 128 lines and ellipses in us " << us[0] << " " << us[1]
            << " " << us[2] << " and 32 closed cubic splines in us " << us[3]
            << " " << us[4] << " " << us[5] << std::endl;
  if (!test.reference) {
    test.cmd(R"("CVCODE %X %X %X\n",&Bezier2,&BSpline3,&Ellipse;)");
    const auto code = test.addresses("CVCODE ", {1, 1, 1});
    Check(code[0] == ReadBootExport(vm,"Bezier2") &&
              code[1] == ReadBootExport(vm,"BSpline3") &&
              code[2] == ReadBootExport(vm,"Ellipse"),
          "Wrong native curve entry");
  }
  test.upload(fs::absolute("Linux/Fixtures/ArcCallbackProbe.HC"), true, true,
              true);
  test.wait_text("Arc checks F DONE");
  test.upload(fs::absolute("Linux/Fixtures/SplineHeapProbe.HC"), true, true,
              true);
  test.wait_text("Spline heap 3FFFF DONE");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
