#pragma once

static void VerifyDCFills(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  test.upload(fs::absolute("Linux/Fixtures/DCFillProbe.HC"), true, true, true);
  constexpr size_t cases = 2 * 66 * 4, colors = 208, depths = 800;
  const auto [body, depth, meta] =
      test.addresses("DFFILLS ", {cases * colors, cases * depths, 5 * 8});
  const auto entries = ReadPhysical<5>(vm, meta);
  if (!test.reference) {
    Check(entries[0] == ReadBootExport(vm,"DCFill") &&
              entries[1] == ReadBootExport(vm,"DCClear") &&
              entries[2] == ReadBootExport(vm,"DCDepthBufRst"),
          "Wrong native fill entry");
  }
  Check(entries[3] == 1 && entries[4] == cases,
        "DCDepthBufRst changed a depth pointer");
  const auto pixels = CaptureCompilerMemory(vm, test.dir / "fill-color.bin",
                                            body, cases * colors);
  const auto z = CaptureCompilerMemory(vm, test.dir / "fill-depth.bin", depth,
                                       cases * depths);
  for (size_t i = 0; i < cases; i++) {
    const size_t offset = i % 4 + 1, stride = i / 4 % 66;
    const auto count = stride * (i < cases / 2 ? 1 : 3);
    const uint8_t color = offset == 1 ? 0 : offset == 2 ? 255 : i & 255;
    for (size_t j = 0; j < colors; j++) {
      const bool inside = j >= offset && j < offset + count;
      Check(pixels[i * colors + j] == (inside ? color : 0xA5),
            "DCFill or DCClear missed a byte or crossed the bitmap");
    }
    for (size_t j = 0; j < depths; j++) {
      const bool inside = j >= offset && j < offset + 4 * count;
      const auto byte = (j - offset) % 4 == 3 ? 0x7F : 0xFF;
      Check(z[i * depths + j] == (inside ? byte : 0x5A),
            "DCDepthBufRst missed a byte or crossed the depth buffer");
    }
  }
  test.cmd("Free(df_color);Free(df_depth);");
  std::cout << "DC fills matched " << cases
            << " guarded color and depth buffers\n";
}

static void VerifyDCNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(260s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/DCStorageProbe.HC"),true,true,true);
  const auto screen=test.visible(test.wait_text(" DONE"));
  if (screen.find("DC storage 1FFF DONE")==screen.npos)
    throw std::runtime_error("DC storage mismatch\n"+screen);
  std::cout<<"DC storage 1FFF DONE\n";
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
    Check(lighting == ReadBootExport(vm,"DCLighting"),
          "Wrong default lighting entry");
    test.cmd(R"("DRCODE %X %X %X\n",&DCNew,&DCSave,&DCMono;)");
    const auto code = test.addresses("DRCODE ", {1, 1, 1});
    Check(code[0] == ReadBootExport(vm,"DCNew") &&
              code[1] == ReadBootExport(vm,"DCSave") &&
              code[2] == ReadBootExport(vm,"DCMono"),
          "Wrong native device context entry");
  }
  test.setup_ram_disk("drbd",'B',4095);
  test.cmd("DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/BitmapDiffProbe.HC"), true, true,
              true);
  test.wait_text("bitmap diff 7F E76D01B74919B2D4");
  test.cmd("DocClear(,1);");
  test.upload(fs::absolute("Linux/Fixtures/CaptureProbe.HC"), true, true, true);
  test.wait_text("capture probe 7F");
  VerifyDCFills(test);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
