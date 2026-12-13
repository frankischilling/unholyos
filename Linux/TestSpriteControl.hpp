#pragma once

static void VerifySpriteControl(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/SpriteNativeProbe.HC"), true, true,
              true);
  test.upload(fs::absolute("Linux/Fixtures/SpriteControlProbe.HC"), true, true,
              true);
  test.cmd("    CtrlRun;");
  constexpr size_t record = 5120, area = 64 * 48;
  // The probe groups the input records by type. The last seven groups
  // cover gestures, both blink phases and the four WaterRock sprites.
  constexpr uint64_t stock[]{
      0x0000000000000000ULL, 0xf371133b087add8eULL, 0x4a725b37f45c3754ULL,
      0xffea6d82145fb120ULL, 0x9d300c244eda4a0bULL, 0xc814f383c859be80ULL,
      0xbbce739ac1b60480ULL, 0x2c602a7914b32a46ULL, 0x7affaea731e421ceULL,
      0x88785d08f210fdd2ULL, 0xd8fb7e2caac17f15ULL, 0x683ed16e72bb1f45ULL,
      0xe98b5f6853a3f06cULL, 0xb53f9a4ed66baa15ULL, 0xbb639083aabb9085ULL,
      0x2169533fa737e192ULL, 0x1092f270961dc032ULL, 0x5682b232e112bb7eULL,
      0xaf4e46f06dcc5260ULL, 0x66d7e46c775be31bULL, 0x36c95bdd4947bc59ULL,
      0xfd8b34bf02939dbdULL, 0xb0d97a8e78f7e10bULL, 0x443ef65602655c23ULL,
      0x1d45f45084054302ULL, 0x3c86ea6eb204cc2dULL, 0x3b96d20ffab29c25ULL,
      0x93cde8c90a1c2b40ULL, 0x7adc998749e3d0f4ULL, 0x60bf6a6bc303df3fULL,
      0xd68e06e2f474617fULL, 0x3942d373a67961c3ULL, 0x38792d47a3ab0000ULL,
      0x5d1bd0ade6274000ULL, 0x795f2a2c11788565ULL, 0x67069c395dbcf9e6ULL,
      0xec7d00b6546e01acULL, 0x9a98a16c3865d3bdULL, 0x75467a9d9c4e4631ULL};
  auto check = [&](const Bytes &data, size_t size, size_t group) {
    for (size_t i = 0; i < data.size(); i += size, ++group) {
      uint64_t hash = 0;
      for (size_t j = 0; j < size; ++j)
        hash = hash * 31 + data[i + j];
      Check(hash == stock[group],
            ("Sprite control points differ in group " + std::to_string(group)).c_str());
    }
  };
  const auto [values, pixels, times] =
      test.addresses("CTRLDATA ", {528 * record, 2 * area, 72}, 3600);
  check(FileRead(CaptureGuestFile(vm, test.dir / "control.bin", values,
                                   528 * record)), 16 * record, 0);
  check(FileRead(CaptureGuestFile(vm, test.dir / "handles.raw", pixels,
                                   2 * area)), area, 33);
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Control 4096 points in us, queue " << us[0] << " " << us[1]
            << " " << us[2] << ", 32 moves " << us[3] << " " << us[4] << " "
            << us[5] << ", free " << us[6] << " " << us[7] << " " << us[8]
            << std::endl;
  if (test.reference) {
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media, "Missing supplemental reference media directory");
    ChangeDVD(vm, fs::path(media) / "TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');");
  }
  const std::string root = test.reference ? "T:/" : "::/Home/Supplemental/";
  const std::string file = "Sup1Games/AfterEgypt/WaterRock.HC";
  const auto src = FileRead("Home/Supplemental/" + file);
  test.cmd("CtrlRock(\"" + root + file + ".Z\");");
  const auto [rock, original, clock] =
      test.addresses("CTRLROCK ", {4 * record, src.size(), 72});
  Check(clock == times &&
            FileRead(CaptureGuestFile(vm, test.dir / "WaterRock.HC", original,
                                      src.size())) == src,
        "WaterRock.HC differs from the installed source");
  check(FileRead(CaptureGuestFile(vm, test.dir / "control-rock.bin", rock,
                                   4 * record)), record, 35);
  std::cout << "Control matched 528 cases, both blink phases and four WaterRock frames"
            << std::endl;
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
