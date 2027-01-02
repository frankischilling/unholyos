#pragma once

inline void CCharacterGraphicsTest::RunDocBorderLabels()
{
  cmd("WinHorz(3,76);WinVert(4,30);");
  cmd("DocPut->desc='Child';CDoc *border_parent=DocNew;");
  cmd("border_parent->desc='Parent';DocPut->parent_doc=border_parent;");
  auto column = [](const Cells &cells, unsigned row, unsigned count) {
    std::string chars;
    for (unsigned i = 0; i < count; i++)
      chars += char(cells[(row + i) * 80 + 2] & 255);
    return chars;
  };
  wait([&](const Cells &cells) {
    return column(cells, 4, 6) == "Parent" && column(cells, 11, 5) == "Child";
  }, "Document labels differ in the left border");
  snapshot("border-labels");

  cmd("WinVert(4,11);");
  wait([&](const Cells &cells) {
    return column(cells, 4, 2) == "nt" && column(cells, 7, 5) == "Child";
  }, "Clipped document labels differ in the left border");
  snapshot("border-clipped");
  std::cout << "Document border labels matched before and after clipping\n";
}

inline void CCharacterGraphicsTest::RunDocBorderTitle()
{
  cmd("WinHorz(3,76);WinVert(4,30);");
  cmd(R"(Fs->title_src=0;StrCpy(Fs->task_title,"AlphaWindow123456789");)");
  constexpr size_t title_cell = 3 * 80 + 32;
  auto title = [&](std::string_view value, size_t width,
                   std::string_view previous = {}) {
    std::string shown;
    const auto ring = std::string(value) + "...";
    const auto repeated = ring + ring + ring;
    const auto error = "Missing centered scrolling title for " + std::string(value);
    wait(
        [&](const Cells &frame) {
          const auto shift = (frame[title_cell] >> 16) & 31;
          std::string field;
          for (size_t i = 0; i < width; i++) {
            const auto cell = frame[title_cell + i];
            if (!(cell & ATTRF_INVERT) || ((cell >> 16) & 31) != shift)
              return false;
            field += char(cell & 255);
          }
          if (shift >= 8 || repeated.find(field) >= ring.size() ||
              field == previous)
            return false;
          shown = field;
          return true;
        },
        error.c_str());
    return shown;
  };
  const auto before = title("AlphaWindow123456789", 15);
  title("AlphaWindow123456789", 15, before);
  // Pinned DrvTextAttrGet values for the fixture's T, C, and A drives.
  constexpr uint8_t dvd = 0x90, ata = 0xF1, ram = 0xB4;
  auto border_color = [&](uint8_t wanted) {
    wait(
        [&](const Cells &cells) {
          return ((cells[title_cell] >> 8) & 255) == wanted &&
                 ((cells[3 * 80 + 2] >> 8) & 255) == wanted;
        },
        "The frame and title did not use the expected drive color");
  };
  cmd("Fs->border_src=0;Fs->border_attr=0x6E;");
  border_color(0x6E);
  cmd("Fs->border_src=1;Fs->border_attr=0xE5;");
  border_color(dvd);
  cmd(R"("BTA %X %X %X\n",Fs,DocPut,DocBorder;)");
  std::ostringstream task_address;
  task_address << std::uppercase << std::hex << addresses("BTA ")[0];
  const auto address = task_address.str();
  wait(
      [&](const Cells &cells) {
        for (size_t i = 0; i < address.size(); i++) {
          const auto cell = cells[3 * 80 + 48 + i];
          if (!(cell & ATTRF_INVERT) || (cell & 255) != uint8_t(address[i]))
            return false;
        }
        return true;
      },
      "Missing task address beside the terminal title");
  cmd("CDoc *btest=DocBorderNew(NULL);");
  cmd(R"("BNEW %X\n",btest->flags&0x100;)");
  wait_text("BNEW 100");
  cmd("DocDel(btest);");
  cmd(R"(StrCpy(Fs->task_title,"BravoWindow987654321");)");
  title("BravoWindow987654321", 15);
  snapshot("terminal-title");

  key("insert");
  wait([](const Cells &cells) { return (cells[31 * 80 + 71] & 255) == 'O'; },
       "Missing terminal overstrike indicator");
  key("insert");
  cmd("DocClear(,1);");
  enter_setup("CDoc *be=DocNew;");
  enter_setup(R"(StrCpy(be->filename.name,"C:/Old.HC");)");
  enter_setup("I64 br_go=0;");
  enter_setup(R"(U0 BRSet(){StrCpy(be->filename.name,"A:/New.HC");})");
  enter_setup("U0 BRWait(U8*d){while(br_go==0) Yield;Sleep(1500);BRSet;}");
  enter_setup("Spawn(&BRWait,0);");
  enter_setup("Fs->border_src=2;br_go=1;DocEd(be);DocDel(be);Fs->border_src=1;");
  title("C:/Old.HC", 16);
  border_color(ata);
  title("A:/New.HC", 16);
  border_color(ram);
  snapshot("editor-title");
  key("esc");
  title("BravoWindow987654321", 15);
  border_color(dvd);
  std::cout << "Live terminal and editor titles scrolled with drive colors\n";

  vm.ResetDeadline(90s);
  setup_ram_disk("bdrive", 'B', 511);
  enter_setup(R"(FileWrite("B:/FileTitle.TXT","Title body\n",11);)");
  cmd(R"("BFP %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=addresses("BFP ", {16, 1, 1});
  enter_setup(R"(Ed("B:/FileTitle.TXT");)");
  title("B:/FileTitle.TXT", 16);
  wait_text("Title body");
  key("x");
  wait_text("xTitle body");

  move_pointer(200, 160, mouse, 0);
  auto menu_pos = [&](uint64_t x, uint64_t y) {
    wait([&](const Cells &) {
      return ReadPhysical<2>(vm, mouse[0]) == std::array<uint64_t, 2>{x, y};
    }, "The default editor pull-down did not move to the expected entry");
  };
  auto arrow = [&](const char *name) {
    KeyboardKey(vm, name, true);
    std::this_thread::sleep_for(125ms);
    KeyboardKey(vm, name, false);
  };
  KeyboardKey(vm, "meta_l", true);
  menu_pos(0, 0);
  arrow("right");
  menu_pos(56, 0); // Edit follows File, whose longest entry is SaveAs.
  arrow("left");
  menu_pos(0, 0);
  for (uint64_t y : {8, 16, 24}) {
    arrow("down");
    menu_pos(0, y);
  }
  snapshot("editor-file-menu");
  KeyboardKey(vm, "meta_l", false);
  title("BravoWindow987654321", 15);
  cmd("DocClear(,1);");
  cmd(R"(U8 *tf=FileRead("B:/FileTitle.TXT");)");
  cmd(R"("ABORT %d\n",!StrCmp(tf,"Title body\n");Free(tf);)");
  wait_text("ABORT 1");
  std::cout << "Editor filename and File menu Abort matched\n";
}

inline void CCharacterGraphicsTest::RunTerminalFileMenu()
{
  vm.ResetDeadline(300s);
  enter_setup("WinHorz(3,76);WinVert(4,38);");
  enter_setup(R"("TFM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = addresses("TFM ", {16, 1, 1});
  // Wait for the prompt in the resized window before typing over it.
  auto clear_terminal=[&] {
    if (reference)
      enter_setup("DocClear(,1);");
    else
      prompt_command("DocClear(,1);",true,3);
  };
  clear_terminal();
  enter_setup(R"(PutFileLink("MenuProbe","::/Doc/Start.DD");"\n";)");
  constexpr std::string_view labels[]{
      "JIT=*.HC*;*.HH*", "GR =*.GR*",
      "Include           JIT", "Adam Include      JIT", "Copy", "Delete",
      "Type           TXT;GR", "DolDoc Edit        DD", "Move or Rename",
      "Mount           ISO.C", "Plain Text Edit   TXT", "Infile             IN",
      "Cancel"};
  auto open = [&](std::string_view label, std::string_view filename = {}) {
    const auto screen = visible(wait_text_at_column(label, 3));
    const auto at = screen.rfind(label);
    click_pixel((at % 81) * 8 + 4, (at / 81) * 8 + 4, mouse, true);
    return visible(wait([&](const Cells &cells) {
      const auto menu = visible(cells);
      return menu.find(filename) != std::string::npos &&
             (reference ? menu.find("TXT=*.HC*;*.HH*;*.IN*;*.PRJ*;*.DD*;*.TXT*")!=std::string::npos &&
                          menu.find("DD =*.HC*;*.HH*;*.IN*;*.PRJ*;*.DD*")!=std::string::npos :
                          menu.find("TXT=DD;*.TXT*")!=std::string::npos &&
                          menu.find("DD =JIT;*.IN*;*.PRJ*;*.DD*;UnholyC++")!=std::string::npos &&
                          menu.find("UnholyC++=*.UCPP;*.UHPP;*.UCPP.Z;*.UHPP.Z")!=std::string::npos) &&
             std::ranges::all_of(labels, [&](std::string_view item) {
               return menu.find(item) != std::string::npos;
             });
    }, "The terminal file menu did not show its expected labels"));
  };
  auto menu = open("MenuProbe", "T:/Doc/Start.DD.Z");
  constexpr uint32_t color = 0x9000;
  wait(
      [&](const Cells &cells) {
        return cells[12 * 80] == (color | 7) &&
               cells[12 * 80 + 48] == (color | 9) &&
               cells[38 * 80] == (color | 11) &&
               cells[38 * 80 + 48] == (color | 13);
      },
      "Terminal file menu frame differs from the reference");
  snapshot("terminal-file-menu");
  key("shift-esc");
  wait(
      [&](const Cells &cells) {
        return visible(cells).find("Move or Rename") == std::string::npos;
      },
      "The canceled file menu did not close");
  menu = open("MenuProbe");
  click_cell(menu.find("Type           TXT;GR"), mouse);
  wait_text("Public Domain Operating System");
  snapshot("terminal-file-type");

  enter_setup(R"(U8 *tf=DocLinkFile("FL:::/Doc/Start.DD,2");)");
  enter_setup(R"("MENU FILE %s\n",tf;Free(tf);)");
  wait_text("MENU FILE T:/Doc/Start.DD");

  setup_ram_disk("td", 'B', 4095);
  enter_setup(R"(FileWrite("B:/FILE0.TXT","menu bytes",10);)");
  auto file_link = [&](std::string_view path) {
    clear_terminal();
    enter_setup("PutFileLink(\"ScratchLink\",\"" + std::string(path) +
                "\");\"\\n\";");
    return open("ScratchLink");
  };
  auto rename_to = [&](std::string label, char digit) {
    label = "FileName:" + label;
    const auto digit_at = label.find(".TXT") - 1;
    const auto form = visible(wait_text(label));
    click_cell(form.find(label) + digit_at, mouse);
    key(std::string(1, digit));
    label[digit_at] = digit;
    wait_text(label);
    key("esc");
  };
  menu = file_link("B:/FILE0.TXT");
  click_cell(menu.find("Include           JIT"), mouse);
  wait_text("Not .HC File");
  key("shift-esc");
  wait(
      [&](const Cells &cells) {
        return visible(cells).find("Not .HC File") == std::string::npos;
      },
      "The canceled file warning did not close");
  menu = file_link("B:/FILE0.TXT");
  click_cell(menu.find("Copy"), mouse);
  rename_to("B:/FILE0.TXT", '1');
  enter_setup(
      R"("MC %d %d\n",FileFind("B:/FILE0.TXT"),FileFind("B:/FILE1.TXT");)");
  wait_text("MC 1 1");
  menu = file_link("B:/FILE1.TXT");
  click_cell(menu.find("Move or Rename"), mouse);
  rename_to("B:/FILE1.TXT", '2');
  enter_setup(
      R"("MM %d %d\n",FileFind("B:/FILE1.TXT"),FileFind("B:/FILE2.TXT");)");
  wait_text("MM 0 1");
  menu = file_link("B:/FILE2.TXT");
  click_cell(menu.find("Delete"), mouse);
  enter_setup(R"("MD %d\n",FileFind("B:/FILE2.TXT");)");
  wait_text("MD 0");

  enter_setup(R"(U8 *mi="I64 mj;mj=Fs->last_cc->coc.coc_head.next!=NULL;";)");
  enter_setup(R"(mi=MStrPrint("%sI64 MenuRun(){return 42;}",mi);)");
  enter_setup(R"(FileWrite("B:/MenuRun.HC",mi,StrLen(mi));)");
  menu = file_link("B:/MenuRun.HC");
  click_cell(menu.find("Include           JIT"), mouse);
  enter_setup(R"("ME %d %d\n",MenuRun,mj;Free(mi);)");
  wait_text("ME 42 1");

  enter_setup(R"(mi="public I64 MenuAdam(){return 43;}";)");
  enter_setup(R"(FileWrite("B:/MenuAdam.HC",mi,StrLen(mi));)");
  menu = file_link("B:/MenuAdam.HC");
  click_cell(menu.find("Adam Include      JIT"), mouse);
  enter_setup(R"("MA %d\n",MenuAdam;)");
  wait_text("MA 43");

  enter_setup(R"(mi="\x24RED\x24MENU EDIT BODY";)");
  enter_setup(R"(FileWrite("B:/MenuEdit.DD",mi,StrLen(mi));)");
  menu = file_link("B:/MenuEdit.DD");
  click_cell(menu.find("DolDoc Edit        DD"), mouse);
  wait_text_at_column("MENU EDIT BODY", 3);
  key("shift-esc");
  wait_text_at_column("ScratchLink", 3);
  menu = file_link("B:/MenuEdit.DD");
  click_cell(menu.find("Plain Text Edit   TXT"), mouse);
  wait_text_at_column("$RED$MENU EDIT BODY", 3);
  key("shift-esc");
  wait_text_at_column("ScratchLink", 3);

  enter_setup(R"(mi="FileWrite(\"B:/Ran.TXT\",\"ok\",2);\n";)");
  enter_setup(R"(FileWrite("B:/MenuInput.IN",mi,StrLen(mi));)");
  menu = file_link("B:/MenuInput.IN");
  click_cell(menu.find("Infile             IN"), mouse);
  enter_setup(R"("MI %d\n",FileFind("B:/Ran.TXT");)");
  wait_text("MI 1");

  if (reference)
    enter_setup(R"(ExeFile("::/Adam/Opt/Boot/BootDVDIns.HC",CCF_CMD_LINE);)");
  enter_setup(R"(DirMk("B:/IMGSRC");)");
  enter_setup(R"(FileWrite("B:/IMGSRC/DATA.TXT","menu bytes",10);)");
  // Wait for the ISO writer to return before typing the next menu command.
  enter_setup(R"(RedSeaISO("B:/Menu.ISO.C","B:/IMGSRC");"ISO ready %d\n",1;)");
  wait_text("ISO ready 1");
  menu = file_link("B:/Menu.ISO.C");
  click_cell(menu.find("Mount           ISO.C"), mouse);
  enter_setup(R"(mi=FileRead("M:/DATA.TXT");)");
  enter_setup(R"("MO %d\n",mi && MemCmp(mi,"menu bytes",10)==0;Free(mi);)");
  wait_text("MO 1");
  std::cout << "Terminal file menu canceled and ran all ten actions\n";
}

inline void CCharacterGraphicsTest::RunDocHighlight()
{
  cmd("WinMax;0;");
  cmd(R"(DocClear(,1);StrCpy(DocPut->filename.name,"Highlight.HC");)"
      R"(DocPrint(,"\x24\x46G,15\x24U0 hp() {\nif ((1)) 'x'; // U0\n/* outer\n)"
      R"(/* inner */ still\n*/ U0\n\"first\nsecond\"; U0\n\x24HL,0\x24U0 plain)"
      R"(\x24HL,1\x24 U0\n}\n");DocPut->line_start_col=0;0;)");
  auto screen = wait(
      [&](const Cells &cells) {
        const auto text = visible(cells);
        return text.find("second\"; U0") != std::string::npos &&
               text.find("U0 plain U0") != std::string::npos;
      },
      "The syntax highlight document did not draw", 200);
  auto text = visible(screen);
  auto color = [&](std::string_view line, size_t col, uint32_t expected) {
    const size_t at = text.rfind(line);
    if (at == std::string::npos)
      throw std::runtime_error("Missing highlight text " + std::string(line));
    const auto cell = at - at / 81 + col;
    const auto actual = (screen[cell] >> 8) & 15;
    if (actual != expected)
      throw std::runtime_error("Highlight color for " + std::string(line) +
                               " at column " + std::to_string(col) + " was " +
                               std::to_string(actual) + ", expected " +
                               std::to_string(expected));
  };
  color("U0 hp() {", 1, 1);
  color("if ((1)) 'x'; // U0", 0, 1);
  color("if ((1)) 'x'; // U0", 3, 15);
  color("if ((1)) 'x'; // U0", 4, 7);
  color("if ((1)) 'x'; // U0", 10, 6);
  color("if ((1)) 'x'; // U0", 17, 2);
  color("/* outer", 3, 2);
  color("/* inner */ still", 12, 2);
  color("*/ U0", 3, 1);
  color("\"first", 1, 6);
  color("second\"; U0", 1, 6);
  color("second\"; U0", 9, 1);
  color("U0 plain U0", 0, 15);
  color("U0 plain U0", 9, 1);
  snapshot("doc-highlight");

  cmd("CDocEntry *he=CAlloc(sizeof(CDocEntry));0;");
  cmd(R"(U32 *ha=DocHighlight(he,"U0",2,0x5F000);0;)");
  enter_setup(R"("HLC %X %X %X\n",ha[0],ha[1],ha[2];0;)");
  wait_text("HLC 5F155 5F130 0");
  cmd("Free(ha);U32 *hc=&highlight_hash_type_colors[HTt_KEYWORD];0;");
  cmd("I64 hsz=sizeof(highlight_hash_type_colors),old_hc=*hc;0;");
  cmd(R"(*hc=LTRED;ha=DocHighlight(he,"if",2,0x5F000);*hc=old_hc;0;)");
  enter_setup(R"("HCT %d %X %X %X %X\n",hsz,ha[0],ha[1],ha[2],*hc;0;)");
  wait_text("HCT 68 5FC69 5FC66 0 1");
  cmd("Free(ha);Free(he);0;");
  std::cout << "HolyC colors, writable keyword palette, highlight toggles and API matched\n";
  if (reference)
    return;

  vm.ResetDeadline(100s);
  cmd(R"(DocClear(,1);StrCpy(DocPut->filename.name,"Source.CpP");)"
      R"(DocPrint(,"\x23include <bit>\nconstexpr int n=0x2a; /* open\nstill */ return \"//\";\n\"first\nsecond\"; int\n");DocPut->line_start_col=0;0;)");
  screen=wait([](const Cells &cells) {
    const auto lines=visible(cells);
    return lines.find("#include <bit>")!=std::string::npos &&
           lines.find("still */ return")!=std::string::npos &&
           lines.find("second\"; int")!=std::string::npos &&
           lines.find("\\nconstexpr")==std::string::npos;
  },"C++ source did not draw");
  text=visible(screen);
  color("#include <bit>",1,3);
  color("constexpr int",1,1);
  color("0x2a; /* open",2,13);
  color("still */ return",1,2);
  color("still */ return",10,1);
  color("still */ return",17,6);
  color("second\"; int",1,6);
  color("second\"; int",10,1);
  snapshot("doc-cpp");

  // The keyboard echo can show a complete string literal before its
  // closing quote. Spell the first character as an escape in the command.
  for (std::string ext : {"UCPP","uHpP","UCPP.Z","UHPP.Z"}) {
    cmd("DocClear(,1);StrCpy(DocPut->filename.name,\"Source."+ext+"\");"
        R"(DocPrint(,"\x63onstexpr U64 count=42; // )"+ext+R"(\n");DocPut->line_start_col=0;0;)");
    screen=wait([&](const Cells &cells) {
      const auto lines=visible(cells);
      return lines.find("constexpr U64 count=42; // "+ext)!=std::string::npos &&
             lines.find(ext+"\\n")==std::string::npos;
    },"UnholyC++ source did not draw");
    text=visible(screen);
    color("constexpr U64",1,1);
    color("constexpr U64",11,1);
    color("42; //",0,13);
    color("42; //",5,2);
  }
  cmd(R"(DocClear(,1);StrCpy(DocPut->filename.name,"Source.asm");)"
      R"(DocPrint(,"%%macro demo 1\n.loop: MOV rax, 42 ; end\ndb 'a;b'\n");DocPut->line_start_col=0;0;)");
  screen=wait([](const Cells &cells) {
    const auto lines=visible(cells);
    return lines.find("%macro demo")!=std::string::npos &&
           lines.find(".loop: MOV rax")!=std::string::npos &&
           lines.find("db 'a;b'")!=std::string::npos &&
           lines.find("\\n.loop")==std::string::npos;
  },"NASM source did not draw");
  text=visible(screen);
  color("%macro demo",1,3);
  color(".loop: MOV",1,5);
  color(".loop: MOV",8,1);
  color("rax, 42 ; end",1,12);
  color("rax, 42 ; end",10,2);
  color("db 'a;b'",0,3);
  color("db 'a;b'",5,6);
  snapshot("doc-asm");

  cmd(R"(StrCpy(DocPut->filename.name,"Highlight.HC");I64 dsz;U8 *dout;CDoc *sd;0;)");
  for (std::string path : {"Adam/DolDoc/DocGet.asm","Adam/DolDoc/DocNew.UCPP"}) {
    cmd("sd=DocRead(\"::/"+path+"\");0;");
    const auto original=ReadText(path);
    Check(save_diagnostic("original",true,"sd")==original,("Source changed on read "+path).c_str());
    cmd(R"(DocPrint(sd,"  ");0;)");
    Check(save_diagnostic("edited",true,"sd","EDT ")=="  "+original,("Source edit changed "+path).c_str());
    cmd("DocDel(sd);0;");
  }
  std::cout << "C++ and NASM colors and source edits matched\n";
}

inline void CCharacterGraphicsTest::RunDocMouseRelease()
{
  vm.ResetDeadline(100s);
  cmd("AutoComplete(0);");
  if (reference)
    upload("Linux/Fixtures/DocMouseReleaseProbe.HC", true);
  else
    cmd(R"(ExeFile2("::/DocMouseReleaseProbe.HC");0;)");
  cmd("ReleaseProbeAddresses;");
  const auto mouse = addresses("MB ", {16, 1, 1});
  const auto observed = addresses("OBS ", {32, 16, 8});
  const auto entries = addresses("ENTRIES ", {16, 8, 8});
  cmd("ReleaseProbeStart;0;");

  std::array<uint64_t, 2> tasks{}, markers{};
  wait([&](const Cells &) {
    tasks = ReadPhysical<2>(vm, observed[1]);
    markers = ReadPhysical<2>(vm, entries[0]);
    for (size_t i = 0; i < tasks.size(); i++)
      if (!in_memory(tasks[i], sizeof(CTask)) ||
          !in_memory(markers[i], sizeof(CDocEntryBase)))
        return false;
    return true;
  }, "The document release probe windows did not start");

  const auto focus = [&] { return ReadPhysical<1>(vm, observed[2])[0]; };
  const auto solid = [&](size_t i) {
    return ReadPhysical<1>(vm, markers[i] +
           offsetof(CDocEntryBase, de_flags))[0] & DOCEF_SOLID_BORDER;
  };
  const auto second_doc = ReadPhysical<1>(vm, tasks[1] +
                          offsetof(CTask, display_doc))[0];
  Check(in_memory(second_doc, sizeof(CDoc)), "Invalid release document");
  const auto counts = [&] { return ReadPhysical<4>(vm, observed[0]); };
  Check(counts() == std::array<uint64_t, 4>{},
        "The document release probe did not clear its key counts");

  for (bool right : {false, true}) {
    move_pointer(44, 52, mouse, 0);
    pointer_button(true, mouse, right);
    wait([&](const Cells &) { return focus() == tasks[0] && solid(0); },
         "The pressed document did not take focus and keep its outline");

    // Release over the second row while the new window's cursor is on its action.
    move_pointer(356, 60, mouse, 0);
    pointer_button(false, mouse, right);
    const std::array<uint64_t, 4> expected{0, 0, 1, uint64_t(right)};
    wait([&](const Cells &) { return counts() == expected; },
         right ? "Right release did not deliver Enter to the destination document"
               : "Left release did not deliver Space to the destination document");
    Check(focus() == tasks[1], "Release did not focus the destination document");
    Check(ReadPhysical<1>(vm, second_doc + offsetof(CDoc, cur_entry))[0] ==
              markers[1],
          "Release moved the destination document cursor");
    Check(solid(0), "Cross-window release cleared the pressed entry outline");
  }

  move_pointer(44, 52, mouse, 0);
  pointer_button(true, mouse);
  pointer_button(false, mouse);
  wait([&](const Cells &) {
    return counts() == std::array<uint64_t, 4>{1, 0, 1, 1} && !solid(0);
  }, "Left release within one document did not activate and clear its outline");
  std::cout << "Document mouse releases matched focus, keys, and outlines\n";
}

inline void CCharacterGraphicsTest::RunDocPendingRelease()
{
  vm.ResetDeadline(100s);
  cmd("AutoComplete(0);");
  if (reference)
    upload("Linux/Fixtures/DocPendingReleaseProbe.HC", true);
  else
    cmd(R"(ExeFile2("::/DocPendingReleaseProbe.HC");0;)");
  cmd("SwapProbeAddresses;");
  const auto mouse = addresses("PMS ", {16, 1, 1});
  const auto observed = addresses("PSW ", {16, 8, 8});
  const auto fields = addresses("PDE ");
  cmd("SwapProbeStart;0;");

  uint64_t task = 0;
  wait([&](const Cells &) {
    task = ReadPhysical<1>(vm, observed[2])[0];
    return in_memory(task, sizeof(CTask));
  }, "The pending release probe window did not start");
  const auto entry = ReadPhysical<1>(vm, fields[0])[0];
  Check(in_memory(entry, sizeof(CDocEntryBase)), "Invalid pending release document entry");
  const auto stage = [&] { return ReadPhysical<1>(vm, observed[1])[0]; };
  const auto counts = [&] { return ReadPhysical<2>(vm, observed[0]); };

  for (const char *mode : {"l", "r", "d"}) {
    const bool right = *mode == 'r', deleted = *mode == 'd';
    auto expected = counts();
    if (!deleted)
      ++expected[right];
    move_pointer(44, 52, mouse, 0);
    key(mode);
    wait([&](const Cells &) { return stage() == 1; },
         "The pending release probe did not start watching the button");
    pointer_button(true, mouse, right);
    pointer_button(false, mouse, right);
    wait([&](const Cells &) { return stage() >= 2; },
         "The pending release probe did not replace the display document");
    Check(stage() == 2, "The document changed after the click had resolved");
    wait([&](const Cells &) {
      return !ReadPhysical<1>(vm, fields[right ? 2 : 1])[0] && counts() == expected;
    }, deleted ? "A deleted document received a pending click"
               : "The pending click did not use the original document");

    if (deleted) {
      std::this_thread::sleep_for(150ms);
      Check(counts() == expected, "The task queued an action for a deleted document");
    } else {
      Check(!(ReadPhysical<1>(vm, entry +
             offsetof(CDocEntryBase, de_flags))[0] & DOCEF_SOLID_BORDER),
            "Release left the original entry outlined after the document changed");
      key("b");
      wait([&](const Cells &) { return stage() == 0; },
           "The pending release probe did not restore the original document");
    }
  }
  key("q");
  wait([&](const Cells &cells) {
    return visible(cells).find("Plain replacement") == std::string::npos &&
           visible(cells).find("T:/Demo/Graphics>") != std::string::npos;
  }, "The pending release probe did not return to the terminal");
  std::cout << "Pending clicks used the live original document and skipped a deleted one\n";
}

inline void CCharacterGraphicsTest::RunControlCaptureOrigin()
{
  vm.ResetDeadline(80s);
  if (reference)
    upload("Linux/Fixtures/ControlCaptureOriginProbe.HC", true);
  else
    cmd(R"(ExeFile2("::/ControlCaptureOriginProbe.HC");0;)");
  // JIT globals can reuse heap bytes. Only the later E key should arm a throw.
  // A long command at the graphics prompt scrolls the address labels left.
  cmd("MemSet(capture_abort,0,sizeof(capture_abort));");
  cmd("CaptureAddresses;DocPut->line_start_col=0;0;");
  const auto mouse = addresses("CAPMS ", {16, 1, 1});
  const auto fields = addresses("CAPST ", {128, 8, 8});
  const auto abort = addresses("CAPEX ", {72, 1, 8});
  cmd("CaptureStart;0;");

  uint64_t task = 0;
  wait([&](const Cells &) {
    task = ReadPhysical<1>(vm, fields[1])[0];
    return in_memory(task, sizeof(CTask)) && ReadPhysical<1>(vm, fields[2])[0] == task;
  }, "The control capture probe did not take focus");
  for (bool right : {false, true}) {
    const int64_t x = right ? 36 : 44, y = right ? 60 : 68;
    const auto stats = [&] {
      return ReadPhysical<8>(vm, fields[0] + right * 8 * sizeof(uint64_t));
    };
    move_pointer(x, y, mouse, 0);
    pointer_button(true, mouse, right);
    wait([&](const Cells &) {
      return stats()[0] >= 2 &&
             ReadPhysical<1>(vm, task + offsetof(CTask, pix_left))[0] == 104 &&
             ReadPhysical<1>(vm, task + offsetof(CTask, pix_top))[0] == 80;
    }, "The captured control did not move its window");
    const auto first = stats();
    Check(first[1] == 20 && first[2] == 20, "The initial control coordinates differ");

    move_pointer(x + 5, y + 7, mouse, 0);
    wait([&](const Cells &) {
      const auto held = stats();
      return held[3] == 25 && held[4] == 27;
    }, "The held control callback changed its coordinate origin");
    pointer_button(false, mouse, right);
    const auto released = stats();
    Check(released[5] == 1 && released[6] == 25 && released[7] == 27,
          "The captured control release changed its coordinate origin");
    wait([&](const Cells &) {
      return ReadPhysical<1>(vm, task + offsetof(CTask, pix_left))[0] == 24 &&
             ReadPhysical<1>(vm, task + offsetof(CTask, pix_top))[0] == 48;
    }, "The control capture probe did not return to its starting position");
  }
  const auto failure = [&] { return ReadPhysical<9>(vm, abort[0]); };
  const auto arm = [&] {
    key("e");
    wait([&](const Cells &) { return failure()[0]==1; },
         "The control exception probe did not arm");
  };
  const auto resumed = [&] {
    wait([&](const Cells &) { return failure()[4]!=UINT64_MAX; },
         "Window updates did not return after the control exception");
    const auto data=failure();
    if (data[4]<650 || data[5])
      throw std::runtime_error("Control exception recovery took "+
                               std::to_string(data[4])+" jiffies with "+
                               std::to_string(data[5])+" extra updates");
  };
  for (bool right : {false,true}) {
    move_pointer(44,68,mouse,0);
    const auto release_addr=fields[0]+(right*8+5)*sizeof(uint64_t);
    const auto releases=ReadPhysical<1>(vm,release_addr)[0];
    arm();
    pointer_button(true,mouse,right);
    wait([&](const Cells &) { return failure()[1]==1; },
         "The captured control did not throw");
    MouseMove(vm,100,84);
    MouseButton(vm,right ? "right" : "left",false);
    wait([&](const Cells &) {
      return !ReadPhysical<1>(vm,mouse[right ? 2 : 1],'b')[0] &&
             ReadPhysical<1>(vm,mouse[0])[0]>70;
    }, "The pointer did not release outside the aborted control");
    resumed();
    const auto release=ReadPhysical<3>(vm,release_addr);
    if (release[0]!=releases)
      throw std::runtime_error("An aborted capture delivered a release at "+
                               std::to_string(release[1])+","+
                               std::to_string(release[2]));
  }

  Check(ReadPhysical<1>(vm,abort[1],'b')[0],"The mouse wheel is unavailable");
  arm();
  MouseButton(vm,"wheel-up",true);
  MouseButton(vm,"wheel-up",false);
  wait([&](const Cells &) { return failure()[1]==1; },
       "The wheel callback did not throw");
  resumed();
  wait([&](const Cells &) { return failure()[6]!=0; },
       "The wheel delta was lost after the callback threw");
  const auto wheel=failure();
  Check(wheel[6]==1 && wheel[7] && wheel[7]==wheel[8],
        "Wheel recovery changed the pending delta");
  std::cout << "The window manager unwound failed captures and retried the wheel delta\n";

  key("q");
  wait([&](const Cells &) {
    return ReadPhysical<1>(vm, fields[2])[0] != task;
  }, "The control capture probe did not return focus to the terminal");
  std::cout << "Captured client and border controls retained their coordinate origins\n";
}

inline void CCharacterGraphicsTest::RunKeyboardMenuPointer()
{
  vm.ResetDeadline(80s);
  cmd("I64 *km_u=&winmgr.updates;U32 *km_b=kbd.down_bitmap;0;");
  cmd(R"("\n  KMP %X %X %X\n",&ms.pos.x,km_u,km_b;0;)");
  const auto mouse = addresses("KMP ", {16, 8, 32});
  cmd(R"(ExeFile("::/Demo/PullDownMenu.HC");0;)");
  wait_text("pull-down menu will appear");
  move_pointer(200, 160, mouse, 0);

  const CWindowInput menu{vm,mouse[0],mouse[1],mouse[2]};
  KeyboardKey(vm,"meta_l",true);
  menu.Position(0,0);
  menu.Hold("right",SC_CURSOR_RIGHT);
  MouseMove(vm,40,18);
  menu.Position(220,169);

  KeyboardKey(vm,"right",false);
  menu.Position(40,0);
  for (uint64_t y : {8,16,0})
    menu.Arrow("down",SC_CURSOR_DOWN,40,y);
  menu.Arrow("right",SC_CURSOR_RIGHT,88,0);
  for (uint64_t y : {8,16,24})
    menu.Arrow("down",SC_CURSOR_DOWN,88,y);
  KeyboardKey(vm,"meta_l",false);
  menu.Position(200,160);
  wait_text("ption # 2");
  key("esc");
  cmd(R"("\n  Keyboard menu returned\n";0;)");
  wait_text("Keyboard menu returned ");
  std::cout << "The keyboard menu exposed and restored the guest mouse position\n";
}

inline void CCharacterGraphicsTest::RunKeyboardMenuFocus()
{
  vm.ResetDeadline(80s);
  if (reference)
    upload("Linux/Fixtures/MenuFocusProbe.HC", true);
  else
    cmd(R"(ExeFile2("::/MenuFocusProbe.HC");0;)");
  cmd("FocusProbeAddresses;");
  const auto mouse=addresses("MFA ", {16, 8, 8});
  const auto fields=addresses("MFB ", {16, 40, 1});
  const auto keys=addresses("MFC ", {32, 1, 1});
  const CWindowInput menu{vm,mouse[0],mouse[1],keys[0]};
  const auto closed=fields[1]+4*sizeof(uint64_t);
  const auto focus=[&] { return ReadPhysical<1>(vm, mouse[2])[0]; };
  const auto terminal=focus();
  const auto show=[&] { return ReadPhysical<1>(vm, fields[2], 'b')[0]&1; };
  const auto frames=[&](uint64_t count) {
    const auto target=ReadPhysical<1>(vm, mouse[1])[0]+count;
    wait([&](const Cells &) { return ReadPhysical<1>(vm, mouse[1])[0]>=target; },
         "The keyboard menu stopped updating");
  };
  const auto run=[&](int close_origin) {
    const auto position=[&](const char *step,uint64_t x,uint64_t y) {
      const auto actual=ReadPhysical<2>(vm, mouse[0]);
      if (actual!=std::array<uint64_t,2>{x,y})
        throw std::runtime_error(
            "Menu focus probe "+std::to_string(close_origin)+" "+step+" expected ("+
            std::to_string(x)+", "+std::to_string(y)+"), got ("+
            std::to_string(actual[0])+", "+std::to_string(actual[1])+")");
    };
    // While the menu owns WinMgrSleep, drive disposal from this test task.
    // The fixture waits for the old window's heap to go away before release.
    if (close_origin==2)
      cmd("FocusProbeStart(2);while (!focus_results[4]) {TaskKillDying;Sleep(5);}0;");
    else
      cmd("FocusProbeStart("+std::to_string(close_origin)+");0;");
    std::array<uint64_t,2> tasks{};
    wait([&](const Cells &) {
      tasks=ReadPhysical<2>(vm, fields[0]);
      return tasks[0] && tasks[1] && focus()==tasks[0];
    }, "The menu focus windows did not open");
    move_pointer(200, 160, mouse, 0);
    KeyboardKey(vm, "meta_l", true);
    menu.Position(0,0);
    frames(4);
    position("opened",0,0);
    menu.Arrow("right",SC_CURSOR_RIGHT,32,0);
    menu.Arrow("down",SC_CURSOR_DOWN,32,8);
    wait([&](const Cells &) {
      return focus()==tasks[1] && (!close_origin ||
                                  ReadPhysical<1>(vm, closed)[0]);
    }, "The second window did not take focus during keyboard menu navigation");
    frames(4);
    Check(show(), "Changing focus closed the keyboard menu");
    position("focus changed",32,8);
    const uint64_t x=close_origin ? 32 : 64;
    menu.Arrow("right",SC_CURSOR_RIGHT,x,0);
    menu.Arrow("down",SC_CURSOR_DOWN,x,8);
    KeyboardKey(vm, "meta_l", false);
    wait([&](const Cells &) {
      return ReadPhysical<4>(vm, fields[1])==std::array<uint64_t,4>{0,21,0,201};
    }, "The keyboard menu did not send both arguments to the new focus");
    frames(4);
    position("released",200,160);
    Check(!show(), "Releasing the Windows key did not close the keyboard menu");
    key("q");
    wait([&](const Cells &) { return focus()==terminal; },
         "The menu focus windows did not return focus to the terminal");
  };
  run(0);
  if (!reference) {
    run(1);
    run(2);
  }
  std::cout << "The keyboard menu retained its position and sent the focused command\n";
}

inline void CCharacterGraphicsTest::RunMouseMenuFocus()
{
  vm.ResetDeadline(60s);
  cmd("FocusProbeAddresses;");
  const auto state=addresses("MFA ", {16, 8, 8});
  const auto fields=addresses("MFB ", {16, 40, 1});
  const auto buttons=addresses("MFC ", {32, 1, 1});
  const std::array<uint64_t,3> mouse{state[0],buttons[1],buttons[2]};
  const auto focus=[&] { return ReadPhysical<1>(vm, state[2])[0]; };
  const auto terminal=focus();
  cmd("FocusProbeStart(0,TRUE);0;");
  std::array<uint64_t,2> tasks{};
  wait([&](const Cells &) {
    tasks=ReadPhysical<2>(vm, fields[0]);
    return tasks[0] && tasks[1] && focus()==tasks[0];
  }, "The mouse menu focus windows did not open");
  move_pointer(40, 3, mouse, 0);
  pointer_button(true, mouse);
  move_pointer(40, 8, mouse, 0);
  wait([&](const Cells &) { return focus()==tasks[1]; },
       "The second window did not take focus during mouse menu navigation");
  const auto target=ReadPhysical<1>(vm, state[1])[0]+4;
  wait([&](const Cells &) { return ReadPhysical<1>(vm, state[1])[0]>=target; },
       "The mouse menu stopped updating");
  Check(ReadPhysical<1>(vm, fields[2], 'b')[0],
        "Changing focus closed the mouse menu during a held press");
  vm.Command(
      R"({"execute":"input-send-event","arguments":{"events":[)"
      R"({"type":"rel","data":{"axis":"y","value":20}},)"
      R"({"type":"btn","data":{"button":"left","down":false}}]}})");
  for (unsigned attempt=0;;attempt++) {
    const auto menu=ReadPhysical<1>(vm,fields[2],'b')[0];
    const auto result=ReadPhysical<4>(vm,fields[1]);
    if (!menu && result==std::array<uint64_t,4>{0,22,0,202})
      break;
    if (attempt==180) {
      const auto xy=ReadPhysical<2>(vm,mouse[0]);
      const auto active=focus();
      std::ostringstream error;
      error<<"The mouse menu did not send the release position's command to the new focus\n"
           <<"Pointer "<<xy[0]<<','<<xy[1]<<", left "<<ReadPhysical<1>(vm,buttons[1],'b')[0]
           <<", menu "<<menu<<", focus "
           <<(active==tasks[0]?"first":active==tasks[1]?"second":"other")
           <<", commands "<<result[0]<<'/'<<result[2]<<" and "<<result[1]<<'/'<<result[3]
           <<'\n'<<visible(capture());
      throw std::runtime_error(error.str());
    }
    std::this_thread::sleep_for(30ms);
  }
  Check(ReadPhysical<2>(vm, mouse[0])==std::array<uint64_t,2>{40,18},
        "The mouse menu did not process movement in the release packet");
  key("q");
  wait([&](const Cells &) { return focus()==terminal; },
       "The mouse menu focus windows did not return focus to the terminal");
  std::cout << "The mouse menu stayed open and sent the focused command\n";
}

inline void CCharacterGraphicsTest::RunDocGraphics()
{
  cmd("WinMax;I64 dgr=-999,dgmat[16];0;");
  cmd(R"("DGA %X %X %X\n",&dgr,dgmat,&Fs->popup_task;0;)");
  const auto vars = addresses("DGA ", {8, 128, 8});
  cmd(R"("DGS %X %X %X\n",&Fs->next_settings,&Fs->win_top,&Fs->win_left;0;)");
  const auto task = addresses("DGS ");
  const auto settings = ReadPhysical<1>(vm, task[0]);
  cmd(R"("DGM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;0;)");
  const auto mouse = addresses("DGM ", {16, 1, 1});
  auto result = [&](int64_t value) {
    wait(
        [&](const Cells &) {
          return ReadPhysical<1>(vm, vars[0])[0] == uint64_t(value) &&
                 !ReadPhysical<1>(vm, vars[2])[0];
        },
        "The graphics dialog did not return its selection", 350);
  };
  auto palette = [&](std::string_view test, std::string_view options,
                     std::string_view label, int64_t value) {
    vm.ResetDeadline(80s);
    cmd("DocClear(,1);dgr=PopUpColor(\"" + std::string(test) + "\\n\"" +
        std::string(options) + ");0;");
    const auto screen = visible(wait_text(label));
    Check(screen.find(test) != std::string::npos, "Missing palette header");
    if (test=="Palette bytes")
      Check(screen.find("TRANSPARENT")==std::string::npos &&
                screen.find("DEFAULT")==std::string::npos,
            "Palette options used bits above the low byte");
    click_cell(screen.find(label), mouse);
    result(value);
  };
  palette("Palette color", ",0,0", "__RED", 4);
  palette("Palette transparent", ",1,0", "TRANSPARENT", 255);
  palette("Palette default", ",0,1", "DEFAULT", INT32_MIN);
  palette("Palette bytes", ",256,512", "__RED", 4);
  palette("Palette high byte", ",258,256", "TRANSPARENT", 255);
  cmd(R"(DocClear(,1);dgr=PopUpColor;0;)");
  wait_text("__LTGREEN");
  key("shift-esc");
  result(-1);

  vm.ResetDeadline(80s);
  cmd(R"(DocClear(,1);dgr=PopUpColorLighting("Lighting colors\n");0;)");
  // The first swatch can appear while the second column is still drawing.
  const auto lighting = visible(wait_text("__WHITE              __ __WHITE              __"));
  Check(lighting.find("Single-Sided Full-Range") != std::string::npos &&
            lighting.find("Double-Sided Half-Range") != std::string::npos,
        "Missing lighting choices");
  const auto white = lighting.rfind("__WHITE");
  Check(white % 81 > 20, "Missing paired lighting choices");
  snapshot("lighting-colors");
  click_cell(white, mouse);
  result(0x300F);

  vm.ResetDeadline(80s);
  cmd("MemSet(dgmat,0xA5,128);dgr=PopUpTransform(dgmat);0;");
  wait_text("Angles are in degrees");
  key("shift-esc");
  result(0);
  const auto untouched = ReadPhysical<16>(vm, vars[1]);
  Check(
      std::all_of(untouched.begin(), untouched.end(),
                  [](uint64_t word) { return word == 0xA5A5A5A5A5A5A5A5ULL; }),
      "Canceled transform changed the matrix");

  cmd("dgr=PopUpTransform(dgmat);0;");
  wait_text("Z Offset:");
  snapshot("transform-fields");
  key("esc");
  result(1);
  constexpr uint64_t scale = uint64_t{1} << 32;
  std::array<uint64_t, 16> identity{};
  identity[0] = identity[5] = identity[10] = identity[15] = scale;
  Check(ReadPhysical<16>(vm, vars[1]) == identity,
        "The default transform did not produce the identity matrix");

  vm.ResetDeadline(80s);
  cmd("dgr=-999;dgr=PopUpTransform(dgmat);0;");
  wait_text("Z Offset:");
  key("home");
  const char *fields[]{
      "    2.000000", "    3.000000", "    4.000000", "   90.000000", nullptr,
      nullptr,        "    1.500000", "   -2.250000", "    3.250000",
  };
  for (size_t i = 0; i < std::size(fields); i++) {
    if (fields[i])
      type(fields[i]);
    if (i + 1 < std::size(fields))
      key("tab");
  }
  snapshot("transform-edit");
  key("esc");
  result(1);
  std::array<uint64_t, 16> transformed{};
  transformed[1] = uint64_t{0} - 3 * scale;
  transformed[3] = 3 * scale / 2;
  transformed[4] = 2 * scale;
  transformed[7] = uint64_t{0} - 9 * scale / 4;
  transformed[10] = 4 * scale;
  transformed[11] = 13 * scale / 4;
  transformed[15] = scale;
  Check(ReadPhysical<16>(vm, vars[1]) == transformed,
        "The edited transform matrix differs");

  vm.ResetDeadline(80s);
  auto dither_title = [&](std::string_view title) {
    return visible(wait(
        [&](const Cells &cells) {
          const auto screen = visible(cells);
          const auto found = screen.rfind(title);
          return ReadPhysical<1>(vm, vars[2])[0] &&
                 found != std::string::npos &&
                 screen[found + title.size()] == ' ';
        },
        "Missing dither dialog"));
  };
  cmd(R"(DocClear(,1);dgr=PopUpColorDither("Dither swatches\n");0;)");
  const auto swatches = dither_title("Dither swatches");
  const auto title = swatches.rfind("Dither swatches");
  const auto x = (title % 81) * 8, y = (title / 81) * 8 + 16;
  Check(x + 170 <= 640 && y + 170 <= 480, "Dither grid is outside the screen");
  bool drawn = false;
  for (unsigned i = 0; i < 20 && !drawn; ++i) {
    snapshot("dither-grid");
    const auto frame = ReadVGA(dir / "dither-grid.ppm");
    auto pixel = [&](size_t dx, size_t dy) {
      const auto *p = &frame[((y + dy) * 640 + x + dx) * 3];
      return std::array<uint8_t, 3>{p[0], p[1], p[2]};
    };
    drawn = pixel(4, 4) == std::array<uint8_t, 3>{0, 0, 0} &&
            pixel(15, 4) == std::array<uint8_t, 3>{0, 0, 168} &&
            pixel(4, 24) == std::array<uint8_t, 3>{0, 168, 0} &&
            pixel(25, 24) == std::array<uint8_t, 3>{0, 168, 0};
    if (!drawn)
      std::this_thread::sleep_for(65ms);
  }
  Check(drawn, "The dither grid did not paint the expected palette");
  click_pixel(x + 25, y + 15, mouse);
  result(0x40020001);
  cmd(R"(DocClear(,1);dgr=PopUpColorDither("Dither cancel\n");0;)");
  dither_title("Dither cancel");
  key("esc");
  result(-1);

  vm.ResetDeadline(80s);
  cmd("DocClear(,1);0;");
  cmd(R"(Cd("::/Demo/Graphics");0;)");
  wait_text("T:/Demo/Graphics>");
  cmd(R"(FlushMsgs;ExeFile2("Doodle");0;)");
  wait([&](const Cells &) { return ReadPhysical<1>(vm, task[0]) != settings; },
       "The original Doodle did not enter its drawing loop");
  click_pixel(320, 200, mouse, true);
  const auto doodle = visible(wait_text("__RED"));
  click_cell(doodle.find("__RED"), mouse);
  move_pointer(120, 120, mouse);
  pointer_button(true, mouse);
  move_pointer(180, 120, mouse);
  pointer_button(false, mouse);
  snapshot("doodle-stroke");
  const auto frame = ReadVGA(dir / "doodle-stroke.ppm");
  const auto *pixel = &frame[(120 * 640 + 150) * 3];
  Check(pixel[0] > 120 && pixel[1] < 100 && pixel[2] < 100,
        "Doodle did not draw with the selected red color");
  key("spc");
  wait(
      [&](const Cells &cells) {
        return ReadPhysical<1>(vm, task[0]) == settings &&
               visible(cells).find("T:/Demo/Graphics>") != std::string::npos;
      },
      "Doodle did not restore its settings and return to the prompt");
  std::cout << "Palette, lighting, transform and dither dialogs matched\n";
  std::cout
      << "Doodle.HC selected red, drew a stroke and restored its settings\n";
  RunKeyboardMenuPointer();
  RunKeyboardMenuFocus();
  RunMouseMenuFocus();
  RunDocPendingRelease();
  RunControlCaptureOrigin();
  RunDocMouseRelease();
}
