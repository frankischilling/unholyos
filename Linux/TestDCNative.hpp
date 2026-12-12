#pragma once

static void VerifyDCNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(260s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/DCNativeProbe.HC"), true, true,
              true);
  test.cmd("    DRRun;");
  constexpr struct
  {
    const char *name;
    uint64_t hash;
  } expected[]{{"axial lighting", 0x6d8c7a95f0a56f70ULL},
               {"slanted lighting", 0x273db322baf405e6ULL},
               {"degenerate lighting", 0xaa3cb20ccbed36e0ULL},
               {"mixed normals", 0x7eb3d79ccc2e9227ULL},
               {"wide normals", 0xb669131ed40802e0ULL},
               {"fixed scale", 0x00c85efb439f8a75ULL},
               {"reset", 0x7fea08f222fd6c8eULL},
               {"alias", 0xa04982661b7ef4f5ULL},
               {"copy and depth", 0x0b82050b6e0ec097ULL},
               {"color changes", 0x8414ee14ad54266fULL},
               {"raw GR", 0x9264121a8e885f6aULL},
               {"compressed GR", 0xa7dfd0a88fce4ba1ULL},
               {"null bitmap", 0x5d9713e005fb00b9ULL},
               {"replacements", 0x766aa10ce4d4e9bdULL},
               {"square root rounding", 0xf88d5b08b8a1de3cULL},
               {"short final word", 0x91ca9af00f352159ULL},
               {"screen palettes and callbacks", 0x0656a7b00fc0a900ULL}};
  constexpr size_t group = 32 * 8 * sizeof(uint64_t),
                   size = group * std::size(expected);
  const auto [values, times, lighting] =
      test.addresses("DRDATA ", {size, 48, 1}, 1800);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "dc.bin", values, size));
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == expected[i].hash,
          (std::string("Device context mismatch in ") + expected[i].name)
              .c_str());
  }
  const auto us = ReadPhysical<6>(vm, times);
  std::cout << "DC 8192 lights in us " << us[0] << " " << us[1] << " " << us[2]
            << " and four 640x480 color passes in us " << us[3] << " " << us[4]
            << " " << us[5] << std::endl;
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    Check(lighting == symbols.exports.at("DCLighting"),
          "Wrong default lighting entry");
    test.cmd(R"("DRCODE %X %X %X\n",&DCNew,&DCSave,&DCMono;)");
    const auto code = test.addresses("DRCODE ", {1, 1, 1});
    Check(code[0] == symbols.exports.at("DCNew") &&
              code[1] == symbols.exports.at("DCSave") &&
              code[2] == symbols.exports.at("DCMono"),
          "Wrong native device context entry");
  }
  test.cmd("CBlkDev *drbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("drbd->max_blk=4095;BlkDevAdd(drbd,,0,1);");
  test.cmd("DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/BitmapDiffProbe.HC"), true, true,
              true);
  test.wait_text("bitmap diff 7F E76D01B74919B2D4");
  test.cmd("DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/CaptureProbe.HC"), true, true, true);
  test.wait_text("capture probe 7F");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
