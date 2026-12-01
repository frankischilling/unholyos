#pragma once

inline void CCharacterGraphicsTest::RunDocRenumAsm()
{
  if (reference)
    upload("Linux/Fixtures/DocRenumAsmProbe.HC");
  else
    enter_setup(R"(ExeFile("::/DocRenumAsmProbe.HC");)");
  const auto fields = addresses("REN ", {1, 8, 8});
  const uint64_t size = ReadPhysical<1>(vm, fields[1])[0];
  Check(size && size < 1024 && in_memory(fields[0], size),
        "Invalid saved assembler document");
  const auto capture = dir / "asm-renumbered.HC";
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
             std::to_string(fields[0]) + R"(,"size":)" + std::to_string(size) +
             R"(,"filename":")" + capture.string() + R"("}})");
  const std::string expected =
      "asm {\nBefore::\n@@alpha:\n  JMP @@alpha\nTarget::\n"
      "  JMP @@10\n@@05:\n  JMP @@15\n@@10:\n"
      "  JMP @@05\n@@15 :\n  JMP @@alphaX\nAfter::\n"
      "@@alpha:\n  JMP @@alpha\n}\n";
  Check(ReadText(capture) == expected, "ASM labels or their neighboring routines differ");
  cmd("Free(renum_body);0;");
  std::cout << "DolDoc renumbered local ASM labels and left neighboring routines intact\n";
}

inline void CCharacterGraphicsTest::RunDocFind()
{
  cmd("WinMax;0;");
  cmd(R"("DFM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;0;)");
  const auto mouse = addresses("DFM ", {16, 1, 1});
  cmd("CDoc *df=DocNew;CEdFindText *dz=df->find_replace;0;");
  cmd(R"("DFP %X %X %X\n",&df->y,&df->cur_col,&dz->filter_lines;0;)");
  const auto pos = addresses("DFP ", {4, 4, 8});
  auto wait_line = [&](uint64_t y, uint64_t col) {
    wait([&](const Cells &) {
      return ReadPhysical<1>(vm, pos[0], 'b')[0] == y &&
             ReadPhysical<1>(vm, pos[1], 'b')[0] == col;
    }, "The editor cursor did not arrive at the expected line and column");
  };
  auto choose = [&](std::string_view label, size_t offset = 0) {
    const auto screen = visible(wait_text(label));
    click_cell(screen.find(label) + offset, mouse);
  };
  cmd(R"(DocPrint(df,"a red one\nb red two\n");0;)");
  cmd(R"(DocPrint(df,"c red three\nplain tail\n");0;)");
  cmd("DocEd(df);0;");
  wait_text("plain tail");

  key("ctrl-f");
  wait_text("Rename Local Var");
  type("red");
  wait_text("Find        :red");
  snapshot("find-form");
  key("esc");
  wait_text("plain tail");
  wait_line(0, 2);
  key("f3");
  wait_line(1, 2);
  key("shift-f3");
  wait_line(0, 2);
  key("f3");
  wait_line(1, 2);

  key("ctrl-g");
  wait_text("Go to Line:1");
  key("3");
  wait_text("Go to Line:3");
  key("esc");
  wait_text("plain tail");
  wait_line(2, 0);

  key("ctrl-f");
  wait_text("Find        :red");
  choose("Replace     :", sizeof("Replace     :") - 1);
  type("blue");
  wait_text("Replace     :blue");
  key("tab");
  key("spc");
  key("esc");
  wait_text("SKIP");
  snapshot("replace-menu");
  choose("SKIP");
  wait_line(0, 2);
  choose("REPLACE");
  wait_line(1, 2);
  choose("ALL");
  wait_text("a blue one");
  wait_text("b blue two");
  wait_text("c red three");
  snapshot("replaced");

  key("ctrl-f");
  wait_text("Filter Lines:0");
  choose("Filter Lines:", sizeof("Filter Lines:") - 1);
  key("1");
  wait_text("Filter Lines:1");
  key("esc");
  wait([&](const Cells &cells) {
    const auto screen = visible(cells);
    return screen.find("c red three") != std::string::npos &&
           screen.find("a blue one") == std::string::npos &&
           screen.find("plain tail") == std::string::npos;
  }, "The line filter left an unrelated line visible");
  key("esc");
  wait_text("a blue one");
  wait_text("plain tail");
  Check(ReadPhysical<1>(vm, pos[2])[0] == 0, "Escape left the line filter active");
  key("esc");
  wait_text(prompt);

  if (!reference) {
    enter_setup(R"(ExeFile("::/DocFindProbe.HC");)");
    wait_text("DFR 4 blue blue redder");
    wait_text("DFS 1 hello red blue");
    wait_text("DFB 93 91");
    std::cout << "DolDoc search, replace, filter and cursor checks passed\n";
    return;
  }
  cmd("CDoc *fa=DocNew;I64 df_count;0;");
  cmd(R"(DocPrint(fa,"red RED redder\nred red\n");DocTop(fa);0;)");
  cmd("DocRecalc(fa);EdSelAll(fa,TRUE);0;");
  cmd(R"(df_count=EdReplace(fa,"red","blue",TRUE,FALSE,TRUE);0;)");
  cmd(R"(U8 *ft=DocScanLine(fa,fa->head.next);0;)");
  enter_setup(R"("DFR %d %s\n",df_count,ft;)");
  wait_text("DFR 4 blue blue redder");

  cmd("DocRst(fa,TRUE);0;");
  cmd(R"(DocPrint(fa,"hello red red");DocTop(fa);DocRecalc(fa);0;)");
  cmd(R"(DocFind(fa,I64_MIN,"red",1);EdCursorRight(fa);0;)");
  cmd(R"(df_count=EdReplace(fa,"red","blue",FALSE);0;)");
  cmd("ft=DocScanLine(fa,fa->head.next);0;");
  enter_setup(R"("DFS %d %s\n",df_count,ft;)");
  wait_text("DFS 1 hello red blue");

  cmd(R"(DocRst(fa,TRUE);DocPrint(fa,"a[{x}]z");DocTop(fa);DocRecalc(fa);0;)");
  cmd(R"(EdCursorRight(fa);EdFindPaired(fa,'[',']',TRUE);I64 fc=EdCurU8(fa);0;)");
  cmd("EdFindPaired(fa,']','[',FALSE);0;");
  enter_setup(R"("DFB %d %d\n",fc,EdCurU8(fa);)");
  wait_text("DFB 93 91");
  std::cout << "DolDoc search, replace, filter and cursor checks passed\n";
}
