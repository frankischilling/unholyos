#pragma once

static void VerifyFillTri(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);DCFill;");
  test.cmd(R"("TRIM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = test.addresses("TRIM ", {16, 1, 1});
  test.cmd(R"("TRID %X %X %X\n",gr.dc->body,Fs,&winmgr.updates;)");
  const auto [body, task, updates] =
      test.addresses("TRID ", {640 * 480, sizeof(CTask), 8});
  const auto settings = task + offsetof(CTask, next_settings);
  const auto initial = ReadPhysical<1>(vm, settings)[0];
  if (test.reference)
    test.upload(fs::absolute("Home/Supplemental/Sup1Videos/FillTri.HC"), true);
  else
    test.cmd(R"(ExeFile("::/Home/Supplemental/Sup1Videos/FillTri.HC.Z");)");
  test.wait(
      [&](const auto &) {
        return ReadPhysical<1>(vm, settings)[0] != initial &&
               ReadPhysical<1>(vm, task + offsetof(CTask, pix_top))[0] == 8;
      },
      "FillTri did not open its drawing window", 600);
  auto capture = [&](const std::string &name, uint64_t hash, unsigned count) {
    const auto file =
        CaptureGuestFile(vm, test.dir / (name + ".raw"), body, 640 * 480);
    uint64_t sum = 0;
    unsigned dots = 0;
    for (auto pixel : FileRead(file)) {
      sum = sum * 31 + pixel;
      if (pixel != 255)
        dots++;
    }
    std::cout << name << " " << std::hex << sum << std::dec << " pixels "
              << dots << std::endl;
    Check(sum == hash && dots == count, "FillTri bitmap differs from TempleOS");
  };
  constexpr int points[][2]{{160, 120}, {172, 124}, {163, 130}};
  const auto start = ReadPhysical<1>(vm, updates)[0];
  for (const auto &[x, y] : points) {
    test.move_pointer(x, y, mouse, 0);
    test.pointer_button(true, mouse);
    test.pointer_button(false, mouse);
  }
  const auto screen = test.visible(test.wait(
      [&](const auto &cells) {
        return test.visible(cells).find("PRESS A KEY") != std::string::npos;
      },
      "FillTri benchmark did not finish", 3200));
  const std::regex elapsed(R"(Time: *([0-9]+\.[0-9]+))");
  unsigned count = 0;
  for (std::sregex_iterator it(screen.begin(), screen.end(), elapsed), end;
       it != end; ++it) {
    std::cout << "FillTri" << (count % 2 ? "I64" : "F64") << " " << (*it)[1]
              << " s" << std::endl;
    ++count;
  }
  Check(count == 4, "Missing FillTri timing");
  Check(ReadPhysical<1>(vm, updates)[0] > start, "FillTri did not refresh");
  capture("triangles", 0xED239D706ABC1F24, 242);
  test.key("spc");
  test.wait(
      [&](const auto &) { return ReadPhysical<1>(vm, settings)[0] == initial; },
      "FillTri did not restore task settings");
  capture("exit", 0x22478E12A7550000, 0);
  test.cmd(R"("TRIC %X %X %X\n",&FillTriF64,&FillTriI64,&GrPlot;)");
  const auto code = test.addresses("TRIC ", {384, 1, 1});
  const auto loop =
      FileRead(CaptureGuestFile(vm, test.dir / "FillTriF64.bin", code[0], 384));
  // Both scanline loops compare x to x_right, truncate y and x for GrPlot,
  // then increment x. Native calls may need stack alignment before the pushes.
  auto twice = [&](std::initializer_list<uint8_t> pattern) {
    auto p = loop.begin();
    for (unsigned i = 0; i < 2; i++) {
      p = std::search(p, loop.end(), pattern.begin(), pattern.end());
      Check(p != loop.end(), "FillTriF64 instruction sequence differs");
      p += pattern.size();
    }
  };
  twice({0xDD, 0x45, 0xF8, 0xDD, 0x45, 0xE0, 0xDF, 0xF1, 0xDD, 0xC0, 0xD9, 0xF7,
         0x72});
  twice({0x48, 0xFF, 0x75, 0xF0, 0xDD, 4, 0x24, 0xDD, 0x0C, 0x24, 0x58, 0x50,
         0x48, 0xFF, 0x75, 0xF8, 0xDD, 4, 0x24, 0xDD, 0x0C, 0x24, 0x58, 0x50});
  twice({0x48, 0x8B, 0x45, 0xF8, 0x50, 0xD9, 0xE8, 0xDC, 4, 0x24, 0xDD, 0x1C,
         0x24, 0x58, 0x48, 0x89, 0x45, 0xF8});
  // Keep the two fixed-point edge walks separate from the floating-point ones.
  test.cmd("WinBorder;WinMax;gr.dc->color=YELLOW;");
  for (std::string type : {"F64", "I64"}) {
    test.cmd("DCFill;FillTri" + type + "(-13,-4,299,117,43,389);");
    test.cmd("FillTri" + type + "(572,155,689,256,476,512);");
    test.cmd("\"Done" + type + " %d\\n\",6*7;");
    test.wait_text("Done" + type + " 42");
    if (type == "F64")
      capture(type, 0xDB5D86E6936E791A, 81906);
    else
      capture(type, 0xA735FAB275A36D24, 82206);
  }
}
