#pragma once

static void VerifyWindowPump(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/RefreshFlags.HC"), false, false,
              true);
  test.cmd("DocClear(,1);ExePutS(cgprobe);Free(cgprobe);");
  test.wait_text("Refresh flags 48 DONE");
  test.wait_text("Refresh mouse 8 DONE");
  test.wait_text("Refresh zero 12 DONE");
  test.upload(fs::absolute("Linux/Fixtures/WindowPumpProbe.HC"), false, false,
              true);
  test.type(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"Pump ready %d\n",6*7;)");
  test.key("ret");
  test.wait_text("Pump ready 42");
  test.cmd("    WinPumpRun;");
  const auto cells = test.wait(
      [&](const auto &data) {
        const auto text = test.visible(data);
        return text.find("Sel Char and Press <ESC>") != text.npos ||
               text.find("Except:Compiler") != text.npos;
      },
      "Window pump did not reach the character chooser", 800);
  if (test.visible(cells).find("Except:Compiler") != std::string::npos) {
    test.cmd("U8 *dout;I64 dsz;");
    throw std::runtime_error(test.save_diagnostic("window-pump-error.txt"));
  }
  test.wait_text("PQRSTUVWXYZ");
  test.key("esc");
  constexpr const char *names[]{"WinMgrSleep",   "WinKeyNavMenu", "WinMgrTask",
                                "CtrlAltG",      "ExtendedASCII", "CtrlAltA",
                                "ext_ASCII_task"};
  constexpr uint64_t messages[]{0, 4, 2, 4, 5, 6, 6, 0, 4, 4};
  constexpr size_t count = 48;
  const auto [values, entries, events] = test.addresses(
      "WINPUMP ", {count * 8, std::size(names) * 8, sizeof(messages)}, 800);
  const auto data = FileRead(
      CaptureGuestFile(vm, test.dir / "checks.bin", values, count * 8));
  const auto actual = FileRead(CaptureGuestFile(vm, test.dir / "messages.bin",
                                                events, sizeof(messages)));
  if (!test.reference) {
    const auto code = ReadPhysical<std::size(names)>(vm, entries);
    for (size_t i = 0; i < std::size(names); i++)
      Check(code[i] == ReadBootExport(vm,names[i]),
            (std::string("Unexpected window entry for ") + names[i]).c_str());
  }
  for (size_t i = 0; i < count; i++)
    Check(ReadLE(data, i * 8, 8) == 1,
          ("Window pump check " + std::to_string(i) + " failed").c_str());
  for (size_t i = 0; i < std::size(messages); i++)
    Check(ReadLE(actual, i * 8, 8) == messages[i],
          ("Unexpected window message at " + std::to_string(i)).c_str());
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Window pump matched 60 refresh checks, 8 mouse checks, "
               "48 window checks and 10 message results\n";
}
