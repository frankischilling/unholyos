#pragma once

static void VerifyInkNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(280s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/InkNativeProbe.HC"), true, true,
              true);
  test.cmd("    InkRun;");
  constexpr struct
  {
    const char *name;
    uint64_t hash;
  } expected[]{{"aligned glyphs", 0x2ee4f40b2c68c6eaULL},
               {"leading edges", 0x4eb4234c330b110eULL},
               {"trailing edges", 0x8163c59420b930c3ULL},
               {"collisions", 0x65d783ac11f3b251ULL},
               {"suppressed drawing", 0xde62fa45945ac29dULL},
               {"covered cells", 0xc6301e0957ea7d8aULL},
               {"horizontal tabs", 0xd6d20f9af0700c8cULL},
               {"vertical tabs", 0xd4a223ac57e375c7ULL},
               {"horizontal offsets", 0x1500e54b77aa164aULL},
               {"vertical offsets", 0x88142024f9276c92ULL},
               {"transformed glyph", 0x6a6f958ea8900ce3ULL},
               {"transformed print", 0x24f5fd61b1b0eda5ULL},
               {"transformed vertical print", 0x3f5f463df4a9715aULL},
               {"literal percent", 0xbadbca4ce241a3d0ULL},
               {"box", 0x3f33eed6aa89e0f9ULL},
               {"diamond whitespace", 0xe2484099bc300e86ULL},
               {"wide diamond", 0xf677cea7b5e6b6e3ULL},
               {"tall diamond", 0x96c8e66035176bd3ULL},
               {"arrows", 0xb940e6fd0e46eabeULL},
               {"reflected arrows", 0xc75be6bf5d496695ULL},
               {"standard cursor", 0x0e9fe5a49fe71494ULL},
               {"wait cursor", 0xe3e401de842c6b6dULL},
               {"vertical arrow", 0xfeac065c7497b152ULL},
               {"eight and zero arguments", 0xd5c6819b3e354c67ULL}};
  constexpr size_t group = 32 * 8 * sizeof(uint64_t),
                   size = group * std::size(expected);
  const auto [values, times, cursor] =
      test.addresses("INKDATA ", {size, 72, 1}, 1900);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "ink.bin", values, size));
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == expected[i].hash,
          (std::string("Raster text mismatch in ") + expected[i].name).c_str());
  }
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Ink 32768 aligned glyphs in us " << us[0] << " " << us[1] << " "
            << us[2] << " and unaligned in us " << us[3] << " " << us[4] << " "
            << us[5] << " and 2048 labels in us " << us[6] << " " << us[7]
            << " " << us[8] << std::endl;
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    Check(cursor == symbols.exports.at("DrawStdMs"), "Wrong standard cursor");
    test.cmd(R"("INKCODE %X %X %X\n",&GrPutChar,&GrPrint,&GrVPrint;)");
    const auto code = test.addresses("INKCODE ", {1, 1, 1});
    Check(code[0] == symbols.exports.at("GrPutChar") &&
              code[1] == symbols.exports.at("GrPrint") &&
              code[2] == symbols.exports.at("GrVPrint"),
          "Wrong character or print entry");
    test.cmd(R"("INK3D %X %X %X\n",&GrPutChar3,&GrPrint3,&GrVPrint3;)");
    const auto code3 = test.addresses("INK3D ", {1, 1, 1});
    Check(code3[0] == symbols.exports.at("GrPutChar3") &&
              code3[1] == symbols.exports.at("GrPrint3") &&
              code3[2] == symbols.exports.at("GrVPrint3"),
          "Wrong transformed text entry");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
