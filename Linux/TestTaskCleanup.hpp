#pragma once

static void VerifyTaskCleanup(CCharacterGraphicsTest &test, unsigned cpus)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/TaskCleanupProbe.HC"), true, true,
              true);
  test.upload(fs::absolute("Linux/Fixtures/TaskLifetimeProbe.HC"), true, true, true);
  test.cmd("    TaskLifetimeRun;");
  test.wait_text("Task lifetime FFF DONE");
  if (!test.reference) {
    const auto code=ReadPhysical<4>(vm,test.addresses("TLADDR ",{32,8,8})[0]);
    constexpr const char *names[]{"TaskInit","TaskDel","TaskStkNew","TaskEnd"};
    for (size_t i=0;i<std::size(names);i++)
      Check(code[i]==ReadBootExport(vm,names[i]),
            (std::string("Unexpected task entry for ")+names[i]).c_str());
  }
  std::cout << "Task lifetime FFF DONE\n";
  test.upload(fs::absolute("Linux/Fixtures/TaskExitProbe.HC"),true,true,true);
  test.wait_text("Exit frames 1FF DONE");
  std::cout<<"Exit frames 1FF DONE\n";
  test.upload(fs::absolute("Linux/Fixtures/FocusExit.HC"),true,true,true);
  test.wait_text("Exit hook F DONE");
  test.wait_text("Focus exit FF DONE");
  std::cout<<"Exit hook F DONE\nFocus exit FF DONE\n";
  test.upload(fs::absolute("Linux/Fixtures/TaskHeapProbe.HC"),true,true,true);
  test.wait_text("Task heap FF DONE");
  std::cout << "Task heap FF DONE\n";
  test.cmd("    TaskCleanupRun;");
  const size_t count = cpus > 1 ? 32 : 24;
  const auto [values, entries, cores] =
      test.addresses("TCRESULT ", {count * 8, 24, 8}, 800);
  Check(ReadPhysical<1>(vm, cores)[0] == cpus, "Unexpected processor count");
  const auto data = FileRead(
      CaptureGuestFile(vm, test.dir / "checks.bin", values, count * 8));
  if (!test.reference) {
    const auto code = ReadPhysical<3>(vm, entries);
    constexpr const char *names[]{"TaskKillDying", "Core0StartMP",
                                  "CoreAPSethTask"};
    for (size_t i = 0; i < std::size(names); i++)
      Check(code[i] == ReadBootExport(vm,names[i]),
            (std::string("Unexpected task entry for ") + names[i]).c_str());
  }
  for (size_t i = 0; i < count; i++)
    Check(ReadLE(data, i * 8, 8) == 1,
          ("Task cleanup check " + std::to_string(i) + " failed").c_str());
  test.upload(fs::absolute("Linux/Fixtures/TaskBindingsProbe.HC"), true, true, true);
  test.cmd("    TaskBindingsRun;");
  constexpr size_t binding_count = 24;
  const auto [checks, addresses, processors] =
      test.addresses("TBRESULT ", {binding_count * 8, 7 * 8, 8}, 800);
  Check(processors == cores, "Processor count address changed");
  const auto bindings = FileRead(
      CaptureGuestFile(vm, test.dir / "bindings.bin", checks, binding_count * 8));
  if (!test.reference) {
    const auto code = ReadPhysical<7>(vm, addresses);
    constexpr const char *names[]{"sys_num_spawned_tasks", "SYS_MP_CNT_INITIAL",
                                  "SYS_MP_CNT_LOCK", "_TASK_CONTEXT_RESTORE",
                                  "_TASK_END_NOW", "InputFilterTask",
                                  "SysSymImportsResolve"};
    for (size_t i = 0; i < std::size(names); i++)
      Check(code[i] == ReadBootExport(vm, names[i]),
            (std::string("Unexpected task binding for ") + names[i]).c_str());
  }
  for (size_t i = 0; i < binding_count; i++)
    Check(ReadLE(bindings, i * 8, 8) == 1,
          ("Task binding check " + std::to_string(i) + " failed").c_str());
  test.upload(fs::absolute("Linux/Fixtures/SethQueueProbe.HC"), true, true, true);
  test.cmd("    SethQueueRun;");
  test.wait_text("Seth queue 3FF DONE");
  std::cout << "Seth queue 3FF DONE\n";
  test.cmd(R"("Spawn callback %d DONE\n",TCCallback("Spawn","U0");)");
  test.wait_text("Spawn callback 1 DONE");
  test.upload(fs::absolute("Linux/Fixtures/JobDispatchProbe.HC"),true,true,true);
  test.wait_text("Job dispatch 1FF DONE");
  std::cout<<"Job dispatch 1FF DONE\n";
  if (cpus>1) {
    test.upload(fs::absolute("Linux/Fixtures/JobResultProbe.HC"), true, true, true);
    test.cmd("    JobResultRun;");
    test.wait_text("Job result F DONE");
    std::cout << "Job result F DONE\n";
  }
  test.upload(fs::absolute("Linux/Fixtures/TaskStateProbe.HC"), true, true, true);
  test.cmd("    TaskStateRun;");
  test.wait_text("Task state 1FFF DONE");
  std::cout << "Task state 1FFF DONE\n";
  if (cpus>1) {
    test.upload(fs::absolute("Linux/Fixtures/TaskDyingProbe.HC"), true, true, true);
    test.cmd("    TaskDyingRun;");
    test.wait_text("Dying clock 1F DONE");
    std::cout << "Dying clock 1F DONE\n";
  }
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Task cleanup matched " << count << " checks and "
            << binding_count << " binding checks with " << cpus
            << (cpus == 1 ? " CPU\n" : " CPUs\n");
}
