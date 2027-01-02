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

  if (reference) {
    cmd("DocClear(,1);");
    upload("Linux/Fixtures/DocCodeToolsProbe.HC");
  } else
    enter_setup(R"(ExeFile("::/DocCodeToolsProbe.HC");)");
  auto save = [&](const char *marker, const char *file) {
    cmd(std::string("CodeToolsSave(\"") + marker + "\");0;");
    const auto code = addresses(std::string(marker) + ' ', {1, 8, 8});
    const auto bytes = ReadPhysical<1>(vm, code[1])[0];
    Check(bytes && bytes < 8192 && in_memory(code[0], bytes),
          "Invalid saved Code Tools document");
    const auto path = dir / file;
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(code[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + path.string() + R"("}})");
    return ReadText(path);
  };
  const auto original = save("CTB", "code-before.HC");
  cmd("EdCodeTools2(code_doc,0,0);0;");
  const auto indented = save("CTD", "code-reindent.HC");
  constexpr std::string_view formatted =
      "#define LIMIT 9\nI64 CodeToolDemo(I64 x)\n{\n"
      "  I64 n=0;\n  if (x)\n    n=1+\n\t  2;\n  else\n    n='}';\n"
      "  for (n=0;n<LIMIT;n++) {\n    if (n==x)\n      break;\n  }\n"
      "  return n;\n}\nI64 OtherRoutine()\n{\n     return 42;\n}\n";
  Check(indented == formatted, "The reindent result differs from stock TempleOS");
  cmd(R"("CTM %X %X %X\n", &ms.pos.x, &ms.lb, &ms.rb;0;)");
  const auto mouse = addresses("CTM ", {16, 1, 1});
  std::array<uint64_t, 3> tasks{};
  if (!reference) {
    enter_setup(R"("CTF %X %X %X\n",Fs,&sys_focus_task,&Fs->popup_task;0;)");
    tasks = addresses("CTF ", {sizeof(CTask), 8, 8});
  }
  const auto choose = [&](std::string_view choice) {
    const auto screen = visible(wait_text(choice));
    click_cell(screen.find(choice), mouse);
  };
  // LE expressions are evaluated while the popup document is being built.
  vm.ResetDeadline(90s);
  enter_setup("CHashDefineStr *ct_def;U8 *ct_saved;I64 ct_action,ct_elem=0;");
  enter_setup(R"(ct_def=HashFind("EF_CMP_CHK",Fs->hash_table,HTT_DEFINE_STR);)");
  enter_setup(R"(ct_saved=ct_def->data;ct_def->data="57";ct_action=PopUpEdFmt;)");
  wait_text("Renum Asm Local @@ Labels");
  choose("Compile Check");
  enter_setup("ct_def->data=ct_saved;");
  enter_setup(R"("Code choice %d %d\n",ct_action,EF_CMP_CHK;)");
  wait_text("Code choice 57 1");
  enter_setup("CSprite *ct_head=CAlloc(sizeof(CSprite));QueInit(ct_head);");
  enter_setup(R"(ct_def=HashFind("SPED_EXIT",Fs->hash_table,HTT_DEFINE_STR);)");
  enter_setup(R"(ct_saved=ct_def->data;ct_def->data="63";)");
  enter_setup("ct_action=PopUpSpriteEd(&ct_head,&ct_elem);");
  wait_text("Sprite SideBar");
  choose("Exit  Sprite");
  enter_setup("ct_def->data=ct_saved;Free(ct_head);");
  enter_setup(R"("Sprite choice %d %d\n",ct_action,SPED_EXIT;)");
  wait_text("Sprite choice 63 15");
  std::cout << "Code Tools and Sprite Edit evaluated the current action definitions\n";
  vm.ResetDeadline(120s);
  const auto open_tools = [&] {
    key("ctrl-shift-l");
    wait_text("Compile Check");
    wait_text("Renum Asm Local @@ Labels");
    wait_text("Insert Template Code: Ctrl Slider");
  };
  cmd("CodeToolsNew;DocEd(code_doc);0;");
  wait_text("CodeToolDemo");
  for (int line = 1; line < 11; line++)
    key("down");
  wait_text("Line:0011");
  open_tools();
  snapshot("code-tools-menu");
  choose("Reindent HolyC Fun");
  wait_text("      break;");
  key("shift-esc");
  wait_text(prompt);
  Check(save("CTE", "code-menu-reindent.HC") == indented,
        "The Code Tools menu produced different indentation");

  cmd("DocEd(code_doc);0;");
  wait_text("CodeToolDemo");
  key("alt-backspace");
  wait_text("   I64 n=0;");
  key("shift-esc");
  wait_text(prompt);
  Check(save("CTU", "code-undo.HC") == original,
        "Undo did not restore the original function");

  cmd("DocEd(code_doc);0;");
  wait_text("CodeToolDemo");
  open_tools();
  choose("Insert ASCII/Scan Code Hex Codes");
  wait_text("Press A Key");
  key("q");
  wait_text("'q',0x");
  key("shift-esc");
  wait_text(prompt);
  Check(save("CTK", "code-key.HC")=="'q',0x1000000010"+original,
        "The printable key and scan code were not inserted");

  cmd(R"(DocDel(code_doc);code_doc=DocNew;EdChSC(code_doc);"CT Enter %d\n",1;)");
  wait_text("Press A Key");
  key("ret");
  // The key dialog can leave earlier prompts visible. Wait until the
  // terminal takes input again before sending CodeToolsSave.
  wait([&](const Cells &cells) {
    return cursor_after_prompt(cells,visible(cells),"CT Enter 1",prompt);
  },"Code Tools did not return to the prompt after Enter");
  Check(save("CTN","code-enter.HC")=="'\n',0x1C0000001C",
        "EdChSC did not insert the original newline and scan code");

  vm.ResetDeadline(120s);
  cmd("CodeToolsRenumNew;DocEd(code_doc);0;");
  wait_text("JMP @@loop");
  for (int line = 1; line < 4; line++)
    key("down");
  wait_text("Line:0004");
  open_tools();
  choose("Renum Asm Local @@ Labels");
  wait_text("JMP @@05");
  key("shift-esc");
  wait_text(prompt);
  Check(save("CTR", "code-menu-renumber.HC") ==
            "asm {\nAgain::\n@@05:\n  JMP @@05\n}\n",
        "The Code Tools menu produced different local labels");

  if (!reference)
    setup_ram_disk("ctbd", 'B', 4095);
  enter_setup("CodeToolsCheck;");
  wait_text("CTC 1 0");
  cmd("CodeToolsCheckNew(1);DocEd(code_doc);0;");
  wait_text("return CodeCheckMissing;");
  open_tools();
  choose("Compile Check");
  wait([&](const Cells &cells) {
    return visible(cells).find("Has Errors") != std::string::npos &&
           input_ready(tasks, true);
  }, "The compile error popup did not take focus");
  choose("OKAY");
  wait([&](const Cells &cells) {
    return visible(cells).find("Line:0003") != std::string::npos &&
           input_ready(tasks, false);
  }, "The editor did not regain focus on the error line");
  key("shift-esc");
  wait_text(prompt);

  cmd("CodeToolsSliderNew;DocEd(code_doc);0;");
  wait_text("// Slider source");
  key("down");
  open_tools();
  choose("Insert Template Code: Ctrl Slider");
  wait_text("Glbl Struct Name");
  key("ret");
  wait_text("Range");
  key("ret");
  wait_text("Spacing");
  key("ret");
  wait_text("Border");
  key("ret");
  wait_text("Slider #1 Name");
  type("speed");
  key("ret");
  wait_text("Slider #2 Name");
  key("ret");
  wait_text("The code is no longer managed.");
  choose("OKAY");
  wait([&](const Cells &cells) {
    return visible(cells).find("The code is no longer managed.")==std::string::npos &&
           input_ready(tasks,false);
  }, "The editor did not regain focus after inserting the slider");
  key("shift-esc");
  wait_text(prompt);
  const auto slider = save("CTS", "code-slider.HC");
  Check(slider.find("class CSliderState") != std::string::npos &&
            slider.find("  I64 speed;") != std::string::npos &&
            slider.find("CCtrl *SliderNew()") != std::string::npos,
        "The slider wizard did not insert its HolyC source");
  cmd("ExePutS2(code_body);0;");
  cmd("CCtrl *ctslider=SliderNew;CSliderState *ctstate=ctslider->state;0;");
  cmd("(*ctslider->left_click)(ctslider,0,ctslider->top+34,1);0;");
  cmd(R"("CTG %d %d\n",sizeof(CSliderState),ctstate->speed;0;)");
  wait_text("CTG 8 15");
  cmd("SliderDel(ctslider);Free(code_body);DocDel(code_doc);0;");
  std::cout << "DolDoc Code Tools menu, reindent, undo, key capture, compile check and slider passed\n";
}

inline void CCharacterGraphicsTest::RunFindWizard()
{
  cmd("WinMax;AutoComplete(0);0;");
  cmd(R"(Cd("::/Adam");CEdFindText *fw=DocPut->find_replace;0;)");
  cmd(R"(StrCpy(fw->find_text,"WinCursorPosSet");0;)");
  constexpr auto options="fw->match_case=TRUE;fw->whole_labels=TRUE;0;";
  cmd(options);
  auto ready=[&](const Cells &cells) {
    const auto screen=visible(cells);
    return screen.find("FILE MASK")==screen.npos &&
           screen.find("Pick directory and press")==screen.npos &&
           cursor_after_prompt(cells,screen,options,"T:/Adam>");
  };
  wait(ready,"The terminal did not finish setting up Find");
  // Release Ctrl and Shift before trying to cancel the dialog with Shift-Esc.
  if (reference)
    key("ctrl-shift-f");
  else
    CCommandInput(vm).Tap("ctrl-shift-f");
  wait_text_pair("FILE MASK","FIND        :WinCursorPosSet");
  snapshot("file-search-wizard");
  key("shift-esc");
  wait(ready,"Cancelling the file search did not restore the terminal cursor");

  enter_setup("FindWiz;0;");
  wait_text_pair("FILE MASK","FIND        :WinCursorPosSet");
  snapshot("file-search-settings");
  key("esc");
  wait([&](const Cells &cells) {
    const auto screen=visible(cells);
    return screen.find("Pick directory and press <ESC>")!=std::string::npos ||
           (screen.find("] ABlkDev")!=std::string::npos &&
            screen.find("AExts.HC")!=std::string::npos);
  },"The file search did not open the directory picker");
  key("esc");
  wait([&](const Cells &cells) {
    const auto screen=visible(cells);
    return screen.find("T:/Adam/AExts.HC")!=std::string::npos &&
           screen.find("extern CDoc *WinCursorPosSet(")!=std::string::npos;
  },"The file search did not show the matching Adam source");
  snapshot("file-search-results");
  key("shift-esc");
  wait([&](const Cells &cells) {
    return visible(cells).find("AExts.HC")==std::string::npos;
  },"Closing the file search results did not return to the terminal");
  cmd(R"(Cd("::/Home");WinMax;0;)");
  cmd(R"("FW DONE %d\n",fw!=NULL;0;)");
  wait_text("FW DONE 1");
  wait_text(prompt);
  std::cout << "The file search wizard opened from the keyboard and found Adam source\n";
}

inline void CCharacterGraphicsTest::RunDocFind()
{
  cmd("WinMax;0;");
  cmd(R"("DFM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;0;)");
  const auto mouse = addresses("DFM ", {16, 1, 1});
  cmd(R"("DFInc %d%d%d\n",RIGHT_INCLUDE,RIGHT_AINCLUDE,RIGHT_COPY;0;)");
  wait_text("DFInc 012");
  cmd(R"("DFFile %d%d%d\n",RIGHT_MOVE,RIGHT_DELETE,RIGHT_TYPE;0;)");
  wait_text("DFFile 345");
  cmd(R"("DFOpen %d%d%d%d\n",RIGHT_ED,RIGHT_MOUNT,RIGHT_PLAIN,RIGHT_INFILE;0;)");
  wait_text("DFOpen 6789");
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
  cmd(R"(EdGoToLine(df);"DFG %d\n",df->cur_entry->y;0;)");
  wait_text("Go to Line:1");
  key("2");
  wait_text("Go to Line:2");
  key("esc");
  wait_text("DFG 1");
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
  key("ctrl-up");
  wait_line(0, 0);
  key("ctrl-y");
  wait([&](const Cells &cells) {
    return visible(cells).find("c red three") == std::string::npos;
  }, "Ctrl+Y left the visible filtered line in the editor");
  key("esc");
  wait_text("a blue one");
  wait_text("plain tail");
  Check(ReadPhysical<1>(vm, pos[2])[0] == 0, "Escape left the line filter active");
  Check(visible(capture()).find("c red three") == std::string::npos,
        "The deleted line returned after clearing the filter");
  key("esc");
  wait_text(prompt);

  if (reference)
    upload(fs::absolute("Linux/Fixtures/DocFindProbe.HC"), true);
  else
    enter_setup(R"(ExeFile("::/DocFindProbe.HC");)");
  wait_text("DFR 4 blue blue redder");
  wait_text("DFS 1 hello red blue");
  wait_text("DFB 93 91");
  if (reference)
    upload(fs::absolute("Linux/Fixtures/DocFilterProbe.HC"),true);
  else
    enter_setup(R"(ExeFile("::/DocFilterProbe.HC");)");
  wait_text("Filter API 7FF DONE");
  if (reference)
    upload(fs::absolute("Linux/Fixtures/DocInputSwitch.HC"),true);
  else
    enter_setup(R"(ExeFile("::/DocInputSwitch.HC");)");
  wait_text("Input switch 7F DONE");
  cmd(R"("DFC %d\n",PopUpReplaceSkipAllCancel("Top %d\n","Bottom %s\n");)");
  wait_text("REPLACE");
  const auto menu=visible(wait_text("CANCEL"));
  const auto top=menu.rfind("Top %d",menu.find("REPLACE"));
  const auto bottom=menu.find("Bottom %s",menu.find("CANCEL"));
  Check(top!=std::string::npos && bottom!=std::string::npos,
        "Replacement dialog lost its header or footer");
  choose("CANCEL");
  wait_text("DFC -1");
  cmd(R"("DFA %d %d %d\n",RSAC_REPLACE,RSAC_SKIP,PopUpReplaceSkipAllCancel;)");
  choose("ALL");
  wait_text("DFA 0 1 2");
  std::cout << "DolDoc search, replace, filter and cursor checks passed\n";
}
