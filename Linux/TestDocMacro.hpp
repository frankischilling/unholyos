#pragma once

inline void CCharacterGraphicsTest::RunDocMacro()
{
  cmd("WinMax;0;");
  cmd(R"("MMA %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;0;)");
  const auto mouse = addresses("MMA ", {16, 1, 1});
  cmd(R"("MMT %X %X %X\n",&sys_macro_task,&sys_semas[1],&sys_macro_head;0;)");
  const auto state = addresses("MMT ");
  auto popup = [&] { return ReadPhysical<1>(vm, state[0])[0]; };
  auto recording = [&] { return ReadPhysical<1>(vm, state[1])[0] & 1; };
  auto choose = [&](std::string_view label) {
    const auto screen = visible(wait_text(label));
    click_cell(screen.find(label), mouse);
  };

  cmd("CDoc *dm=DocNew;DocEd(dm);0;");
  key("f2");
  wait([&](const Cells &cells) {
    const auto form = visible(cells);
    return form.find("Click Here") != std::string::npos &&
           form.find("Name:") != std::string::npos &&
           form.find("Repeat N:") != std::string::npos &&
           form.find("SHIFT-F2 will play macro.") != std::string::npos;
  }, "The macro menu lost a field or the playback hint");
  snapshot("macro-menu");
  choose("RECORD");
  wait(
      [&](const Cells &cells) {
        return recording() && popup() &&
               visible(cells).find("CANCEL") != std::string::npos;
      },
      "The macro menu did not begin recording");
  choose("CANCEL");
  wait([&](const Cells &) { return !popup(); }, "The macro menu did not close");
  type("ab");
  key("left");
  key("c");
  wait_text("acb  ");
  key("shift-f2");
  wait_text("acacbb  ");
  Check(!recording(), "Shift-F2 left macro capture on");
  snapshot("macro-played");

  key("f2");
  choose("PLAY");
  wait_text("acacacbbb  ");
  choose("CANCEL");
  wait([&](const Cells &) { return !popup(); },
       "The playback menu did not close");

  key("f2");
  const auto repeats = visible(wait_text("Repeat N:1"));
  click_cell(repeats.find("Repeat N:1") + sizeof("Repeat N:") - 1, mouse);
  key("delete");
  key("2");
  wait_text("Repeat N:2");
  choose("REPEAT N");
  wait_text("acacacacacbbbbb  ");
  choose("CANCEL");
  wait([&](const Cells &) { return !popup(); },
       "The repeat menu did not close");

  key("f2");
  choose("INSERT");
  wait_text("acacacacacClick Here");
  choose("CANCEL");
  wait([&](const Cells &) { return !popup(); },
       "The insert menu did not close");
  snapshot("macro-inserted");

  key("esc");
  wait_text("T:/Home>");
  cmd("U8 *m=SysMacro2Str(&sys_macro_head);0;");
  cmd(R"("MMS %X %X %X\n",m,m,m;0;)");
  const auto source = addresses("MMS ", {128, 128, 128});
  std::string macro;
  for (auto ch : ReadPhysical<128>(vm, source[0], 'b')) {
    if (!ch)
      break;
    macro += char(ch);
  }
  std::ofstream(dir / "recorded-macro.hc") << macro;
  Check(macro == "\"ab\";Msg(0x2,0x0,0xCB0000004B);\"c\";"
                 "Msg(0x2,0x0,0x22A0000022A);",
        "Recorded macro text differed from TempleOS");

  key("f2");
  choose("RECORD");
  wait([&](const Cells &) { return recording() && popup(); },
       "The macro menu did not restart recording");
  choose("STOP");
  wait([&](const Cells &) { return !recording() && popup(); },
       "STOP did not end macro recording");
  choose("CANCEL");
  std::cout << "F2 recorded text and keys, replayed and repeated the edit, "
               "inserted a macro and stopped\n";
}
