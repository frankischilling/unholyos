#pragma once

static void VerifySpriteCodec(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/SpriteCodecProbe.HC"), true, true,
              true);
  test.cmd("    CodecRun;");
  constexpr size_t group = 8 * 12 * sizeof(uint64_t), bytes = 32 * group,
                   text = 32 * 8 * 512;
  const auto [results, strings, times] =
      test.addresses("CODECDATA ", {bytes, text, 72}, 2700);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "codec.bin", results, bytes));
  const auto code =
      FileRead(CaptureGuestFile(vm, test.dir / "source.bin", strings, text));
  // Group zero pairs short documents with raw bitmap records. Groups
  // 1 through 29 follow the sprite types. The last two check exceptions.
  constexpr uint64_t stock[]{
      0x5aaf6d050777953cULL, 0xc1bf2c88e3675d5aULL, 0xc1bf2c88e3675d5aULL,
      0x8202ebaa08d15f73ULL, 0x1458f9d4095a3aa3ULL, 0x0525997b408e6bc9ULL,
      0x0525997b408e6bc9ULL, 0x651ad1153970b3f2ULL, 0x683e68caa10935cbULL,
      0x0b9fb5db25fb0124ULL, 0x319300044d1e0c60ULL, 0xc98299b3c05190f4ULL,
      0x45f98372a99d506cULL, 0x45f98372a99d506cULL, 0x5091203c05df614fULL,
      0x127565334d677224ULL, 0xe90b2eca5685715cULL, 0xe607078c8c0c3cb0ULL,
      0xe607078c8c0c3cb0ULL, 0x387481d5071071dbULL, 0x387481d5071071dbULL,
      0xe5342d015ef30f1aULL, 0xe5342d015ef30f1aULL, 0x8c41a20e8602ffa4ULL,
      0xcf9d39f4feed498aULL, 0xcf9d39f4feed498aULL, 0x167f2da53cef852aULL,
      0x89a339f826bebbafULL, 0x498992e178354862ULL, 0xb37959911988e1f5ULL,
      0xee91a20a38f3b292ULL, 0x365a20b88c2175f0ULL};
  static_assert(std::size(stock) == bytes / group);
  for (size_t i = 0; i < std::size(stock); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    for (size_t j = 0; j < 8 * 512; j++)
      hash = hash * 31 + code[i * 8 * 512 + j];
    if (hash != stock[i]) {
      std::cerr << "Codec " << i << " " << std::hex << hash << std::dec << "\n";
      throw std::runtime_error(
          "Sprite text or parser result differs in group " + std::to_string(i));
    }
  }
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Codec batch in us, bitmap " << us[0] << " " << us[1] << " "
            << us[2] << ", path " << us[3] << " " << us[4] << " " << us[5]
            << ", read " << us[6] << " " << us[7] << " " << us[8] << std::endl;
  if (test.reference) {
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media, "Missing supplemental reference media directory");
    ChangeDVD(vm, fs::path(media) / "TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');");
  }
  const std::string root = test.reference ? "T:/" : "::/Home/Supplemental/";
  const std::string file = "Sup1Games/AfterEgypt/WaterRock.HC";
  const auto path = root + file + ".Z";
  const auto expected = FileRead("Home/Supplemental/" + file);
  test.cmd("U8 *rock_path=\"" + path + "\";");
  test.cmd("I64 rock_len;U8 *rock_buf=FileRead(rock_path,&rock_len);");
  test.cmd(R"("        ROCKSOURCE %X %X %X\n",rock_buf,&rock_len,&rock_buf;)");
  const auto fields = test.addresses("ROCKSOURCE ", {expected.size(), 8, 8});
  Check(ReadPhysical<1>(vm, fields[1])[0] == expected.size() &&
            FileRead(CaptureGuestFile(vm, test.dir / "WaterRock.HC", fields[0],
                                      expected.size())) == expected,
        "WaterRock.HC differs from the installed source");
  test.cmd("Free(rock_buf);CodecRock(rock_path);");
  const auto [sizes, src, packed] =
      test.addresses("ROCKDATA ", {96, 4 * 8192, 4 * 2048});
  const auto lengths = ReadPhysical<12>(vm, sizes);
  const auto saved = FileRead(
      CaptureGuestFile(vm, test.dir / "rock-source.bin", src, 4 * 8192));
  const auto frames =
      FileRead(CaptureGuestFile(vm, test.dir / "rock.bin", packed, 4 * 2048));
  constexpr uint64_t rock[]{0xf82f84e956214455ULL, 0xc39b43eea9fb84bbULL,
                            0xe8cc717ab8002fb5ULL, 0x8449334734fba657ULL};
  for (size_t i = 0; i < std::size(rock); i++) {
    auto n = lengths[i * 3 + 1], size = lengths[i * 3 + 2];
    Check(n && n <= 8192 && size && size <= 2048,
          "Invalid WaterRock frame size");
    uint64_t hash = lengths[i * 3];
    for (size_t j = 0; j < n; j++)
      hash = hash * 31 + saved[i * 8192 + j];
    for (size_t j = 0; j < size; j++)
      hash = hash * 31 + frames[i * 2048 + j];
    std::cout << "WaterRock " << i << " " << std::hex << hash << std::dec
              << " original " << lengths[i * 3] << " text " << n << " packed "
              << size << std::endl;
    Check(hash == rock[i], "WaterRock sprite conversion differs from TempleOS");
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
