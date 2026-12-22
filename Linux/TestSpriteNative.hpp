#pragma once

static void VerifySpritePaths(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(240s);
  test.upload(fs::absolute("Linux/Fixtures/SpritePathProbe.HC"), true, true,
              true);
  test.cmd("    PathRun;");
  constexpr size_t group = 16 * 112 * sizeof(uint64_t), bytes = 16 * group;
  const auto [values, times, entry] =
      test.addresses("PATHDATA ", {bytes, 80, 1}, 2400);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "paths.bin", values, bytes));
  const auto us = ReadPhysical<10>(vm, times);
  for (size_t i = 0; i < std::size(us); i++) {
    if (i % 5 == 0)
      std::cout << (i ? ", extents" : "32768 packed steps in us, XOR");
    std::cout << " " << us[i];
  }
  std::cout << std::endl;
  // Each group covers 16 padded bitmaps with the depth, clipping and
  // callback state left by GrSpritePlot.HC on the stock DVD.
  constexpr uint64_t stock[]{
      0x9c22d69ad9c28929ULL, 0xc415d86c58a12b82ULL, 0xca1cfd4d790e9e55ULL,
      0xac561201ccec559dULL, 0x9a1e13a07976a65dULL, 0x5019f0ed3a438800ULL,
      0xaa9187ecf6675d34ULL, 0x5c0e747225252bdbULL, 0x82fd03ae7d04a9edULL,
      0x608a2f500631ca4cULL, 0x740322841c79c822ULL, 0x7828f62639c426ceULL,
      0x4dfe1248f4cb910fULL, 0x209a15e70d842058ULL, 0x50c59fa98ab7d41eULL,
      0xb77683bfa582efb2ULL};
  static_assert(bytes == std::size(stock) * group);
  for (size_t i = 0; i < std::size(stock); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == stock[i],
          ("Sprite path mismatch in group " + std::to_string(i)).c_str());
  }
  std::cout << "Matched 256 sprite paths and overlapping text draws\n";
}

static void VerifySpriteNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/SpriteHeapProbe.HC"),true,true,true);
  const auto screen=test.visible(test.wait_text(" DONE"));
  if (screen.find("Sprite heap 3FFFFFF DONE")==screen.npos)
    throw std::runtime_error("Sprite heap mismatch\n"+screen);
  std::cout<<"Sprite heap 3FFFFFF DONE\n";
  test.upload(fs::absolute("Linux/Fixtures/SpriteNativeProbe.HC"), true, true,
              true);
  // DrawCase folds depth values into a[1] and only writes a[13] for matrices.
  test.cmd("    MemSet(draw_data,0,sizeof(draw_data));DrawRun;");
  constexpr size_t group = 16 * 14 * sizeof(uint64_t), bytes = 48 * group;
  const auto [values, times, entry] =
      test.addresses("DRAWDATA ", {bytes, 72, 1}, 2400);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "draw.bin", values, bytes));
  // Sixteen cases per group, starting with the thirty types in Gr.HH.
  // The rest cover transforms, callbacks, conversions and the size table.
  constexpr uint64_t stock[]{
      0x8b4383bbcc318b08ULL, 0x657a7279fbed55f5ULL, 0xf6e1d07514aeb3ebULL,
      0xbbd721b0ca2445b4ULL, 0x0ab2b84906c4a8e7ULL, 0x2869f141cfc9cff3ULL,
      0xee47fd1492b29e36ULL, 0x54c16bccd84414d7ULL, 0x0033a539bf7a3538ULL,
      0x72aa6328a04c8be4ULL, 0xd8ada3382834c4b3ULL, 0x8990a02d92e45d23ULL,
      0x63452fa0b40fc6bcULL, 0x93d3e41ecc78ab00ULL, 0x8e07454ac37cc476ULL,
      0xc1967b35da43eaaeULL, 0x8dde999e3b7ab6fdULL, 0x43f76a6927bea1edULL,
      0xdaa2108bbd44da8dULL, 0x587c6646752cf08eULL, 0xc7bcf0b689e5aa52ULL,
      0x1727090fb79ee483ULL, 0x65e8ffaee8d0804bULL, 0x4178f5f281787448ULL,
      0xc79ede28cc789f6eULL, 0xf039bb5da0f7ca85ULL, 0xef8f809d3113abc2ULL,
      0x3904bbcb11524837ULL, 0x241d0ab36fb642e6ULL, 0x68f4fb80dde4c65dULL,
      0x1dfb61ba58fb516cULL, 0x1f2a16fd5c0201b9ULL, 0x50c2350237e8bd1aULL,
      0xfee47435f1b8053fULL, 0x623142ad3c4eb162ULL, 0xd5cd9f277d23a21fULL,
      0x5fd1537c357ddda5ULL, 0x3e91f521537f9f73ULL, 0x1db3b8efebd6c764ULL,
      0x0934657eca9b731fULL, 0xd07129f6ecd9b566ULL, 0x52fa141f57016234ULL,
      0xbe05a4f8ef4b1a27ULL, 0x5349b26a93e154a8ULL, 0xe9e26affb0c7f67cULL,
      0x84a44c35207b745cULL, 0x97a92878320c73a2ULL, 0x93e60034b0337b99ULL};
  static_assert(bytes == std::size(stock) * group);
  for (size_t i = 0; i < std::size(stock); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    Check(hash == stock[i],
          ("Sprite drawing mismatch in group " + std::to_string(i)).c_str());
  }
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Draw batch in us, points " << us[0] << " " << us[1] << " "
            << us[2] << ", paths " << us[3] << " " << us[4] << " " << us[5]
            << ", matrices " << us[6] << " " << us[7] << " " << us[8]
            << std::endl;
  VerifySpritePaths(test);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
