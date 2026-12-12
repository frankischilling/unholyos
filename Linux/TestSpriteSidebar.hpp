#pragma once

static void VerifySpriteSidebar(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/SpriteSidebarProbe.HC"), true, true,
              true);
  test.cmd("    BarRun;");
  constexpr size_t record = 24 * sizeof(uint64_t), bytes = 512;
  constexpr uint64_t stock[]{
      0xef4b2ef29e61baacULL, 0x5adda4c8601f609aULL, 0x8234aab2eabe18a3ULL,
      0xff1c0dc3494128c6ULL, 0xac8a83c437abd832ULL, 0xe071d6a58f9d00afULL,
      0xcf286997b84e1bc1ULL, 0xf64b00a4d1f551cdULL, 0xc695595084b8965aULL,
      0x05432d5f6240d10aULL, 0x5fcbb7498d482bc7ULL, 0xda99cb69c4d8beaeULL,
      0xfd1cc85dcd192376ULL, 0x934a984dbd4148dbULL, 0x6e48d130db134d79ULL,
      0xdc90f3df63ef6be6ULL, 0xce5584d003b57fafULL};
  auto capture = [&](std::string_view name, size_t count, size_t group,
                     uint64_t values, uint64_t packed) {
    const auto data = FileRead(CaptureGuestFile(
        vm, test.dir / (std::string(name) + ".bin"), values, count * record));
    const auto frames = FileRead(CaptureGuestFile(
        vm, test.dir / (std::string(name) + ".raw"), packed, count * bytes));
    for (size_t i = 0; i < count; i += 16) {
      const auto n = std::min<size_t>(16, count - i);
      uint64_t hash = 0;
      for (size_t j = 0; j < n * record; j++)
        hash = hash * 31 + data[i * record + j];
      for (size_t j = 0; j < n * bytes; j++)
        hash = hash * 31 + frames[i * bytes + j];
      Check(hash == stock[group],
            ("Sprite sidebar differs in group " + std::to_string(group)).c_str());
      ++group;
    }
  };
  const auto [values, packed, times] =
      test.addresses("BARDATA ", {256 * record, 256 * bytes, 72}, 3600);
  capture("sidebar", 256, 0, values, packed);
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Sidebar 1024 rows in us, menu " << us[0] << " " << us[1] << " "
            << us[2] << ", ordered " << us[3] << " " << us[4] << " " << us[5]
            << ", reversed " << us[6] << " " << us[7] << " " << us[8] << std::endl;
  if (test.reference) {
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media, "Missing supplemental reference media directory");
    ChangeDVD(vm, fs::path(media) / "TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');");
  }
  const std::string root = test.reference ? "T:/" : "::/Home/Supplemental/";
  const std::string file = "Sup1Games/AfterEgypt/WaterRock.HC";
  const auto src = FileRead("Home/Supplemental/" + file);
  test.cmd("BarRock(\"" + root + file + ".Z\");");
  const auto [rock, frames, original] =
      test.addresses("BARROCK ", {4 * record, 4 * bytes, src.size()});
  Check(FileRead(CaptureGuestFile(vm, test.dir / "WaterRock.HC", original,
                                  src.size())) == src,
        "WaterRock.HC differs from the installed source");
  capture("sidebar-rock", 4, 16, rock, frames);
  std::cout << "Sidebar matched 256 edits and four WaterRock frames" << std::endl;
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
