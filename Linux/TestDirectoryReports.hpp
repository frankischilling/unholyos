#pragma once

static void VerifyDirectoryReports(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/DirectoryReportsProbe.HC"), true,
              true, true);
  test.cmd("    DRRun;");
  const auto [values, entries, doc] =
      test.addresses("DRRESULT ", {27 * 8, 8 * 8, 4096}, 1600);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "checks.bin", values, 27 * 8));
  const auto text =
      FileRead(CaptureGuestFile(vm, test.dir / "report.bin", doc, 4096));
  const auto code = ReadPhysical<8>(vm, entries);
  if (!test.reference) {
    const char *names[]{"DirTreeSerializeSize",
                        "DirTreeSerializeFill",
                        "DirTreeUnserialize2",
                        "FOFlatten",
                        "Size1",
                        "SizeRep1",
                        "SizeRep2"};
    for (size_t i = 0; i < std::size(names); i++)
      Check(code[i] == ReadBootExport(vm,names[i]),
            (std::string("Unexpected entry for ") + names[i]).c_str());
  }

  constexpr uint64_t expected[]{1, 1, 1, 1, 3, 328, 328, 1,    1,
                                1, 1, 1, 1, 1, 1,   1,   1036, 1,
                                1, 1, 1, 1, 1, 1,   1,   1,    128};
  for (size_t i = 0; i < std::size(expected); i++) {
    const auto result = ReadLE(data, 8 * i, 8);
    Check(result == expected[i],
          ("Directory report check " + std::to_string(i) + " returned " +
           std::to_string(result))
              .c_str());
  }
  // DocSave output from SizeRep2 followed by SizeRep on the original DVD.
  const std::string rows = R"(     1,028 $TR,"Sub"$
$ID,2$     1,024 $TR,"Deep"$
$ID,2$     1,024 $LK,"C.HC.Z",A="FI:B:/DR/Sub/Deep/C.HC.Z"$
$ID,-2$         4 $LK,"B.HC",A="FI:B:/DR/Sub/B.HC"$
$ID,-2$         8 $LK,"A.HC",A="FI:B:/DR/A.HC"$
)";
  const auto report =
      rows + "     1,036 $TR,\"B:/DR/*.HC*\"$\n$ID,2$" + rows + "$ID,-2$";
  Check(text.size() >= report.size() &&
            std::equal(report.begin(), report.end(), text.begin()) &&
            std::all_of(text.begin() + report.size(), text.end(),
                        [](auto c) { return !c; }),
        "DolDoc size report differs from the stock DVD");
  constexpr size_t size = 128 * 65 + 1;
  Check(test.in_memory(code[7], size), "Missing serialized directory");
  const auto tree =
      FileRead(CaptureGuestFile(vm, test.dir / "tree.bin", code[7], size));
  Check(tree.size() == size, "Wrong serialized directory length");
  for (size_t i = 0; i < 128; i++) {
    const auto pos = 65 * i;
    Check(tree[pos] == 1 && ReadLE(tree, pos + 1, 2) == 0 &&
              tree[pos + 3] == 'A' + i % 26 &&
              std::all_of(tree.begin() + pos + 4, tree.begin() + pos + 41,
                          [](auto c) { return !c; }) &&
              ReadLE(tree, pos + 41, 8) == 0x100000000ULL + i &&
              ReadLE(tree, pos + 49, 8) == 511 * i &&
              ReadLE(tree, pos + 57, 8) == 0x123456789ABC0000ULL + i,
          ("Bad serialized directory record " + std::to_string(i)).c_str());
  }
  Check(!tree.back(), "Missing directory terminator");
  vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/UtilityCallers.HC"),true,true,true);
  test.wait_text("Utility callers 7FFFFFFFFF 89 3603BA0108D64AFA DONE",900);
  test.wait_text("Missing callers 7FFFFFFFFF 40 F6F18A1A1A59DC08 DONE");
  test.wait_text("Utility symbols 111111 F DONE");
  test.upload(fs::absolute("Linux/Fixtures/CopyTreeMask.HC"),true,true,true);
  test.wait_text("Copy masks FFF FFF DONE",900);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Directory reports verified nested trees, stored and expanded "
               "sizes, sector rounding and DolDoc links\n";
}
