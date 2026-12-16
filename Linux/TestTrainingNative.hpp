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
  verify(FileRead(CaptureGuestFile(vm, test.dir / "keys.bin", key_data, keys)),
         0x2700dbf4fe2bc313ULL, "key descriptions and Training.HC.Z source links");
  verify(FileRead(CaptureGuestFile(vm, test.dir / "sort.bin", sort_data, sort)),
         0xefa5b6b173f525e0ULL, "sort keys");
  verify(FileRead(CaptureGuestFile(vm, test.dir / "tips.bin", tip_data, tips)),
         0x3ac7c0bd7b0537a7ULL, "tips");
  std::cout << "Training matched 256 key descriptions, 128 comparisons and "
               "four tips\n";
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
