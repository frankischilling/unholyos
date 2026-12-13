#pragma once

static void VerifyHeapLog(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/HeapLogNativeProbe.HC"), true, true,
              true);
  test.cmd("    HLRun;");
  const auto [values, entries, doc] =
      test.addresses("HLRESULT ", {20 * 8, 5 * 8, 32768}, 1600);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "checks.bin", values, 20 * 8));
  const auto text =
      FileRead(CaptureGuestFile(vm, test.dir / "report.bin", doc, 32768));
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    const auto code = ReadPhysical<5>(vm, entries);
    const char *names[]{"HeapLogMAlloc", "HeapLogFree", "HeapLog",
                        "HeapLogAddrRep", "HeapLogSizeRep"};
    for (size_t i = 0; i < std::size(names); ++i)
      Check(code[i] == symbols.exports.at("__unholyos_holyc." +
                                          std::string(names[i]) + "Guest"),
            (std::string("Unexpected entry for ") + names[i]).c_str());
  }
  constexpr uint64_t expected[]{1, 1, 1, 48, 1, 1, 1, 1, 64, 1,
                                1, 1, 1, 1, 1, 1, 1, 4097, 2048, 1};
  for (size_t i = 0; i < std::size(expected); i++) {
    const auto result = ReadLE(data, 8 * i, 8);
    Check(result == expected[i], ("HeapLog check " + std::to_string(i) +
                                  " returned " + std::to_string(result)).c_str());
  }
  const std::string_view report(reinterpret_cast<const char *>(text.data()),
                                text.size());
  auto count = [&](std::string_view label, size_t expected_count) {
    size_t n = 0;
    for (size_t i = 0; (i = report.find(label, i)) != report.npos; i += label.size())
      n++;
    Check(n == expected_count,
          ("HeapLog found " + std::to_string(n) + " instances of " +
           std::string(label)).c_str());
  };
  count("HeapLog Not Active\n", 3);
  count("HeapLog Already Active\n", 1);
  count("$FG,5$00000040$FG$ ", 48);
  count("&HLReturn+0x0000", 51);
  count("00000040*00000020=00000800", 1);
  count("00000040*00000010=00000400", 1);
  count("00000040*00000001=00000040", 1);
  count("$FG,12$Total:00000C00$FG$\n", 2);
  count("$FG,12$Total:00000040$FG$\n", 1);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "HeapLog verified five frames, 4097 allocations and both reports\n";
}
