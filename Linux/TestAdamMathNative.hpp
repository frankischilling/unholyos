#pragma once

static void VerifyAdamMathNative(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(360s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    LoadReferenceWaveforms(test);
  test.upload(fs::absolute("Linux/Fixtures/AdamMathNativeProbe.HC"), true, true,
              true);
  const auto [data, status, times] =
      test.addresses("AMDATA ", {4096, 128, 24}, 1200);
  // One checksum per vector of 32 binary64 values from the stock DVD.
  constexpr uint64_t expected[]{
      0x53F1BCD6D00F707DULL, 0xC195F5D5936D95DBULL, 0x6310FD78147B920BULL,
      0xE7AAFB79D20A5692ULL, 0x1003B73C2A37148EULL, 0x8BFFFA2A74ADF9F9ULL,
      0x9BD9E93DF6467B18ULL, 0x8880A6AA6ACE1827ULL, 0x945A65CCAAD1CC66ULL,
      0x6CD046FC2D5D7797ULL, 0x786F7F77BAF77656ULL, 0xEBF9271DCE45BA18ULL,
      0x62CF37F4414E479AULL, 0xE146E4D18DA26397ULL, 0x13C16AAD53269679ULL,
      0x50709194417A42B6ULL};
  const auto values =
      FileRead(CaptureGuestFile(vm, test.dir / "values.bin", data, 4096));
  auto checksum = [](const auto &bytes, size_t index, size_t size) {
    uint64_t hash = 0;
    for (size_t j = index * size; j < (index + 1) * size; j++)
      hash = hash * 31 + bytes.at(j);
    return hash;
  };
  const auto flags = ReadPhysical<16>(vm, status);
  for (size_t i = 0; i < std::size(expected); i++) {
    Check(checksum(values, i, 256) == expected[i],
          ("Adam math differs at vector " + std::to_string(i)).c_str());
    Check(flags[i] == 255, "Incorrect complex pointer result or distance");
  }
  const auto us = ReadPhysical<3>(vm, times);
  std::cout << "CPoly us " << us[0] << " " << us[1] << " " << us[2]
            << std::endl;
  test.cmd(R"("AMSINE %X %X %X\n",am_sine,am_data,am_status;)");
  const auto sine = test.addresses("AMSINE ", {3072, 4096, 128});
  const auto state =
      FileRead(CaptureGuestFile(vm, test.dir / "sine.bin", sine[0], 3072));
  Check(checksum(state, 0, 1536) == 0x591C3187C868E32AULL,
        "Rising sine differs from Sup1Snd/SndMath.HC");
  Check(checksum(state, 1, 1536) == 0x4A9BB3B698049E17ULL,
        "Falling sine differs from Sup1Snd/SndMath.HC");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Verified 16 Adam math vectors and 128 sine states\n";
}
