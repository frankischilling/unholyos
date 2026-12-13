#pragma once

static void VerifyTaskCleanup(CCharacterGraphicsTest &test, unsigned cpus)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/TaskCleanupProbe.HC"), true, true,
              true);
  test.cmd("    TaskCleanupRun;");
  const size_t count = cpus > 1 ? 32 : 24;
  const auto [values, entries, cores] =
      test.addresses("TCRESULT ", {count * 8, 24, 8}, 800);
  Check(ReadPhysical<1>(vm, cores)[0] == cpus, "Unexpected processor count");
  const auto data = FileRead(
      CaptureGuestFile(vm, test.dir / "checks.bin", values, count * 8));
  if (!test.reference) {
    const auto symbols = ReadBootSymbols(vm);
    const auto code = ReadPhysical<3>(vm, entries);
    constexpr const char *names[]{"TaskKillDying", "Core0StartMP",
                                  "CoreAPSethTask"};
    for (size_t i = 0; i < std::size(names); i++)
      Check(code[i] == symbols.exports.at(names[i]),
            (std::string("Unexpected task entry for ") + names[i]).c_str());
  }
  for (size_t i = 0; i < count; i++)
    Check(ReadLE(data, i * 8, 8) == 1,
          ("Task cleanup check " + std::to_string(i) + " failed").c_str());
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Task cleanup matched " << count << " checks with " << cpus
            << (cpus == 1 ? " CPU\n" : " CPUs\n");
}
