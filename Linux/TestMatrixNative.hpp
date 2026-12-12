#pragma once

static void VerifyMatrixNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(260s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/MatrixNativeProbe.HC"), true, true,
              true);
  test.cmd("MXRun;");
  constexpr struct
  {
    const char *name;
    uint64_t hash;
  } expected[]{{"product", 0xdfad667932d55557ULL},
               {"left in place", 0x0d8b9082baca9722ULL},
               {"right in place", 0x31fb806783345c49ULL},
               {"wide product", 0xb64cce9cd6cdc97aULL},
               {"scale", 0xe76dd2c6466ed739ULL},
               {"rotations", 0xf3c3616c81990c75ULL},
               {"translation", 0x5d1848ac695e3688ULL},
               {"allocated product", 0xd79dea4ab73fedafULL},
               {"left overlap", 0xa143628160090f2dULL},
               {"right overlap", 0x5d9ba8adf10d1cf2ULL},
               {"planar reflection", 0x33836cdf784b858bULL},
               {"collinear points", 0x7a0800ea4ce42049ULL},
               {"transformed plane", 0xd7fc5537cac72128ULL},
               {"distances and scale", 0x1d2d36fb68a8b4e1ULL},
               {"point and matrix norms", 0xea797923210c78c4ULL},
               {"wide rotations", 0x5f298e77a90bf1daULL}};
  constexpr size_t group = 32 * 16 * sizeof(uint64_t),
                   size = group * std::size(expected);
  const auto [values, status, times] =
      test.addresses("MXDATA ", {size, 256, 48}, 1200);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "matrix.bin", values, size));
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == expected[i].hash,
          (std::string("Matrix mismatch in ") + expected[i].name).c_str());
  }
  for (auto f : ReadPhysical<32>(vm, status))
    Check(f == 0xff, "Matrix return or allocation differs from stock");
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    test.cmd(R"("MXCODE %X %X %X\n",mx_mul,mx_scale,&Mat4x4RotZ;)");
    const auto code = test.addresses("MXCODE ", {1, 1, 1});
    Check(code[0] == symbols.exports.at("Mat4x4MulMat4x4Equ") &&
              code[1] == symbols.exports.at("Mat4x4Scale") &&
              code[2] == symbols.exports.at("Mat4x4RotZ"),
          "Unexpected native matrix entry point");
  }
  const auto us = ReadPhysical<6>(vm, times);
  std::cout << "Matrix 1024 products in us " << us[0] << " " << us[1] << " "
            << us[2] << " and 256 rotation sequences in us " << us[3] << " "
            << us[4] << " " << us[5] << std::endl;
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
