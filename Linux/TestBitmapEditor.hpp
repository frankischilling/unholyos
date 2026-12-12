#pragma once

static void VerifyBitmapEditor(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/BitmapEditorProbe.HC"), true, true,
              true);
  test.cmd("    PaintRun;");
  constexpr size_t group = 16 * 16 * sizeof(uint64_t), area = 16 * 32 * 20;
  const auto [values, pixels, times] =
      test.addresses("PAINTDATA ", {16 * group, 16 * area, 72}, 2400);
  const auto data = FileRead(
      CaptureGuestFile(vm, test.dir / "paint.bin", values, 16 * group));
  const auto frames =
      FileRead(CaptureGuestFile(vm, test.dir / "paint.raw", pixels, 16 * area));
  constexpr uint64_t stock[]{
      0xa657de4dea97e1a5ULL, 0x6fb330c3b238463fULL, 0xde3e11e0692e7a4eULL,
      0x72f5694d2c2912d1ULL, 0x668db10dbffdfd6bULL, 0x0e51f64ca210bb3cULL,
      0x4d64d18976de5a08ULL, 0x08b27fc2fb61f472ULL, 0x678d5283cdd24d05ULL,
      0xa578f04ba18cb6d3ULL, 0xcf7f21cc10ab1015ULL, 0x1c38e8b820944c62ULL,
      0x0aaeee96ffeff359ULL, 0x24a0a3743941f836ULL, 0x4b215324dd573bbcULL,
      0x1edee8a09509d1c1ULL};
  for (size_t i = 0; i < std::size(stock); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    for (size_t j = 0; j < area; j++)
      hash = hash * 31 + frames[i * area + j];
    Check(
        hash == stock[i],
        ("Bitmap editor results differ in group " + std::to_string(i)).c_str());
  }
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Paint batch in us, outline " << us[0] << " " << us[1] << " "
            << us[2] << ", etch " << us[3] << " " << us[4] << " " << us[5]
            << ", trim " << us[6] << " " << us[7] << " " << us[8] << std::endl;
  if (test.reference) {
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media, "Missing supplemental reference media directory");
    ChangeDVD(vm, fs::path(media) / "TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');");
  }
  const std::string root = test.reference ? "T:/" : "::/Home/Supplemental/";
  const std::string file = "Sup1Games/Pilgrims/NewEngland.GR";
  const auto src = FileRead("Home/Supplemental/" + file);
  test.cmd("PaintMap(\"" + root + file + ".Z\");");
  constexpr size_t bytes = 1016 * 1427;
  const auto [original, info, result] =
      test.addresses("PAINTMAP ", {src.size(), 40, bytes}, 3600);
  const auto map = ReadPhysical<5>(vm, info);
  Check(map[0] == src.size() && map[1] == 1011 && map[2] == 1427 &&
            FileRead(CaptureGuestFile(vm, test.dir / "NewEngland.GR", original,
                                      src.size())) == src,
        "NewEngland.GR differs from the installed map");
  const auto edited = FileRead(
      CaptureGuestFile(vm, test.dir / "NewEngland.raw", result, bytes));
  uint64_t hash = 0;
  for (auto byte : edited)
    hash = hash * 31 + byte;
  std::cout << "Paint map " << std::hex << hash << std::dec
            << " in us, outline " << map[3] << ", etch " << map[4] << std::endl;
  Check(hash == 0x674da40bbe72d0b0ULL,
        "NewEngland.GR outline or etch differs from TempleOS");
  test.cmd("Free(paint_src);DCDel(paint_dc);6*7;");
  test.wait_text("ans=0x0000002A=42");
}
