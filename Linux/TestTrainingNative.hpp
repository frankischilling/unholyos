#pragma once

static void VerifyTrainingNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/TrainingNativeProbe.HC"), true, true,
              true);
  test.cmd("    TrainingRun;");
  constexpr size_t keys = 256 * 192, sort = 64 * 16, tips = 4 * 4096;
  const auto [key_data, sort_data, tip_data] =
      test.addresses("TRDATA ", {keys, sort, tips}, 3600);
  auto verify = [](const Bytes &bytes, uint64_t stock, const char *file) {
    uint64_t hash = 0;
    for (auto b : bytes)
      hash = hash * 31 + b;
    Check(hash == stock,
          (std::string("Training output differs in ") + file).c_str());
  };
  auto entries =
      FileRead(CaptureGuestFile(vm, test.dir / "keys.bin", key_data, keys));
  if (test.reference) {
    verify(entries, 0x2700dbf4fe2bc313ULL, "stock key descriptions");
    // Keep keys.bin intact. Only the DVD stores Training.HC compressed.
    constexpr std::string_view path = "FL:T:/Adam/Training.HC";
    for (size_t i = 0; i < 9; i++) {
      auto *row = entries.data() + i * 192;
      std::string_view line(reinterpret_cast<const char *>(row), 128);
      const auto pos = line.find(path);
      Check(pos != line.npos && line.substr(pos + path.size(), 3) == ".Z,",
            "Missing stock training link");
      auto *ext = row + pos + path.size();
      std::move(ext + 2, row + 128, ext);
      row[126] = row[127] = 0;
    }
  }
  verify(entries, 0x3daa4724d94b4d27ULL, "key descriptions");
  verify(FileRead(CaptureGuestFile(vm, test.dir / "sort.bin", sort_data, sort)),
         0xefa5b6b173f525e0ULL, "sort keys");
  verify(FileRead(CaptureGuestFile(vm, test.dir / "tips.bin", tip_data, tips)),
         0x3ac7c0bd7b0537a7ULL, "tips");
  std::cout << "Training matched 256 key descriptions, 128 comparisons and "
               "four tips\n";
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
