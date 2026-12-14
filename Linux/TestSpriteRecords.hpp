#pragma once

static void VerifySpriteRecords(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/SpriteRecordsProbe.HC"), true, true,
              true);
  // JIT globals can reuse heap contents. The hashes include unused fields
  // in the last two groups and the bytes after each summary's terminator.
  test.cmd("MemSet(record_data,0,sizeof(record_data));");
  test.cmd("MemSet(record_text,0,sizeof(record_text));");
  test.cmd("    RecordRun;");
  constexpr size_t group = 16 * 10 * sizeof(uint64_t), bytes = 32 * group,
                   length = 30 * 16 * 96;
  const auto [values, strings, times] =
      test.addresses("RECORDDATA ", {bytes, length, 72}, 2100);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "records.bin", values, bytes));
  const auto labels = FileRead(
      CaptureGuestFile(vm, test.dir / "summaries.bin", strings, length));
  // Each group contains 16 reference cases. The first 30 are in Gr.HH
  // element order, followed by the live size table and signed lengths.
  constexpr uint64_t expected[]{
      0x5b286f0bb4f035f9ULL, 0x9580052cb1f0fbc7ULL, 0x011a2bd2f2abead1ULL,
      0xfc643f336ee2af78ULL, 0x3bb788dee6f712fbULL, 0x7c3db6aded22b091ULL,
      0x3e24506ad2f031ffULL, 0x2fc97c9a9d1b99d6ULL, 0xd279e17ba2b2a766ULL,
      0x0b49bb73eb9f9674ULL, 0x82e55f32f60c12fdULL, 0xe5000813e424e2d2ULL,
      0x36d45687ad0fd32cULL, 0xa399ecf09dbdb498ULL, 0x342a692b79635d80ULL,
      0x8bbff0db5f45a565ULL, 0xfb101ae4c00fa55cULL, 0x73cba7abdcdccc58ULL,
      0xdc702ce4b58c2490ULL, 0xc1d301f455085f57ULL, 0x937a8447127211e1ULL,
      0x46cecc297e51a84fULL, 0x91d3f1544810a0b6ULL, 0xeedf80e077c7a487ULL,
      0x16f8e6af73586bb4ULL, 0x82bfde6d9ddf7109ULL, 0xee662d61327ae10cULL,
      0x6ba7ccd75b0b841eULL, 0x710a5f686bfabff4ULL, 0xc6175ad553269a38ULL,
      0xa3e06ef997687de0ULL, 0x2e29dee093dfb630ULL};
  static_assert(bytes == std::size(expected) * group);
  for (size_t i = 0; i < std::size(expected); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < group; j++)
      hash = hash * 31 + data[i * group + j];
    if (i < 30)
      for (size_t j = 0; j < 16 * 96; j++)
        hash = hash * 31 + labels[i * 16 * 96 + j];
    Check(hash == expected[i],
          ("Sprite record mismatch in group " + std::to_string(i)).c_str());
  }
  const auto us = ReadPhysical<9>(vm, times);
  std::cout << "Records 65536 elements in us, size " << us[0] << " " << us[1]
            << " " << us[2] << ", mask " << us[3] << " " << us[4] << " "
            << us[5] << ", selection " << us[6] << " " << us[7] << " " << us[8]
            << std::endl;
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
