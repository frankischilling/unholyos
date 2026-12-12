#pragma once

static void VerifyFaceNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(270s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/FaceNativeProbe.HC"), true, true,
              true);
  test.cmd("    FCRun;");
  constexpr struct
  {
    const char *name;
    uint64_t hash;
  } expected[]{{"flat XOR triangle", 0x5a9a2d68ca9eeac6ULL},
               {"probability rectangle", 0xcdef4cb319ef4dffULL},
               {"depth XOR", 0x8e3d698d7025e562ULL},
               {"checkerboard", 0xdfaef7659518651aULL},
               {"probability", 0xdad3a377167d7406ULL},
               {"collision", 0x04079518b4262738ULL},
               {"nearest and extents", 0xdd198d7d9704444aULL},
               {"on top", 0xb25d3224eada4d6fULL},
               {"top task", 0xb25d3224eada4d6fULL},
               {"polygon", 0x99303429cf59d60aULL},
               {"custom polygon", 0x9860bf7630226a38ULL},
               {"3D rectangle", 0xf38c10bc2b302740ULL},
               {"mesh", 0x3d97eeb777293c91ULL},
               {"mesh callbacks", 0x8c81451a4be35c4bULL},
               {"custom lighting", 0x1505a207992096a1ULL},
               {"edited triangle", 0x2ca7f9c32ae0fffcULL},
               {"horizontal depth limit", 0xde8498a73a07980eULL},
               {"vertical depth limit", 0x87bdade38d083d30ULL},
               {"small circles", 0x819378d53e058d9eULL},
               {"large circles", 0x61ef47f71ebe0d64ULL},
               {"thick lines", 0xa80924f6d23b0fc1ULL},
               {"skipped starts", 0x4f4f746a38b33d1dULL},
               {"reflected lines", 0x84a679db91e1e62cULL},
               {"borders", 0xf82663223fe59f45ULL},
               {"horizontal caps", 0x40c6b3bbab0fc903ULL},
               {"vertical caps", 0x7f2e82a2e3bf5a06ULL},
               {"depth window", 0x55e9dd100b466cd5ULL},
               {"scaled bitmap", 0x69891dd0dbb74d41ULL},
               {"skewed bitmap", 0xfc8699097d08a918ULL},
               {"scaled sprite", 0xe164957a879f5161ULL},
               {"skewed sprite", 0x746210b328f0ad38ULL},
               {"sprite transform callback", 0x1af62feab6c517e3ULL},
               {"covered window", 0x7b5ee88edfec88dcULL},
               {"overlapping bitmap", 0x3fb2437ec92bf85aULL}};
  constexpr size_t group = 32 * 8 * sizeof(uint64_t),
                   size = group * std::size(expected);
  const auto [values, times, mesh] =
      test.addresses("FCDATA ", {size, 48, 1}, 1800);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "faces.bin", values, size));
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == expected[i].hash,
          (std::string("Raster mismatch in ") + expected[i].name).c_str());
  }
  const auto us = ReadPhysical<6>(vm, times);
  std::cout << "Face 512 triangles in us " << us[0] << " " << us[1] << " "
            << us[2] << " and 128 four-face meshes in us " << us[3] << " "
            << us[4] << " " << us[5] << std::endl;
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    Check(mesh == symbols.exports.at("Gr3Mesh"), "Wrong native mesh entry");
    test.cmd(R"("FCCODE %X %X %X\n",&GrFillTri0,&GrFillPoly3,&GrLine3;)");
    const auto code = test.addresses("FCCODE ", {1, 1, 1});
    Check(code[0] == symbols.exports.at("GrFillTri0") &&
              code[1] == symbols.exports.at("GrFillPoly3") &&
              code[2] == symbols.exports.at("GrLine3"),
          "Wrong native polygon or line entry");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
