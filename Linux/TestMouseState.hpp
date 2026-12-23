#pragma once

static void VerifyMouseState(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/MouseStateProbe.HC"), true, true,
              true);
  test.cmd("    MSPRun;");
  const auto output = test.visible(test.wait(
      [&](const auto &cells) {
        const auto screen = test.visible(cells);
        return screen.find("MSPRESULT ") != screen.npos ||
               screen.find("Except:Compiler") != screen.npos;
      },
      "Mouse state probe did not finish", 800));
  if (output.find("Except:Compiler") != output.npos) {
    test.cmd("U8 *dout;I64 dsz;");
    throw std::runtime_error(test.save_diagnostic("mouse-state-error.txt"));
  }
  const auto [values, entries, clicks] =
      test.addresses("MSPRESULT ", {40 * 8, 10 * 8, 16 * 8}, 1600);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "checks.bin", values, 40 * 8));
  const auto messages =
      FileRead(CaptureGuestFile(vm, test.dir / "clicks.bin", clicks, 16 * 8));
  if (!test.reference) {
    const auto code = ReadPhysical<10>(vm, entries);
    const char *names[]{"MsInit",        "MsHardSpeedSet", "MsHardSetPre",
                        "MsHardSetPost", "MsHardSet",      "WinQueIPMsgs",
                        "WinCalcIdles",  "old_ms",         "ms_hard_last",
                        "MsHardHndlr"};
    for (size_t i = 0; i < std::size(names); i++)
      Check(code[i] == ReadBootExport(vm,names[i]),
            (std::string("Unexpected mouse entry for ") + names[i]).c_str());
  }
  auto verify = [](const Bytes &bytes, const auto &expected, const char *name) {
    for (size_t i = 0; i < std::size(expected); i++) {
      const auto result = ReadLE(bytes, 8 * i, 8);
      Check(result == expected[i],
            (std::string(name) + " " + std::to_string(i) + " returned " +
             std::to_string(result))
                .c_str());
    }
  };
  constexpr auto expected = [] {
    std::array<uint64_t, 40> fields{168, 128, 136, 144, 152,
                                    164, 165, 166, 167};
    std::fill(fields.begin() + 9, fields.end(), 1);
    fields[11] = 0x3fd6666666666667ULL; // HolyC 0.350
    fields[30] = 0x3fd0000000000000ULL; // 25 idle hits in 100 jiffies
    fields[32] = 2;
    fields[33] = 255;
    return fields;
  }();
  constexpr uint64_t events[]{4, 0, 5, 6, 9, 10, 0,  0,
                              0, 7, 8, 0, 0, 0,  11, 12};
  static_assert(std::size(expected) == 40 && std::size(events) == 16);
  verify(data, expected, "Mouse state check");
  verify(messages, events, "Mouse message");
  test.upload(fs::absolute("Linux/Fixtures/MouseButtonsProbe.HC"), true, true, true);
  test.wait_text("Mouse bytes FF02 30000 FF00 20000");
  test.wait_text("Mouse set FF00 FFFFFFFFFFFFFF00 10000");
  test.wait_text("Mouse grid 21 8 -6 21 8 -5 DONE");
  std::cout << "MsUpdate preserved the button bytes and changed only the mouse flags\n";
  test.upload(fs::absolute("Linux/Fixtures/MouseScaleProbe.HC"),true,true,true);
  const auto scale=test.visible(test.wait_text("Speed 4D9EE96B5D38C4FE DONE"));
  for (const char *row:{"Scale 6ABD25BDEECE1E7E EFAF6496A4C313DD",
                        "Snap FF8B01932E37AF64 090E30A2744A6C00",
                        "Hard B40F6EFC9CF55E00 7A199457ED72EA00 051E7827E6E26400",
                        "Edge 1733E9A8260D7DC3 7 0"})
    Check(scale.find(row)!=scale.npos,("Mouse arithmetic mismatch\n"+scale).c_str());
  std::cout<<"Mouse scales, grid offsets, edges, speed and x87 control word matched\n";
  test.upload(fs::absolute("Linux/Fixtures/InputPacketProbe.HC"), true, true, true);
  const auto packets=test.visible(test.wait_text("Input packets 3FF DONE"));
  Check(packets.find("Repeat rate FA 0 0 DONE")!=packets.npos,
        ("Unexpected typematic reply or disabled port\n"+packets).c_str());
  Check(packets.find("LED replies FA 1 DONE")!=packets.npos,
        ("Unexpected LED reply or scan count\n"+packets).c_str());
  std::cout << "Input packets 3FF DONE, repeat rate and Caps Lock replies matched\n";
  // Run the controller commands together, before the next terminal keystroke.
  const auto ports=test.dir/"ControllerPorts.HC";
  {
    std::ofstream file(ports,std::ios::binary);
    for (auto name:{"KeyboardPortProbe.HC","MousePortProbe.HC","KeyboardCommandProbe.HC"}) {
      const auto source=FileRead(fs::path("Linux/Fixtures")/name);
      file.write(reinterpret_cast<const char *>(source.data()),source.size());
      file.put('\n');
    }
    file.close();
    Check(bool(file),"Cannot write controller test program");
  }
  test.upload(ports,true,true,true);
  test.wait_text("Keyboard ports F DONE");
  std::cout<<"Keyboard ports F DONE, flush and extended packet staging matched\n";
  test.wait_text("Mouse ports 7F DONE");
  std::cout<<"Mouse ports 7F DONE, packet queues, reset and wheel detection matched\n";
  test.wait_text("Port commands 7F DONE");
  std::cout<<"Port commands 7F DONE, replies, acknowledgements and timeout matched\n";
  test.upload(fs::absolute("Linux/Fixtures/KeyboardTimerProbe.HC"),true,true,true);
  test.wait_text("Controller clock 7 DONE");
  std::cout<<"Controller clock 7 DONE, HPET timed the flush and the empty read\n";
  test.upload(fs::absolute("Linux/Fixtures/InputPollProbe.HC"), true, true, true);
  test.wait_text("Input polling FF DONE");
  std::cout << "Input polling FF DONE, IRQ and polling paths matched\n";
  test.upload(fs::absolute("Linux/Fixtures/InputInitProbe.HC"), true, true, true);
  test.wait_text("Input install 1F");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  std::cout << "Mouse motion, clicks, idle accounting and PS/2 reinitialization "
               "matched the stock DVD\n";
}
