#pragma once

static void VerifyWindowStartup(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/WinFocusProbe.HC"),true,true,true);
  test.wait_text_at_column("Window focus 1F DONE",1);
  std::cout << "Window focus 1F DONE\n";
  test.upload(fs::absolute("Linux/Fixtures/HomeMessagesProbe.HC"),true,true,true);
  test.wait_text("Home messages F DONE");
  std::cout << "Home messages F DONE\n";
  test.upload(fs::absolute("Linux/Fixtures/WindowStartupProbe.HC"), true, true,
              true);
  test.cmd("    WindowStartupRun;");
  constexpr size_t count = 32;
  const auto [values, manager, updates] =
      test.addresses("WSRESULT ", {count * 8, 8, 8}, 800);
  const auto data = FileRead(
      CaptureGuestFile(vm, test.dir / "checks.bin", values, count * 8));
  const auto first = ReadPhysical<1>(vm, updates)[0];
  if (!test.reference) {
    Check(ReadPhysical<1>(vm, ReadBootExport(vm,"sys_winmgr_task"))[0] ==
              manager,
          "Unexpected window manager task");
  }
  for (size_t i = 0; i < count; i++)
    Check(ReadLE(data, i * 8, 8) == 1,
          ("Window startup check " + std::to_string(i) + " failed").c_str());
  test.cmd("Refresh(3);6*7;");
  test.wait_text("ans=0x0000002A=42");
  Check(ReadPhysical<1>(vm, updates)[0] >= first + 3,
        "Window manager stopped after the startup checks");
  std::cout << "Window startup matched " << count << " geometry and ownership checks\n";
}
