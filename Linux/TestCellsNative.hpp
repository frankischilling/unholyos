#pragma once

static void VerifyCellsNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(270s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/CellsNativeProbe.HC"), true, true,
              true);
  test.cmd("    CellsRun;");
  test.wait_text("CELLSOFF 0 F FFFFFFFFFFFF");
  constexpr struct
  {
    const char *name;
    uint64_t hash;
  } expected[]{{"scrolled border", 0xb196418ce423527eULL},
               {"clipped border", 0xb4a613eff6555a2aULL},
               {"reversed border", 0x583fc0106b4861a4ULL},
               {"writable border characters", 0x5914a7acca0f5ed6ULL},
               {"full-width fill", 0x100530b15659e160ULL},
               {"clipped fill", 0x24b90ab67c8afb72ULL},
               {"reversed fill", 0x8e9c4d0c18cfc447ULL},
               {"formatted labels", 0xc6c3119c99c70ae3ULL},
               {"literal labels", 0xfc16e781475f1c8aULL},
               {"single cell", 0x1351d6a52e7d8024ULL},
               {"string", 0xaa3489c31d45b07dULL},
               {"attribute string", 0x62d98c360a7bb6dfULL},
               {"attribute run", 0xb2e0df178eb1e5c5ULL},
               {"combined layers", 0x421067107f2511a9ULL},
               {"DAC levels", 0x98fe24291d21d27aULL},
               {"palette and indices", 0x3b6cfad064c24678ULL}};
  constexpr size_t group = 32 * 8 * sizeof(uint64_t),
                   size = group * std::size(expected);
  const auto [values, times, standard] =
      test.addresses("CELLSDATA ", {size, 72, 1}, 1900);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "cells.bin", values, size));
  for (uint64_t i = 0; i < 64; i++) {
    const auto pos = 14 * group + i * 32;
    const auto r = i, g = 63 - i, b = i * 13 & 63;
    auto expand = [](uint64_t v) { return v * 65535 / 63; };
    const auto color = (expand(r) << 32) | (expand(g) << 16) | expand(b);
    Check(ReadLE(data, pos, 8) == color && ReadLE(data, pos + 8, 8) == r &&
              ReadLE(data, pos + 16, 8) == g && ReadLE(data, pos + 24, 8) == b,
          "VGA component quantization or expansion changed");
  }
  for (size_t i = 0; i < 32; i++) {
    const auto pos = 15 * group + i * 64;
    Check(ReadLE(data, pos + 32, 8) == i / 2 &&
              ReadLE(data, pos + 40, 8) == 1 && ReadLE(data, pos + 48, 8) == 0,
          "VGA indices, reset callback or lock changed");
  }
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == expected[i].hash,
          (std::string("Text or palette mismatch in ") + expected[i].name)
              .c_str());
  }
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Cells 4096 borders in us " << us[0] << " " << us[1] << " "
            << us[2] << " and fills in us " << us[3] << " " << us[4] << " "
            << us[5] << " and labels in us " << us[6] << " " << us[7] << " "
            << us[8] << std::endl;
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    Check(standard == symbols.exports.at("PaletteSetStd"),
          "Wrong palette callback");
    test.cmd(R"("CELLSCODE %X %X %X\n",&TextBorder,&TextRect,&TextPrint;)");
    const auto code = test.addresses("CELLSCODE ", {1, 1, 1});
    Check(code[0] == symbols.exports.at("TextBorder") &&
              code[1] == symbols.exports.at("TextRect") &&
              code[2] == symbols.exports.at("TextPrint"),
          "Wrong native text layer entry");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
