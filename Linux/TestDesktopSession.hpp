#pragma once

#include "TestReferenceBoot.hpp"

inline void CCharacterGraphicsTest::WaitDesktop(std::string_view initial_prompt,bool ram_boot,
                                               bool optional_tour)
{
  vm.ResetDeadline(150s);
  const bool stock_terminal = reference && !reference_dictionary && initial_prompt == "T:/Home>" &&
      (desktop == CDesktopTest::None || desktop == CDesktopTest::UserTerminal ||
       desktop == CDesktopTest::RebootPrompt || desktop == CDesktopTest::TopStatements ||
       desktop == CDesktopTest::TerminalFileMenu || desktop == CDesktopTest::Debugger ||
       desktop == CDesktopTest::NativeSourceMap || desktop == CDesktopTest::FileDiff ||
       desktop == CDesktopTest::SpriteGeometry || desktop == CDesktopTest::SpriteInterpolation ||
       desktop == CDesktopTest::SpriteText || desktop == CDesktopTest::SpriteCurves ||
       desktop == CDesktopTest::SpriteMesh || desktop == CDesktopTest::DocSpriteMesh ||
       desktop == CDesktopTest::DocSpriteHit ||
       desktop == CDesktopTest::MultiProc || desktop == CDesktopTest::DocUndo ||
       desktop == CDesktopTest::DocClipboard || desktop == CDesktopTest::RevFile ||
       desktop == CDesktopTest::CompilerParserWarning || desktop == CDesktopTest::ScreenCastVideo);
  if (reference) {
    auto debug = dir / "debugcon.bin";
    const auto old_size = fs::exists(debug) ? fs::file_size(debug) : 0;
    if (stock_terminal) {
      AnswerReferenceDVD(vm,dir,ram_boot,optional_tour);
    } else {
      const bool startup_prompt = desktop == CDesktopTest::SpriteCode ||
                                  desktop == CDesktopTest::PersonalMenu ||
                                  desktop == CDesktopTest::DocPlainToggle ||
                                  desktop == CDesktopTest::DocRunKey ||
                                  desktop == CDesktopTest::FileManager ||
                                  desktop == CDesktopTest::TourHelp ||
                                  desktop == CDesktopTest::TourBasics ||
                                  desktop == CDesktopTest::TourLinks ||
                                  desktop == CDesktopTest::DocWidgetContent ||
                                  desktop == CDesktopTest::DocWidgetControls ||
                                  desktop == CDesktopTest::SpriteResourceActions;
      std::this_thread::sleep_for(
          startup_prompt || desktop == CDesktopTest::HostDisc ||
                  desktop == CDesktopTest::DocGraphics || desktop == CDesktopTest::DocHighlight ||
                  desktop == CDesktopTest::DocClipboard || desktop == CDesktopTest::RevFile ||
                  desktop == CDesktopTest::DocMacro || desktop == CDesktopTest::DocFind ||
                  desktop == CDesktopTest::FindWizard || desktop == CDesktopTest::DocRenumAsm
              ? 25s : 12s);
      if (startup_prompt) {
        // The install prompt can open behind the other terminal.
        vm.Hmp("mouse_move -220 0");
        std::this_thread::sleep_for(150ms);
        vm.Hmp("mouse_button 1");
        std::this_thread::sleep_for(80ms);
        vm.Hmp("mouse_button 0");
      }
      const auto prompt_wait = desktop == CDesktopTest::FileManager ||
                                       desktop == CDesktopTest::TourLinks ||
                                       desktop == CDesktopTest::DocWidgetContent ||
                                       desktop == CDesktopTest::DocWidgetControls ||
                                       desktop == CDesktopTest::SpriteResourceActions ? 5s : 2s;
      if (desktop == CDesktopTest::DocWidgetControls) {
        key("ctrl-alt-t");
        std::this_thread::sleep_for(prompt_wait);
      } else if (desktop == CDesktopTest::DocWidgetContent) {
        // Once.HC checks the DVD for the tour before asking the second question.
        vm.Hmp("sendkey n 200");
        std::this_thread::sleep_for(12s);
        vm.Hmp("sendkey n 200");
        std::this_thread::sleep_for(prompt_wait);
      } else {
        key("n");
        std::this_thread::sleep_for(prompt_wait);
        key("n");
        std::this_thread::sleep_for(prompt_wait);
      }
    }
    cmd("I64 cgtext=gr.text_base;");
    cmd("I64 cgi;for(cgi=0;cgi<8;cgi++)OutU8(0xE9,cgtext.u8[cgi]);");
    for (unsigned i = 0; i < 100; i++) {
      if (fs::exists(debug) && fs::file_size(debug) >= old_size + 8) {
        const auto bytes = FileRead(debug);
        base = ReadLE(bytes, bytes.size() - 8, 8);
        break;
      }
      std::this_thread::sleep_for(50ms);
    }
    if (!in_memory(base, 19200))
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 (dir / "reference-startup.ppm").string() + R"("}})");
  } else {
    std::smatch match;
    Check(std::regex_search(boot, match, std::regex(R"(text base (0x[0-9a-f]+))")),
          "Missing text base address");
    base = std::stoull(match[1].str(), nullptr, 16);
  }
  Check(in_memory(base, 19200), "Invalid character graphics text buffer");
  if (!reference_dictionary)
    prompt = initial_prompt;
  wait_text(initial_prompt);
  if (stock_terminal) {
    // HomeSys calls ACInit after sending Once to the first terminal.
    cmd("while(!Bt(&sys_run_level,RLf_AUTO_COMPLETE))Yield;TaskWait(adam_task);"
        "WinToTop;\"Stock terminal %s\\n\",\"ready\";");
    wait([&](const Cells &cells) {
      return visible(cells).find("Stock terminal ready") != std::string::npos;
    }, "The stock terminal did not regain focus after ACInit", 1800);
  }
}

inline void CCharacterGraphicsTest::RunDesktop(std::string_view initial_prompt)
{
  WaitDesktop(initial_prompt);
  if (desktop == CDesktopTest::TourHelp) {
    if (reference)
      cmd(R"(Cd("::/Misc/Tour");InFile("Tour");)");
    else {
      wait_text("Install onto hard drive (y or n)?");
      key("n");
      wait_text("Take Tour(y or n)?");
      key("y");
    }
    RunTourHelp();
    return;
  }
  if (desktop == CDesktopTest::TourBasics) {
    RunTourBasics();
    return;
  }
  if (desktop == CDesktopTest::TourLinks) {
    RunTourLinks();
    return;
  }
  if (desktop == CDesktopTest::DocWidgetContent) {
    RunDocWidgetContent();
    return;
  }
  if (desktop == CDesktopTest::DocWidgetControls) {
    RunDocWidgetControls();
    return;
  }
  if (desktop == CDesktopTest::SpriteResourceActions) {
    RunSpriteResourceActions();
    return;
  }
  if (stock != CStockStartup::None) {
    wait_text_pair("the live CD without installing.", "Install onto hard drive (y or n)?");
    snapshot("install-prompt");
    if (stock == CStockStartup::Install) {
      key("y");
      wait_text("machine? (y or n)?");
      wait_text("Installing TempleOS");
      snapshot("install-wizard");
      key("n");
      wait_text("Continue Install Wizard (y or n)?");
      key("n");
      wait_text("Take Tour(y or n)?");
      key("n");
      wait_text("Take Tour(y or n)? NO");
      std::cout << "Opened and declined the original installer wizard\n";
      return;
    }
    key("n");
    wait_text("Take Tour(y or n)?");
    snapshot("take-tour");
    if (stock == CStockStartup::Decline) {
      key("n");
      wait_text_pair("Install onto hard drive (y or n)? NO", "Take Tour(y or n)? NO");
      wait_text("T:/Home>");
      snapshot("live-prompt");
      std::cout << "Declined installation and tour on the stock Once script\n";
      key("f1");
      wait_text("Keyboard Ctrls");
      snapshot("help-index");
      key("shift-f1");
      wait_text("Owner/President:");
      snapshot("about");
      key("shift-esc");
      wait_text("Keyboard Ctrls");
      key("shift-esc");
      wait_text("T:/Home>");
      cmd(R"(WinMax;DocClear(,1);"Tip window %d\n",Fs->win_right;)");
      wait_text_at_column("Tip window 78",1,"The tip terminal did not maximize");
      cmd("Seed(12345);TipOfDay;");
      wait_text("* Use <CTRL-ALT-f> to toggle between Std Font and Cyrillic Font.");
      snapshot("tip-of-day");
      std::cout << "Displayed the seeded tip from the original Tips.DD\n";
      enter_setup(R"("TRTASK %X %X %X\n",Fs,&sys_focus_task,&Fs->popup_task;)");
      const auto tasks = addresses("TRTASK ", {sizeof(CTask), 8, 8});
      cmd(R"(ExeFile2("::/InputTrainingProbe.HC");0;)");
      training_input(tasks);
      snapshot("training-input");
      std::cout << "Training result FF\n";
      cmd(R"(ExeFile2("::/FileEditorProbe.HC");0;)");
      file_editor();
      snapshot("file-editor");
      std::cout << "File editor 1FF\n";
    } else {
      key("y");
      RunTourHelp();
      cmd("AutoComplete(0);0;");
      wait([&](const Cells &cells) {
        return visible(cells).find("AutoComplete is in StandBy") == std::string::npos;
      }, "AutoComplete task stayed visible after shutdown");
      cmd("AutoComplete(1);0;");
      wait_text("AutoComplete is in StandBy");
      snapshot("autocomplete-restarted");
      std::cout << "AutoComplete displayed Ctrl-Alt descriptions and restarted\n";
      cmd(R"(ACInit("::/ACIndex.TXT*");)");
      wait_text("ACIndex.TXT.Z");
      type("AcIndex");
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        return screen.find("Word:AcIndex") != std::string::npos &&
               screen.find("F01 AcIndexGamma") != std::string::npos &&
               screen.find("F02 AcIndexBeta") != std::string::npos &&
               screen.find("F03 AcIndexAlpha") != std::string::npos &&
               screen.find("acIndexWrong") == std::string::npos;
      }, "Missing frequency-ordered completion for the active prefix");
      snapshot("autocomplete-words");
      key("ctrl-f1");
      wait_text("T:/Home>AcIndexGamma");
      key("shift-esc");
      wait_text("AutoComplete is in StandBy");
      std::cout << "AutoComplete ranked and inserted a completion from compressed text\n";
      cmd("WinMax;");
      cmd(R"(ExeFile2("::/DictionaryProbe.HC");0;)");
      wait_text("Dictionary probe 3F");
      dictionary_keys();
      std::cout << "Dictionary probe 3F and keyboard actions passed\n";
      pane_links();
    }
    return;
  }
  if (!startup_output.empty()) {
    auto screen = visible(wait_text(startup_output));
    Check(screen.find(startup_output) == screen.rfind(startup_output),
          "Startup command ran in multiple terminals");
    snapshot("once-startup");
    std::cout << startup_output << '\n';
  }
  if (desktop == CDesktopTest::PersonalMenu) {
    cmd(R"hc(WinMax;AutoComplete(0);DocClear(,1);"PMMS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)hc");
    const auto mouse = addresses("PMMS ", {16, 1, 1});
    constexpr std::string_view menu_text = "Copy this file to your /Home";
    key("ctrl-m");
    wait_text(menu_text);
    wait_text("Titanium Diamond");
    snapshot("personal-menu-key");
    key("shift-esc");
    const auto home = visible(wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find(menu_text) == std::string::npos &&
             text.find("T:/Home>") != std::string::npos &&
             text.find(" MENU") != std::string::npos;
    }, "Personal Menu did not return to the caller"));
    Check(home.find("Bin Not Found") == std::string::npos,
          "The Personal Menu is missing embedded sprite data");
    const auto menu = home.find(" MENU");
    click_cell(menu + 1, mouse);
    const auto menu_screen = visible(wait_text("Cd;Dir;"));
    snapshot("personal-menu-title");
    const auto macro = menu_screen.find("Cd;Dir;");
    click_cell(macro + 2, mouse);
    wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find(menu_text) == std::string::npos &&
             text.find("Directory of T:/Home") != std::string::npos &&
             text.find("T:/Home>") != std::string::npos;
    }, "The Personal Menu directory macro did not return to the prompt");
    snapshot("personal-menu-macro");
    key("ctrl-shift-m");
    wait_text("Place your notes or TODO here.");
    snapshot("personal-notes");
    key("shift-esc");
    wait_text("T:/Home>");
    std::cout << "Opened Personal Menu by key and title, ran its directory macro, then opened Personal Notes\n";
    return;
  }
  cmd("WinMax;AutoComplete(0);DocClear(,1);");
  if (desktop == CDesktopTest::DocRunKey) {
    RunDocRunKey();
    return;
  }
  if (desktop == CDesktopTest::FileManager) {
    RunFileManager();
    return;
  }
  if (desktop == CDesktopTest::RebootCall) {
    enter_setup("Reboot;");
    return;
  }
  if (desktop == CDesktopTest::RebootKey) {
    key("ctrl-alt-shift-delete");
    enter_setup(R"("Shifted Delete returned\n";)");
    wait_text("Shifted Delete returned ");
    key("ctrl-alt-delete");
    return;
  }
  if (desktop == CDesktopTest::RebootPrompt) {
    enter_setup(R"("Terminal returned\n";)");
    wait_text("Terminal returned ");
    snapshot("reboot-terminal");
    return;
  }
  if (desktop == CDesktopTest::UserTerminal) {
    enter_setup("CTask *ut;");
    enter_setup(R"("UTADDR %X %X %X\n",&sys_focus_task,&ut,Fs;)");
    const auto addr = addresses("UTADDR ");
    auto focus = [&] { return ReadPhysical<1>(vm, addr[0])[0]; };
    auto at_prompt = [&](uint64_t task) {
      constexpr uint32_t ready = TASKF_IDLE | TASKF_CMD_LINE_PMT;
      return in_memory(task, sizeof(CTask)) &&
          (ReadPhysical<1>(vm, task + offsetof(CTask, task_flags), 'w')[0] & ready) == ready;
    };
    key("ret");
    key("shift-slash");
    key("ret");
    wait_text("Keyboard Ctrls");
    snapshot("question-help");
    key("esc");
    wait([&](const Cells &cells) {
      return visible(cells).find("Keyboard Ctrls") == std::string::npos &&
             focus() == addr[2] && at_prompt(addr[2]);
    }, "The terminal did not regain focus at the prompt after closing Help");
    std::cout << "A bare question mark opened Help after an empty command line\n";

    cmd(R"(Free(GetStr("First cursor line\nSecond cursor line\n"));)");
    wait_text("Second cursor line ");
    key("up");
    key("up");
    type("x");
    // TempleOS can land on the first text line or on the earlier timing line.
    const std::regex earlier_line(R"(xFirst cursor line|[0-9]+\.[0-9]{6}xs)");
    wait([&](const Cells &cells) {
      return std::regex_search(visible(cells),earlier_line);
    }, "Up Arrow did not move the cursor into the earlier terminal output");
    key("end");
    key("ret");
    std::cout<<"Up Arrow moved through earlier terminal lines\n";

    enter_setup("F64 w0=winmgr.ideal_refresh_tS;");
    enter_setup(R"("WM deadline %d\n",winmgr.ideal_refresh_tS>w0&&w0>0;)");
    wait_text("WM deadline 1");
    std::cout<<"Window manager advanced its elapsed-time refresh deadline\n";

    enter_setup("CDoc *utdoc=DocNew;");
    enter_setup(R"(DocPrint(utdoc,"Fs->last_cc->coc.coc_head.next!=NULL;");)");
    enter_setup("I64 utd=ExeDoc(utdoc);");
    enter_setup(R"(I64 uta=Adam("Fs->last_cc->coc.coc_head.next!=NULL;");)");
    enter_setup(R"("UTCOC %d %d %d\n",utd,uta,Fs->last_cc->coc.coc_head.next!=NULL;)");
    wait_text("UTCOC 1 1 1");
    std::cout<<"DolDoc, Adam and the prompt used the compiler's instruction queue\n";

    auto new_terminal = [&](uint64_t old) {
      uint64_t task = 0;
      wait([&](const Cells &) {
        task = focus();
        return task != old && at_prompt(task);
      }, "The new user task did not reach its command prompt");
      return task;
    };
    auto check_input = [&](uint64_t task) {
      std::ostringstream label;
      label << "UTFS " << std::uppercase << std::hex << task << ' ';
      enter_setup(R"("UTFS %X\n",Fs;)");
      wait_text(label.str());
    };

    enter_setup(R"hc(ut=User("\"Initial %%%%d %d\\n\",41;\n",7);)hc");
    const auto initial = new_terminal(addr[2]);
    wait([&](const Cells &) { return ReadPhysical<1>(vm, addr[1])[0] == initial; },
         "User did not return the new task pointer");
    wait_text("Initial 41 7 ");
    check_input(initial);

    enter_setup("User;");
    const auto plain = new_terminal(initial);
    check_input(plain);

    key("ctrl-alt-t");
    const auto hotkey = new_terminal(plain);
    check_input(hotkey);

    key("ctrl-alt-esc");
    const auto alias = new_terminal(hotkey);
    check_input(alias);

    enter_setup(R"hc(Adam("U0 UTShow(){LBts(&Fs->display_flags,0);WinToTop;}");)hc");
    enter_setup(R"hc(Adam("U0 UserStartUp(){DocTermNew;UTShow;\"UTHOOK\\n\";}");)hc");
    enter_setup("User;");
    const auto custom = new_terminal(alias);
    wait_text("UTHOOK ");
    check_input(custom);
    enter_setup(R"(if (DocLock(DocPut)) throw('TLock',TRUE);)");
    wait_text("Except:TLock");
    wait([&](const Cells &) {
      const auto doc = ReadPhysical<1>(vm, custom + offsetof(CTask, put_doc))[0];
      return in_memory(doc, sizeof(CDoc)) &&
             ReadPhysical<1>(vm, doc + offsetof(CDoc, owning_task))[0] != custom;
    }, "The exception left the terminal document locked");
    enter_setup(R"("Terminal recovered\n";)");
    wait_text("Terminal recovered ");
    enter_setup("I64 usvc=0;");
    enter_setup("U0 SrvStartUp(){DocTermNew;UTShow;usvc=7;}");
    enter_setup(R"(I64 ures=PopUpPrint("6*7;");"Servant %d\n",ures;)");
    wait_text("Servant 42");
    wait([&](const Cells &) {
      return focus()==custom && at_prompt(custom);
    }, "The servant did not return keyboard focus to the user prompt");
    enter_setup(R"("USVC %d %d\n",usvc,ures;)");
    wait_text("USVC 7 42");
    snapshot("user-terminal");
    std::cout << "User and servant tasks ran their inherited startup hooks\n";
    return;
  }
  if (desktop == CDesktopTest::MouseGrid) {
    enter_setup("GridInit;ms_grid.x=11.5;ms_grid.y=13.5;");
    enter_setup("ms_grid.x_offset=3.25;ms_grid.y_offset=4.75;");
    enter_setup(R"("MGADDR %X %X %X\n",&ms.pos.x,&ms.lb,&ms_grid;)");
    const auto mouse = addresses("MGADDR ", {16, 1, 80});
    enter_setup(R"("MGHARD %X %X %X\n",&ms_hard.prescale.x,text.font,&ms.pos.x;)");
    const auto metrics = addresses("MGHARD ", {24, 2048, 16});
    const auto hard = metrics[0];
    auto grid = [&] { return ReadPhysical<10>(vm, mouse[2]); };
    const auto initial = grid();
    constexpr std::string_view coordinates = "Show Coordinates";
    auto open_grid = [&] {
      key("ctrl-alt-g");
      wait([&](const Cells &cells) {
        const auto menu = visible(cells);
        return menu.find(coordinates) != std::string::npos &&
               menu.find("Snap Grid") != std::string::npos &&
               menu.find("X Spacing:11.500") != std::string::npos &&
               menu.find("Z Speed") != std::string::npos;
      }, "The mouse grid form is missing fields");
    };
    auto check_box = [&](std::string_view label) {
      key("spc");
      wait_text("[X] " + std::string(label));
    };
    auto close_grid = [&](const char *chord) {
      key(chord);
      wait([&](const Cells &cells) {
        return visible(cells).find(coordinates) == std::string::npos;
      }, "The mouse grid form did not close");
    };
    open_grid();
    snapshot("mouse-grid-form");
    key("tab");
    check_box("Show Grid");
    close_grid("shift-esc");
    wait([&](const Cells &) { return grid() == initial; },
         "Cancel did not restore the mouse grid");

    open_grid();
    check_box("Snap Grid");
    key("tab");
    check_box("Show Grid");
    key("tab");
    check_box(coordinates);
    for (unsigned field = 0; field < 7; ++field)
      key("tab");
    key("right");
    key("2");
    wait_text("X Speed  : 2.000");
    const auto before = ReadPhysical<3>(vm, hard);
    close_grid("esc");
    wait([&](const Cells &) {
      const auto current = grid();
      return (current[0] & 0xFFFFFF) == 0x010101 &&
             current[7] == std::bit_cast<uint64_t>(2.0);
    }, "The mouse grid form did not retain its accepted settings");
    const auto scaled_x = uint64_t(int64_t(before[0]) / 2);
    wait([&](const Cells &) {
      return ReadPhysical<3>(vm, hard) ==
          std::array<uint64_t, 3>{scaled_x, before[1], before[2]};
    }, "Applying the new grid speed did not rescale the mouse");
    enter_setup("MsSet(119,121,0,0,0);");
    wait([&](const Cells &) {
      return ReadPhysical<2>(vm, mouse[0]) == std::array<uint64_t, 2>{118, 112};
    }, "The mouse did not snap to the fractional grid");
    constexpr std::string_view position = "(118,112)";
    std::array<uint64_t, position.size()> glyphs{};
    for (size_t i = 0; i < glyphs.size(); ++i)
      glyphs[i] = ReadPhysical<1>(vm, metrics[1] + uint8_t(position[i]) * 8)[0];
    wait([&](const Cells &) {
      snapshot("mouse-grid-overlay");
      const auto rgb = ReadVGA(dir / "mouse-grid-overlay.ppm");
      auto black = [&](size_t x, size_t y) {
        const auto *p = &rgb[(y * 640 + x) * 3];
        return !(p[0] || p[1] || p[2]);
      };
      if (!black(578, 440) || black(579, 440) ||
          !black(614, 274) || black(614, 275))
        return false;
      // Omit the grid lines that cross the coordinate text.
      constexpr std::array<size_t, 6> vertical{566, 578, 589, 601, 612, 624};
      for (size_t i = 0; i < glyphs.size(); ++i)
        for (size_t row = 0; row < 7; ++row)
          for (size_t col = 0; col < 8; ++col) {
            const auto x = 560 + i * 8 + col;
            if (std::find(vertical.begin(), vertical.end(), x) == vertical.end() &&
                black(x, 24 + row) != bool(glyphs[i] & (1ULL << (row * 8 + col))))
              return false;
          }
      return true;
    }, "The grid and coordinate text did not reach the expected VGA pixels");

    enter_setup("ms_grid.x_speed=2.0;ms_grid.y_speed=3.0;ms_grid.z_speed=4.0;");
    wait([&](const Cells &) {
      const auto current = grid();
      return current[7] == std::bit_cast<uint64_t>(2.0) &&
             current[8] == std::bit_cast<uint64_t>(3.0) &&
             current[9] == std::bit_cast<uint64_t>(4.0);
    }, "The mouse grid speed setup did not run");
    const auto old_motion = ReadPhysical<3>(vm, hard);
    key("ctrl-alt-shift-g");
    const auto eight = std::bit_cast<uint64_t>(8.0);
    const auto one = std::bit_cast<uint64_t>(1.0);
    const std::array<uint64_t, 9> defaults{eight, eight, eight, 0, 0, 0,
                                          one, one, one};
    wait([&](const Cells &) {
      const auto current = grid();
      return !(current[0] & 0xFFFFFF) &&
          std::equal(current.begin() + 1, current.end(), defaults.begin());
    }, "Ctrl-Alt-Shift-G did not restore the default grid");
    const std::array<uint64_t, 3> expected{
        old_motion[0] * 2, old_motion[1] * 3, old_motion[2] * 4};
    wait([&](const Cells &) { return ReadPhysical<3>(vm, hard) == expected; },
         "Reset did not preserve the mouse position across speed changes");
    snapshot("mouse-grid-reset");
    std::cout << "The mouse grid form applied and cancelled settings, rendered the grid and reset the mouse\n";
    return;
  }
  if (desktop == CDesktopTest::ExtendedASCII) {
    enter_setup("I64 ae[3];ae[0]=0;");
    enter_setup("U0 ExPick(I64 a,I64 m){if(a==0x9A){ae[0]=ae[0]+1;ae[ae[0]]=m;}}");
    enter_setup("U0 ExWait(){I64 a,b,m;while(ae[0]<2){m=GetMsg(&a,&b,12);ExPick(a,m);}}");
    enter_setup(R"("AEADDR %X %X %X\n",&ms.pos.x,&ms.lb,ae;)");
    const auto mouse = addresses("AEADDR ", {16, 1, 24});
    enter_setup(R"(ExWait;"ASCII events %d %d\n",ae[1],ae[2];)");
    key("ctrl-alt-a");
    constexpr std::string_view anchor = "PQRSTUVWXYZ";
    size_t x = 0, top = 0;
    // The text layer can expose row five before the last row is drawn.
    const auto cells = wait([&](const Cells &frame) {
      const auto screen = visible(frame);
      const auto offset = screen.find(anchor);
      if (offset == std::string::npos ||
          screen.find("Sel Char and Press <ESC>") == std::string::npos)
        return false;
      x = offset % 81;
      const auto y = offset / 81;
      Check(x + 16 <= 80 && y >= 5 && y + 10 < 60,
            "The character chooser grid is outside the screen");
      top = y - 5;
      return uint8_t(frame[(top + 15) * 80 + x + 15]) == 0xFF;
    }, "The character chooser did not draw through character 0xFF");
    for (unsigned i = 0; i < 256; ++i) {
      const auto expected = i < CH_SHIFT_SPACE || i == 0x7F ? ' ' : i;
      Check(uint8_t(cells[(top + i / 16) * 80 + x + i % 16]) == expected,
            "The character chooser grid has the wrong character");
    }
    constexpr unsigned selected = 0x9A;
    const auto column = x + selected % 16, line = top + selected / 16;
    wait([&](const Cells &) {
      snapshot("extended-ascii-menu");
      const auto rgb = ReadVGA(dir / "extended-ascii-menu.ppm");
      for (unsigned dy = 0; dy < 8; ++dy)
        for (unsigned dx = 0; dx < 8; ++dx) {
          const auto *p = &rgb[((line * 8 + dy) * 640 + column * 8 + dx) * 3];
          if (p[0] == 0x57 && p[1] == 0x57 && p[2] == 0xFF)
            return true;
        }
      return false;
    }, "The extended ASCII glyphs did not reach the VGA frame");
    click_cell(line * 81 + column, mouse);
    if (visible(capture()).find("Sel Char and Press <ESC>") != std::string::npos)
      key("esc");
    wait_text("ASCII events 2 3 ");
    Check(ReadPhysical<3>(vm, mouse[2]) == std::array<uint64_t, 3>{2, 2, 3},
          "The character chooser did not post key down and up to the original task");
    snapshot("extended-ascii-delivery");
    std::cout << "Ctrl-Alt-A displayed all 256 cells and posted the selected 0x9A key\n";
    return;
  }
  if (desktop == CDesktopTest::KeyboardCallbacks) {
    enter_setup("I64 kc[4];CTask *kt[2];");
    enter_setup("kt[0]=0;kt[1]=0;");
    enter_setup("U0 KB(){kt[0]=Fs;kc[0]=GetRFlags;kc[1]=cnts.jiffies;}");
    enter_setup("U0 KE(){kc[2]=cnts.jiffies;kt[1]=Fs;}");
    enter_setup("U0 KQ(I64 s){kc[3]=s;KB;Sleep(220);KE;}");
    enter_setup(R"(CtrlAltCBSet('Q',&KQ,"Cmd /Q");)");
    enter_setup(R"("KCADDR %X %X %X\n",kc,kt,&sys_winmgr_task;)");
    const auto addr = addresses("KCADDR ", {32, 16, 8});
    const auto manager = ReadPhysical<1>(vm, addr[2])[0];
    Check(in_memory(manager, 1), "Invalid window manager task");
    key("ctrl-alt-q");
    std::array<uint64_t, 2> tasks{};
    for (unsigned attempt = 0; attempt < 180; ++attempt) {
      tasks = ReadPhysical<2>(vm, addr[1]);
      if (tasks[1])
        break;
      std::this_thread::sleep_for(30ms);
    }
    Check(tasks[0] == manager && tasks[1] == manager,
          "Keyboard callback did not run and resume in the window manager");
    const auto state = ReadPhysical<4>(vm, addr[0]);
    Check(state[0] & 0x200, "Keyboard callback ran with interrupts masked");
    Check(state[2] >= state[1] + 220, "Keyboard callback resumed before its sleep expired");
    Check(state[3], "Keyboard callback received no scan code");
    enter_setup(R"("Callback complete %d\n",kt[1]==sys_winmgr_task;)");
    wait_text("Callback complete 1 ");
    snapshot("keyboard-callback");
    std::cout << "Ctrl-Alt callback slept and resumed in the window manager\n";
    return;
  }
  if (desktop == CDesktopTest::TaskShortcuts) {
    enter_setup("CTask *kt[3];");
    enter_setup("U0 KSHold(U8*d){while(1) Sleep(90+(d==0));}");
    enter_setup(R"(kt[0]=Spawn(&KSHold,0,"Key A");)");
    enter_setup(R"(kt[1]=Spawn(&KSHold,0,"Key B");)");
    enter_setup(R"(kt[2]=Spawn(&KSHold,0,"Key C");)");
    enter_setup("kt[0]->win_inhibit=0;kt[1]->win_inhibit=1;");
    enter_setup("kt[2]->win_inhibit=0;");
    enter_setup(R"("KSADDR %X %X %X\n",&sys_focus_task,kt,&sys_winmgr_task;)");
    const auto addr = addresses("KSADDR ", {8, 24, 8});
    const auto tasks = ReadPhysical<3>(vm, addr[1]);
    const auto manager = ReadPhysical<1>(vm, addr[2])[0];
    auto field = [&](uint64_t task, size_t offset, char width = 'g') {
      Check(in_memory(task, sizeof(CTask)), "Invalid task address in scheduler");
      return ReadPhysical<1>(vm, task + offset, width)[0];
    };
    auto focus = [&] { return ReadPhysical<1>(vm, addr[0])[0]; };
    auto next_focus = [&](uint64_t start) {
      auto task = start;
      for (unsigned i = 0; i < 100; ++i) {
        task = field(task, offsetof(CTask, next_task));
        if (!(field(task, offsetof(CTask, win_inhibit), 'w') & WIF_SELF_FOCUS))
          return task;
        if (task == start)
          break;
      }
      throw std::runtime_error("No eligible task in scheduler list");
    };
    auto wait_task = [&](auto check, const char *error) {
      for (unsigned i = 0; i < 180; ++i) {
        if (check())
          return;
        std::this_thread::sleep_for(30ms);
      }
      capture();
      snapshot("task-shortcuts-timeout");
      throw std::runtime_error(error);
    };

    Check(field(tasks[0], offsetof(CTask, next_task)) == tasks[1] &&
          field(tasks[1], offsetof(CTask, next_task)) == tasks[2] &&
          (field(tasks[1], offsetof(CTask, win_inhibit), 'w') & WIF_SELF_FOCUS),
          "The probe tasks are in the wrong order");
    enter_setup("sys_focus_task=kt[0];");
    wait_task([&] { return focus() == tasks[0]; }, "Could not focus the first probe task");
    key("ctrl-alt-n");
    wait_task([&] { return focus() == tasks[2]; }, "Ctrl-Alt-N did not skip the self-focus task");
    Check(field(manager, offsetof(CTask, last_task)) == tasks[2],
          "Ctrl-Alt-N did not raise the selected task");
    capture();
    snapshot("task-shortcuts-focus");

    const auto after_kill = next_focus(tasks[2]);
    Check(after_kill != tasks[2], "The focused task has no eligible successor");
    key("ctrl-alt-x");
    wait_task([&] {
      return focus() == after_kill &&
          field(tasks[2], offsetof(CTask, task_signature), 'w') != TASK_SIGNATURE_VAL;
    }, "Ctrl-Alt-X did not refocus and end the selected task");
    Check(field(tasks[0], offsetof(CTask, task_signature), 'w') == TASK_SIGNATURE_VAL &&
          field(tasks[1], offsetof(CTask, task_signature), 'w') == TASK_SIGNATURE_VAL,
          "Ctrl-Alt-X ended another task");

    const auto after_tab = next_focus(after_kill);
    Check(after_tab != after_kill, "The test has no task to select with Ctrl-Alt-Tab");
    key("ctrl-alt-tab");
    wait_task([&] { return focus() == after_tab; }, "Ctrl-Alt-Tab did not advance focus");
    capture();
    snapshot("task-shortcuts-tab");
    std::cout << "Ctrl-Alt-N and Tab changed focus; Ctrl-Alt-X ended the focused task\n";
    return;
  }
  if (desktop == CDesktopTest::Debugger ||
      desktop == CDesktopTest::UnhandledException ||
      desktop == CDesktopTest::KeyboardShortcuts) {
    RunDebuggerSession();
    return;
  }
  if (desktop == CDesktopTest::MenuDiagnostic || compiler_probe ||
      desktop == CDesktopTest::AOTDataHeapInvalid ||
      desktop == CDesktopTest::ExternImportOptionJIT)
    cmd("I64 dsz;U8 *dout;");
  if (compiler_probe ||
      (!reference && (extern_import || desktop == CDesktopTest::AOTDataHeap ||
                      desktop == CDesktopTest::AOTDataHeapInvalid ||
                      desktop == CDesktopTest::AOTHeapStaticInit ||
                      desktop == CDesktopTest::ArrayCast ||
                      desktop == CDesktopTest::MixedChain ||
                      desktop == CDesktopTest::TopStatements))) {
    cmd("CBlkDev *db=BlkDevNextFreeSlot('A',BDT_RAM);");
    cmd("db->max_blk=131071;");
    cmd(R"("DB %X\n",BlkDevAdd(db,I64_MIN,FALSE,TRUE);)");
    wait_text("DB 1");
    cmd(R"(Cd("A:/");)");
    wait_text("A:/>");
  }
  if (desktop == CDesktopTest::CompilerCmpDiagnostic) {
    cmd(R"(U8 *ci="public I64i CmpStaleExport;\nCmpStaleExport=UnboundCmpName;\n";)");
    cmd(R"(FileWrite("Partial.HC",ci,StrLen(ci));)");
    cmd(R"("DI %X\n",Cmp("Partial.HC",,"Bad.BIN");)");
    // The diagnostic can scroll the short return value off the left edge.
    wait_text("Warns:0 Code:0 Size:0");
    const auto rejected = save_diagnostic("compiler-partial.bin", true);
    Check(rejected.find("DI 2\n") != std::string::npos &&
              rejected.find(R"(Invalid lval at "UnboundCmpName")") != std::string::npos &&
              rejected.find("FL:A:/Partial.HC,2") != std::string::npos &&
              rejected.find("Errs:2 Warns:0 Code:0 Size:0") != std::string::npos,
          "Failed partial Cmp reported the wrong error, source, or output size");
    std::cout << "HolyC Cmp reported the late error without publishing output\n";
    return;
  }
  if (desktop == CDesktopTest::CompilerDiagnostic) {
    CheckPromptCompiler();
    cmd("DocClear(,1);");
    cmd(R"(U8 *bad="I64 Broke(){return 4+; } // bad expression\n";)");
    cmd(R"("DW %X\n",FileWrite("Bad.HC",bad,StrLen(bad));)");
    wait_text("DW ");
    // A long error link can scroll the first few columns out of view.
    cmd(R"("        DF %X\n",ExeFile("Bad.HC");)");
    wait_text("DF 0");
    cmd(R"(ExeFile2("Bad.HC");)");
    // The links can scroll the prompt off the left edge. Check the
    // exception and the next prompt in the saved document.
    wait_text(":Compiler:&LexExcept+");
    cmd(R"(U8 *bo="4+; // bad AOT expression\n";)");
    cmd(R"(FileWrite("BadAot.PRJ",bo,StrLen(bo));)");
    // Long diagnostics can scroll the left edge of the terminal out of view.
    cmd(R"("        DA %X\n",Cmp("BadAot.PRJ",,"Bad.BIN");)");
    wait_text("DA 2");
    cmd(R"("        DR %X %X\n",FileFind("Bad.BIN")==0,6*7;)");
    wait_text("DR 1 2A");
    const auto doc = save_diagnostic("compiler-file.bin");
    Check(doc.find("DF 0\n") != std::string::npos,
          "ExeFile did not return zero after the parse error");
    CheckCompilerCallers(doc,{"&LexExcept","PrsExpression","PrsStmt","PrsStmt","PrsFun",
                              "PrsGlblVarLst"},"A:/>$PT$U8 *bo=");
    size_t next = 0;
    auto report = [&](std::string_view diagnostic, std::string_view link,
                      std::string_view line) {
      const auto message = doc.find(diagnostic, next);
      const auto file = doc.find(link, message);
      const auto source = doc.find(line, file);
      Check(message != std::string::npos && file != std::string::npos &&
                source != std::string::npos && file < doc.find('\n', message) &&
                source < doc.find('\n', file),
            "Missing compiler diagnostic token, link, or source line");
      next = source + 1;
    };
    constexpr std::string_view missing = R"(Missing expression at ";")";
    constexpr std::string_view parse = R"(Compiler Parse Error at ";")";
    constexpr std::string_view jit = "FL:A:/Bad.HC,1",
                               jit_line = "I64 Broke(){return 4+; } // bad expression";
    for (unsigned i = 0; i < 2; i++) {
      report(missing, jit, jit_line);
      report(parse, jit, jit_line);
    }
    constexpr std::string_view aot = "FL:A:/BadAot.PRJ,1",
                               aot_line = "4+; // bad AOT expression";
    report(missing, aot, aot_line);
    report(parse, aot, aot_line);
    report(R"(";" $LK,)", aot, aot_line);
    std::cout << "HolyC diagnostics matched the prompt, ExeFile, ExeFile2 and Cmp paths\n";
    return;
  }
  if (desktop == CDesktopTest::MenuDiagnostic) {
    cmd("CBlkDev *mdb=BlkDevNextFreeSlot('A',BDT_RAM);");
    cmd("mdb->max_blk=131071;");
    cmd(R"("MB %X\n",BlkDevAdd(mdb,I64_MIN,FALSE,TRUE);)");
    wait_text("MB 1");
    cmd(R"(Cd("A:/");)");
    wait_text("A:/>");
    cmd(R"(U8 *bad="Root {\nLeaf(1)\n} // End of menu\n";)");
    cmd(R"("MW %X\n",FileWrite("BadMenu.HC",bad,StrLen(bad));)");
    wait_text("MW ");
    cmd(R"(CMenu *oldm=MenuPush("Root {Leaf(1);}");)");
    cmd(R"hc(if(oldm)"MS %X\n",1;)hc");
    wait_text("MS 1");
    cmd(R"(MenuFilePush("BadMenu.HC");)");
    wait_compiler_exception("A:/>");
    cmd(R"("Menu intact %X\n",Fs->cur_menu==oldm;)");
    const auto terminal = visible(wait_text("Menu intact 1"));
    std::ofstream(dir / "menu-diagnostic-terminal.txt") << terminal;
    snapshot("menu-diagnostic");
    Check(terminal.find(R"(Missing ';' at"}")") != std::string::npos &&
              terminal.find("Except:Compiler") != std::string::npos,
          "Missing menu parser token or exception");
    const auto doc = save_diagnostic("menu-diagnostic-document.bin");
    const auto link = doc.find("FL:A:/BadMenu.HC,3");
    Check(link != std::string::npos &&
              doc.find("} // End of menu", link) != std::string::npos,
          "Missing menu parser source link or source line");
    cmd("MenuPop;");
    std::cout << "Malformed menu reported its source and preserved the menu stack\n";
    vm.ResetDeadline(120s);
    if (reference)
      upload("Linux/Fixtures/DocTermProbe.HC", true);
    else
      cmd(R"(ExeFile2("::/DocTermProbe.HC");0;)");
    wait_text("Terminal setup F");
    std::cout << "New terminals read both menus and DocEd ran its initial layout callbacks\n";
    return;
  }
  if (desktop == CDesktopTest::DictionaryGenerator ||
      desktop == CDesktopTest::DictionaryGeneratorHolyC) {
    vm.ResetDeadline(1200s);
    const bool holyc = reference || desktop == CDesktopTest::DictionaryGeneratorHolyC;
    cmd("CBlkDev *genbd=BlkDevNextFreeSlot('A',BDT_RAM);");
    auto wait_number = [&](std::string_view prefix, unsigned attempts) {
      const std::regex number("(^|\n) {0,4}" + std::string(prefix) +
                              " [1-9A-Fa-f][0-9A-Fa-f]*\\b");
      return wait([&](const Cells &cells) {
        return std::regex_search(visible(cells), number);
      }, "Missing dictionary generator transfer result", attempts);
    };
    cmd("genbd->max_blk=262143;");
    cmd(R"("GB %X\n",BlkDevAdd(genbd,I64_MIN,FALSE,TRUE);)");
    try {
      wait_number("GB", 1200);
      cmd(R"(Cd("A:/");)");
      wait_text("A:/>");
    } catch (...) {
      snapshot("ram-disk-terminal");
      throw;
    }
    if (reference) {
      cmd(R"("GM %X\n",ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);)");
      wait_number("GM", 1200);
    }
    // Let both directory names reach the screen before changing directories.
    enter_setup(R"(DirMk("Adam");DirMk("Adam/AutoComplete");)");
    wait_text("Make Directory:Adam/AutoComplete");
    enter_setup(R"(Cd("Adam/AutoComplete");)");
    wait_text("A:/Adam/AutoComplete>");
    cmd("I64 gn;U8 *gp;");
    cmd(R"(gp=FileRead("C:/DICTIONARY.DD",&gn);"GR %X\n",gn;)");
    wait_number("GR", 6000);
    cmd(R"("GW %X\n",FileWrite("DICTIONARY.DD",gp,gn);)");
    wait_number("GW", 6000);
    cmd("Free(gp);");
    if (holyc)
      cmd(R"(Copy("C:/ACDictGen.HC","ACDictGen.HC");)");
    cmd(holyc ? R"(ExeFile2("ACDictGen.HC");"DGG return %X\n",1;)"
              : R"(ACDictGen;"DGG return %X\n",1;)");
    const auto done = wait([&](const Cells &cells) {
      const auto screen = visible(cells);
      return screen.find("DGG return 1") != std::string::npos ||
             screen.find("Except:Compiler") != std::string::npos;
    }, "The dictionary generator did not finish", 28000);
    const auto terminal = visible(done);
    std::ofstream(dir / "generator-terminal.txt") << terminal;
    if (terminal.find("Word File Size:") == std::string::npos ||
        terminal.find("Word Count") == std::string::npos)
      throw std::runtime_error(
          "The dictionary generator returned without writing the files\n" + terminal);
    snapshot("dictionary-generator");
    struct CGeneratedFile {
      const char *name, *evidence, *marker;
    };
    constexpr CGeneratedFile files[]{
        {"DICTIONARY2.DD", "DICTIONARY2.DD", "GPP "},
        {"ACDefs.DATA", "ACDefs.DATA", "GDF "},
        {"ACWords.DATA.Z", "ACWords.DATA", "GWD "}};
    for (const auto &file : files) {
      cmd(std::string(R"(gp=FileRead(")") + file.name + R"(",&gn);")" +
          file.marker + R"(read %X\n",gn;)");
      wait_number(std::string(file.marker) + "read", 6000);
      cmd(std::string("\"") + file.marker + R"(%X %X %X\n",gp,&gn,&gp;)");
      const auto fields = addresses(file.marker, {1, 8, 8}, 6000);
      const auto size = ReadPhysical<1>(vm, fields[1])[0];
      Check(size && in_memory(fields[0], size), "Invalid generated dictionary file size");
      const auto output = dir / file.evidence;
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(fields[0]) + R"(,"size":)" +
                 std::to_string(size) + R"(,"filename":")" + output.string() + R"("}})");
      Check(fs::file_size(output) == size, "Incomplete generated dictionary file capture");
      cmd("Free(gp);");
      std::cout << file.evidence << " has " << size << " bytes\n";
    }
    return;
  }
  if (desktop == CDesktopTest::DictionaryInstall ||
      desktop == CDesktopTest::DictionaryWriteFailure) {
    const auto expected = FileRead("Adam/AutoComplete/ACDefs.DATA");
    const auto blocks = (expected.size() + 511) / 512;
    vm.ResetDeadline(420s);
    if (reference)
      cmd("ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);");
    cmd("Let2Drv('C',0)->drv_let;");
    wait_text("=67");
    cmd("Let2Drv('C',0)->bd->flags&=~BDF_READ_ONLY;");
    cmd(R"(Cd("C:/");)");
    wait_text("C:/>");
    // Spawn starts the dictionary worker on the home drive in both guests.
    cmd(R"(blkdev.home_dir=AStrNew("C:/");)");
    cmd(R"(U8 *dcz="/Adam/AutoComplete/ACDefs.DATA.Z";)");
    cmd(R"hc(if(FileFind(dcz))"DIC staged %X\n",1;)hc");
    wait_text("DIC staged 1");
    cmd(R"("ACP %X %X %X\n",&progress1,&progress1_max,progress1_desc;)");
    const auto progress = addresses("ACP ", {8, 8, 48});
    Check(progress[1] == progress[0] + 8,
          "The dictionary progress fields are not adjacent");
    constexpr char desc[] = "Uncompressing Dictionary";
    bool named = false, rendered = false;
    uint64_t written = 0, observed_max = 0;
    constexpr auto start=R"(ACInit;"DIC ready %X\n",acd.num_words;)";
    if (reference) type(start); else type_command(start);
    vm.Hmp("sendkey ret 35");
    const std::regex ready_count(R"((^|\n) {0,4}DIC ready [0-9a-fA-F]+\b)");
    const auto ready = wait(
        [&](const Cells &cells) {
          const auto counters = ReadPhysical<2>(vm, progress[0]);
          const auto val = counters[0], max = counters[1];
          observed_max = std::max(observed_max, max);
          if (max == blocks) {
            written = std::max(written, val);
            if (!named) {
              const auto label =
                  ReadPhysical<sizeof(desc)>(vm, progress[2], 'b');
              named = std::equal(label.begin(), label.end(), desc);
            }
            if (named && val >= blocks / 10 && !rendered) {
              snapshot("dictionary-install-progress");
              const auto rgb = ReadVGA(dir / "dictionary-install-progress.ppm");
              const auto *pixel = &rgb[(172 * 640 + 105) * 3];
              rendered = pixel[1] > 200 && pixel[0] < 150 && pixel[2] < 150;
            }
          }
          return std::regex_search(visible(cells), ready_count);
        },
        "The writable dictionary did not finish initialization", 10000);
    const bool write_failure = desktop == CDesktopTest::DictionaryWriteFailure;
    if (!write_failure &&
        visible(ready).find("DIC ready 1743D") == std::string::npos)
      throw std::runtime_error(
          "The installed dictionary did not load 95,293 words\n" +
          visible(ready));
    if (!named || !written || !rendered)
      throw std::runtime_error(
          "Did not observe the dictionary write progress (maximum " +
          std::to_string(observed_max) + ", value " + std::to_string(written) +
          ")");
    wait(
        [&](const Cells &) {
          return !ReadPhysical<1>(vm, progress[0])[0] &&
                 !ReadPhysical<1>(vm, progress[1])[0] &&
                 !ReadPhysical<1>(vm, progress[2], 'b')[0];
        },
        "The dictionary progress bar did not clear");
    if (write_failure) {
      cmd("AutoComplete(0);WinMax;");
      cmd(R"hc(U8 *du="/Adam/AutoComplete/ACDefs.DATA";)hc");
      cmd(R"hc("DIC kept %X %X\n",FileFind(dcz)>0,FileFind(du)==0;)hc");
      wait_text("DIC kept 1 1");
      return;
    }
    cmd("AutoComplete(0);WinMax;");
    cmd(R"hc(if(FileFind(dcz)==0)"DIC removed %X\n",1;)hc");
    wait_text("DIC removed 1");
    cmd(R"(I64 dsz;U8 *dict=FileRead("/Adam/AutoComplete/ACDefs.DATA",&dsz);"DIB %X %X %X\n",dict,&dsz,&progress1;)");
    const auto data = addresses("DIB ", {expected.size(), 8, 8}, 2200);
    Check(ReadPhysical<1>(vm, data[1])[0] == expected.size(),
          "The expanded definitions size differs");
    auto installed = dir / "installed-definitions.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(data[0]) + R"(,"size":)" +
               std::to_string(expected.size()) + R"(,"filename":")" +
               installed.string() + R"("}})");
    Check(FileRead(installed) == expected,
          "The expanded definitions bytes differ");
    std::cout
        << "Dictionary progress reached " << written << " of " << blocks
        << " blocks and cleared. Expanded definitions and word count matched\n";
    return;
  }
  if (desktop == CDesktopTest::DocGraphics) {
    RunDocGraphics();
    return;
  }
  if (desktop == CDesktopTest::DocHighlight) {
    RunDocHighlight();
    return;
  }
  if (desktop == CDesktopTest::DocClipboard) {
    RunDocClipboard();
    return;
  }
  if (desktop == CDesktopTest::RevFile) {
    RunRevFile();
    return;
  }
  if (desktop == CDesktopTest::DocBorderLabels) {
    RunDocBorderLabels();
    return;
  }
  if (desktop == CDesktopTest::DocBorderTitle) {
    RunDocBorderTitle();
    return;
  }
  if (desktop == CDesktopTest::TerminalFileMenu) {
    RunTerminalFileMenu();
    return;
  }
  if (desktop == CDesktopTest::DocUndo) {
    RunDocUndo();
    return;
  }
  if (desktop == CDesktopTest::DocFind) {
    RunDocFind();
    return;
  }
  if (desktop == CDesktopTest::FindWizard) {
    RunFindWizard();
    return;
  }
  if (desktop == CDesktopTest::DocRenumAsm) {
    RunDocRenumAsm();
    return;
  }
  if (desktop == CDesktopTest::FileDiff) {
    RunFileDiff();
    return;
  }
  if (desktop == CDesktopTest::DocMacro) {
    RunDocMacro();
    return;
  }
  if (desktop == CDesktopTest::HostDisc) {
    cmd("WinMax;I64 hvm=ins_reg.host_vm,hr=-1;0;");
    cmd(R"("HDM %X %X %X\n",&hr,&Fs->next_settings,&Fs->win_width;0;)");
    const auto vars=addresses("HDM ",{8,8,16});
    const auto settings=ReadPhysical<1>(vm,vars[1]);
    const auto window=ReadPhysical<2>(vm,vars[2]);
    const struct
    {
      int host;
      const char *image,*guide,*capture;
      bool confirm;
    } cases[]{
        {2,"guide.iso.C","When browsing, change the file mask","host-disc-vmware-compressed",false},
        {2,"plain.iso","Click CDROM Icon in bottom-right border","host-disc-vmware",false},
        {3,"qemu.iso","change ide1-cd0 qemu.iso","host-disc-qemu",true},
        {0,"disc.iso","Place the CDDVD disc.iso in the drive.","host-disc-default",false},
    };
    for (const auto &entry : cases) {
      vm.ResetDeadline(70s);
      cmd("hr=-1;ins_reg.host_vm="+std::to_string(entry.host)+
          ";hr=HostChgDsk(\""+entry.image+"\");0;");
      const auto title=std::string("Set to ")+entry.image;
      const auto screen=visible(wait([&](const Cells &cells) {
        const auto text=visible(cells);
        return text.find(title)!=std::string::npos &&
               text.find(entry.guide)!=std::string::npos &&
               text.find("PRESS A KEY")!=std::string::npos;
      },"The media dialog displayed the wrong instructions",500));
      if (std::string_view(entry.image)=="plain.iso")
        Check(screen.find("When browsing")==std::string::npos,
              "The ordinary ISO inherited the compressed-image instructions");
      snapshot(entry.capture);
      key(entry.confirm ? "spc" : "shift-esc");
      wait([&](const Cells &) {
        return ReadPhysical<1>(vm,vars[0])[0]==uint64_t(entry.confirm) &&
               ReadPhysical<1>(vm,vars[1])==settings &&
               ReadPhysical<2>(vm,vars[2])==window;
      },"The dialog did not return its selection and restore the window");
    }
    cmd("ins_reg.host_vm=hvm;0;");
    std::cout << "Media instructions, return values and window restoration matched\n";
    return;
  }
  if (desktop == CDesktopTest::Progress) {
    cmd(R"("PGM %X %X %X\n",&progress1,&sys_progresses[0].val,&progress1_max;)");
    const auto progress = addresses("PGM ");
    Check(progress[0] == progress[1] && progress[2] - progress[0] == 8,
          "Progress fields do not alias the CProgress record");
    cmd(R"(ExeFile2("::/Demo/Progress.HC");)");
    const char *phases[]{
        "With description.", "With description and elapsed time.",
        "With description, elapsed time and registry total time.",
        "No description."};
    const auto render = dir / "progress-current.ppm";
    for (size_t i = 0; i < std::size(phases); i++) {
      wait_text(phases[i]);
      Check(ReadPhysical<2>(vm, progress[0]) == std::array<uint64_t, 2>{},
            "The earlier progress bar did not reset");
      key("spc");
      bool filled = false;
      for (unsigned attempt = 0; attempt < 60; attempt++) {
        vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                   render.string() + R"("}})");
        const auto rgb = ReadVGA(render);
        auto green = [&](int x) {
          const auto *pixel = &rgb[(172 * 640 + x) * 3];
          return pixel[1] > 200 && pixel[0] < 150 && pixel[2] < 150;
        };
        if (green(105) && !green(520)) {
          filled = true;
          break;
        }
        std::this_thread::sleep_for(45ms);
      }
      Check(filled, "The Progress demo bar did not partially fill");
      fs::copy_file(render,
                    dir / ("progress-" + std::to_string(i + 1) + ".ppm"),
                    fs::copy_options::overwrite_existing);
      wait(
          [&](const Cells &) {
            return ReadPhysical<2>(vm, progress[0]) ==
                   std::array<uint64_t, 2>{};
          },
          "The Progress demo did not clear the bar", 330);
    }
    wait_text("Watch the progress on the wallpaper.");
    vm.ResetDeadline(300s);
    key("spc");
    uint64_t val = 0;
    wait(
        [&](const Cells &) {
          val = ReadPhysical<1>(vm, progress[0])[0];
          return val > 0 && val < 12000000;
        },
        "The Progress demo assembly loop did not update the shared counter");
    const auto first = val;
    for (unsigned i = 0; val && i < 1800; i++) {
      std::this_thread::sleep_for(150ms);
      val = ReadPhysical<1>(vm, progress[0])[0];
    }
    if (val)
      throw std::runtime_error(
          "The Progress demo assembly loop did not clear the counter (" +
          std::to_string(first) + " to " + std::to_string(val) + ")");
    std::cout << "Progress.HC drew and reset its four display phases and ran its assembly loop\n";
    return;
  }
  if (reference_dictionary) {
    cmd("CBlkDev *dictbd=BlkDevNextFreeSlot('A',BDT_RAM);");
    cmd("dictbd->max_blk=131071;BlkDevAdd(dictbd,I64_MIN,FALSE,TRUE);");
    cmd(R"(Cd("A:/");DirMk("Adam");DirMk("Adam/AutoComplete");DirMk("Home");)");
    cmd(R"(Copy("::/Adam/AutoComplete/ACDefs.DATA.Z","/Adam/AutoComplete/ACDefs.DATA");)");
    cmd(R"(Cd("/Home");)");
    wait([&](const Cells &cells) {
      return visible(cells).find(prompt) != std::string::npos;
    }, "The reference dictionary did not finish copying to the RAM drive", 2500);
    cmd(R"(blkdev.home_dir=AStrNew("A:/Home");)");
  }
  RunPrograms();
}

inline void CCharacterGraphicsTest::RunTourHelp()
{
  wait([&](const Cells &cells) {
    const auto menu = visible(cells);
    return menu.find("TempleOS Tours") != std::string::npos &&
           menu.find("Part  1: The help system") != std::string::npos &&
           menu.find("Part 12: Test Suite") != std::string::npos &&
           menu.find("Done") != std::string::npos;
  }, "The original tour menu is incomplete");
  snapshot("tour-menu");
  key("spc");
  wait_text("for the main help index.");
  key("x");
  wait_text("Press the <F1> key");
  key("spc");
  wait([&](const Cells &cells) {
    const auto screen = visible(cells);
    return screen.find("Press the <F1> key") == std::string::npos &&
           screen.find("for the main help index.") != std::string::npos;
  }, "The F1 training dialog did not close");
  key("f1");
  wait_text("Keyboard Ctrls");
  wait_text("to abort and exit.");
  snapshot("tour-help-index");
  key("shift-esc");
  constexpr const char *mods[]{"ctrl", "ctrl-shift", "alt", "alt-shift",
                                "ctrl-alt", "ctrl-alt-shift"};
  constexpr const char *names[]{"CTRL", "CTRL SHIFT", "ALT", "ALT SHIFT",
                                 "CTRL ALT", "CTRL ALT SHIFT"};
  for (size_t i = 0; i < std::size(mods); i++) {
    wait_text(std::string("hold the <") + names[i] + ">");
    if (i < 4) {
      vm.Hmp(std::string("sendkey ") + mods[i] + " 1400");
      std::this_thread::sleep_for(1575ms);
      continue;
    }
    // Wait for ACTask to finish the previous 256-key report. The tour
    // can advance to the next prompt while that report is still open.
    wait_text("AutoComplete is in StandBy",900);
    const bool shift=i==5;
    KeyboardEvents(vm,KeyboardEvent("ctrl",true)+","+KeyboardEvent("alt",true)+
                      (shift?","+KeyboardEvent("shift",true):""));
    const auto held_since = Clock::now();
    const auto description = i == 4 ? "CTRL ALT z         Cmd /Zoom In"
                                    : "CTRL ALT SHIFT z         Cmd /Zoom Out";
    // ACTask builds an entire key family synchronously before sampling
    // the modifiers again. Each of its 256 probes can force a refresh.
    wait([&](const Cells &cells) {
      const auto screen = visible(cells);
      return screen.find(description) != std::string::npos &&
             (i == 5 || screen.find("Cmd /Toggle Aux Font") != std::string::npos);
    }, "Missing held Ctrl-Alt command descriptions", 900);
    std::cout << names[i] << " descriptions appeared after "
              << std::chrono::duration<double>(Clock::now()-held_since).count()
              << " s\n";
    snapshot(i == 4 ? "autocomplete-ctrl-alt" : "autocomplete-ctrl-alt-shift");
    // Tour1.IN and AutoComplete sample the modifiers in separate tasks.
    // Allow a full hold interval after the descriptions have appeared.
    const auto release=Clock::now()+2s;
    if (reference) {
      std::this_thread::sleep_until(release);
    } else {
      const auto ticks=ReadBootExport(vm,"cnts")+offsetof(CCntsGlbls,jiffies);
      const auto start=ReadPhysical<1>(vm,ticks)[0];
      const auto limit=Clock::now()+10s;
      std::this_thread::sleep_until(release);
      while (ReadPhysical<1>(vm,ticks)[0]-start<JIFFY_FREQ*2) {
        Check(Clock::now()<limit,"Tour key hold stalled on the guest clock");
        std::this_thread::sleep_for(50ms);
      }
    }
    KeyboardEvents(vm,(shift?KeyboardEvent("shift",false)+",":"")+
                      KeyboardEvent("alt",false)+","+KeyboardEvent("ctrl",false));
  }
  wait_text("TempleOS Tours");
  snapshot("first-tour-complete");
  key("shift-esc");
  wait([&](const Cells &cells) {
    const auto screen = visible(cells);
    return screen.find("TempleOS Tours") == std::string::npos &&
           screen.find("Directory of T:/Home") != std::string::npos &&
           screen.find("T:/Home>") != std::string::npos;
  }, "The stock tour did not return to the home prompt");
  snapshot("tour-exit");
  std::cout << "Completed the first tour chapter and returned to the prompt\n";
}

inline void CCharacterGraphicsTest::RunTourBasics(bool hard_drive)
{
  const std::string home=hard_drive ? "D:/Home" : "T:/Home";
  if (reference) {
    cmd(R"(Cd("::/Misc/Tour");InFile("Tour");)");
  } else {
    if (hard_drive)
      wait_text("Tip of the Day");
    else {
      wait_text("Install onto hard drive (y or n)?");
      key("n");
    }
    wait_text("Take Tour(y or n)?");
    key("y");
  }
  wait_text("Part  2: The basics");
  key("down");
  key("spc");
  wait_text("remember the semicolon.");
  cmd("Dir;");
  wait_text("PersonalMenu.");
  key("ctrl-m");
  wait_text("Copy this file to your /Home");
  snapshot("tour-personal-menu");
  wait_text("Okay");
  key("spc");
  wait_text("nine times.");
  for (unsigned i = 0; i < 9; i++)
    key("down");
  wait_text("Keyboard commands are:");
  wait_text("Okay");
  key("spc");
  wait_text("Press <SPACE>.");
  key("spc");
  wait_text("The macro changed");
  wait_text("Okay");
  key("spc");
  wait_text("to toggle to plain text");
  key("ctrl-t");
  wait_text("toggle back");
  wait_text("$LK");
  snapshot("tour-plain-text");
  key("ctrl-t");
  wait_text("Part  2: The basics");
  snapshot("tour-basics-complete");
  key("shift-esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("TempleOS Tours") == std::string::npos &&
           text.find("Directory of "+home) != std::string::npos &&
           text.find(home+">") != std::string::npos;
  }, "The second tour chapter did not return to the home prompt");
  std::cout << "Completed the second tour chapter and returned to the prompt\n";
}

inline void CCharacterGraphicsTest::RunTourLinks()
{
  if (!reference) {
    wait_text("Install onto hard drive (y or n)?");
    key("n");
    wait_text("Take Tour(y or n)?");
    key("n");
    wait_text("Take Tour(y or n)? NO");
  }
  enter_setup("AutoComplete(0);");
  wait([](const Cells &cells) {
    return visible(cells).find("AutoComplete is in StandBy") == std::string::npos;
  }, "The AutoComplete pane hid the test's console output");
  enter_setup("WinMax;");
  enter_setup(R"("TF %X %X %X\n",&sys_focus_task,Fs,DocPut;)");
  const auto focus = addresses("TF ")[0];
  const auto read = [&](uint64_t address) {
    return in_memory(address, 8) ? ReadPhysical<1>(vm, address)[0] : 0;
  };
  const auto focused_doc = [&] { return read(read(focus) + offsetof(CTask, put_doc)); };
  const auto entry = [&] { return read(focused_doc() + offsetof(CDoc, cur_entry)); };
  const auto tag = [&] {
    const auto ptr = read(entry() + offsetof(CDocEntryBase, tag));
    std::string text;
    for (size_t i = 0; ptr && i < 32; i += 8) {
      auto value = read(ptr + i);
      for (unsigned byte = 0; byte < 8; byte++, value >>= 8) {
        if (!uint8_t(value))
          return text;
        text += char(value);
      }
    }
    return text;
  };
  const auto desc = [&] { return read(focused_doc() + offsetof(CDoc, desc)); };
  enter_setup(R"(Cd("::/Misc/Tour");)");
  wait_text("T:/Misc/Tour>");
  enter_setup(R"(InFile("Tour");)");
  constexpr std::string_view chapter = "Part  5: Choose filename, choose dir";
  wait_text(chapter);
  for (unsigned i = 0; i < 4; i++)
    key("down");
  key("spc");
  wait_text("filename chooser.");
  wait_text("Okay");
  key("spc");
  wait_text("Text Widgets Menu");
  snapshot("tour-text-widgets");
  constexpr std::string_view f4_prompt = "Press <F4> for the file chooser.";
  const auto before = visible(wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("Link Type Menu") != std::string::npos ||
           text.find(f4_prompt) != std::string::npos;
  }, "The Tour did not advance past the widget menu", 270));
  if (before.find("Link Type Menu") == std::string::npos) {
    if (tag() == "Text")
      key("up");
    Check(tag() == "Link", "The text widget menu did not select Link");
    key("spc");
  }
  wait_text("Link Type Menu");
  snapshot("tour-link-types");
  wait_text(f4_prompt);
  constexpr uint64_t menu = 0x756E654D, form = 0x6D726F46, file_man = 0x6E614D656C6946;
  if (desc() == menu) {
    // A scripted Space can arrive while the link menu is still opening.
    if (tag() == "To anchor in file")
      key("up");
    Check(tag() == "To file", "The link type menu did not select To file");
    key("spc");
  }
  wait([&](const Cells &) { return desc() == form; }, "The file link form did not take focus");
  if (tag().starts_with("Tag Text"))
    key("down");
  Check(tag().starts_with("File "), "The file link form did not select the filename field");
  key("f4");
  wait([&](const Cells &cells) {
    return desc() == file_man && visible(cells).find("Pick file and press <ESC>") != std::string::npos;
  }, "The F4 picker did not take focus");
  const auto walk = [&](std::string_view name, const char *direction) {
    unsigned stalled = 0;
    for (unsigned i = 0; i < 192 && stalled < 3; i++) {
      const auto text = tag();
      std::string_view label = text;
      if (label.starts_with("+] ") || label.starts_with("-] "))
        label.remove_prefix(3);
      if (label.starts_with(name))
        return true;
      const auto current = entry();
      key(direction);
      const auto deadline = Clock::now() + 300ms;
      while (entry() == current && Clock::now() < deadline)
        std::this_thread::sleep_for(20ms);
      stalled = entry() == current ? stalled + 1 : 0;
    }
    return false;
  };
  const auto select = [&](std::string_view name) {
    if (!walk(name, "down"))
      throw std::runtime_error("The F4 picker stopped at " + tag() + " while looking for " + std::string(name));
  };
  const auto expand = [&] {
    const auto current = entry();
    const auto flags = current + offsetof(CDocEntryBase, de_flags);
    if (read(flags) & DOCEF_CHECKED_COLLAPSED) {
      key("spc");
      wait([&](const Cells &) {
        return entry() == current && !(read(flags) & DOCEF_CHECKED_COLLAPSED);
      }, "The F4 picker did not expand its selected branch");
    }
  };
  if (!walk("T:/", "up"))
    select("T:/");
  expand();
  select("Misc");
  expand();
  select("Tour");
  expand();
  select("Tour.IN");
  wait_text("Tour.IN");
  snapshot("tour-link-picker");
  key("esc");
  std::string file;
  const std::regex filename(R"(File +:(T:/Misc/Tour/Tour[A-C0-9]*\.IN(\.Z)?))");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    std::smatch match;
    if (desc() != form || text.find("Pick file and press <ESC>") != std::string::npos ||
        !std::regex_search(text, match, filename))
      return false;
    file = match[1].str();
    return true;
  }, "The picker did not return a Tour source file to the link form");
  wait_text("exit the form.");
  key("esc");
  wait_text("to abort.");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("File          :") == std::string::npos &&
           text.find(file) != std::string::npos;
  }, "The accepted form did not insert the file link into the editor");
  snapshot("tour-file-link");
  key("shift-esc");
  wait_text("to pick directories.");
  wait_text("Okay");
  key("spc");
  wait_text(chapter);
  key("shift-esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("TempleOS Tours") == std::string::npos &&
           (text.find("T:/Home>") != std::string::npos ||
            text.find("T:/Misc/Tour>") != std::string::npos);
  }, "The fifth tour chapter did not return to a terminal");
  enter_setup(R"("Tour returned\n";)");
  wait_text("Tour returned ");
  std::cout << "Completed the fifth tour chapter and inserted its chosen file link\n";
}

inline void CCharacterGraphicsTest::StartDocWidgetTest()
{
  vm.ResetDeadline(180s);
  enter_setup("AutoComplete(0);");
  enter_setup("WinMax;");
  enter_setup("CDoc *wd;I64 dsz;U8 *dout;");
}

inline void CCharacterGraphicsTest::OpenDocWidget(unsigned row)
{
  enter_setup("wd=DocNew;DocEd(wd,DOF_WIN_MAX);");
  wait_text("Line:0001");
  key("ctrl-l");
  wait_text("Text Widgets Menu");
  for (unsigned i = 0; i < row; i++)
    key("down");
  key("spc");
}

inline void CCharacterGraphicsTest::SaveDocWidget(const char *name, std::string_view markup,
                                                  unsigned cursor_count)
{
  key("shift-esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("Line:") == std::string::npos && text.find("T:/Home>") != std::string::npos;
  }, "The editor did not return to the terminal");
  if (!cursor_count)
    enter_setup("wd->flags|=DOCF_NO_CURSOR;");
  const auto saved = save_diagnostic(name, true, "wd");
  const bool matches = cursor_count ? saved == std::string(markup) + std::string(cursor_count, CH_CURSOR)
                                    : saved.find(markup) != std::string::npos;
  if (!matches)
    throw std::runtime_error("Saved widget differs in " + std::string(name));
  enter_setup("DocDel(wd);");
}

inline void CCharacterGraphicsTest::CompleteDocWidget(const char *name, std::string_view field,
                                                     std::string_view markup,
                                                     unsigned cursor_count)
{
  key("esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find(field) == std::string::npos && text.find("Line:") != std::string::npos;
  }, "The widget form did not return to the editor");
  SaveDocWidget(name, markup, cursor_count);
}

inline void CCharacterGraphicsTest::RunDocWidgetContent()
{
  StartDocWidgetTest();
  enter_setup("U8 *wf=ctrl_L_footer,*wt=wf,*wl=wf,*wh=wf;");
  enter_setup("Bool wp=TRUE,wq=TRUE,wok=GetLink(-1,&wt,&wl,&wp,&wq,&wh);");
  enter_setup(R"("Wiz reset %d\n",!wok&&wt==wf&&wl==wf&&!wp&&!wq&&!wh;)");
  wait_text("Wiz reset 1");
  enter_setup(R"(ctrl_L_footer="\nWizard %d literal\n";)");
  enter_setup("DocClear(,1);");
  enter_setup(R"(I64 wtype=PopUpLinkType(TRUE);"Wiz type %d\n",wtype==LK_FILE;)");
  wait_text("Link Type Menu");
  wait_text("Place Anchor");
  wait_text("Wizard %d literal");
  key("spc");
  wait([&](const Cells &cells) {
    return cursor_after_prompt(cells,visible(cells),"Wiz type 1",prompt);
  },"Link type selection did not return to the prompt");
  enter_setup("ctrl_L_footer=wf;");
  enter_setup("wp=wq=TRUE;wh=wf;wok=GetLink(LK_FILE,&wt,&wl,&wp,&wq,&wh);");
  wait_text("Tag Text      :");
  key("shift-esc");
  wait([](const Cells &cells) {
    return visible(cells).find("Tag Text      :")==std::string::npos;
  },"The link form did not cancel");
  enter_setup(R"("Wiz cancel %d\n",!wok&&wt==wf&&wl==wf&&!wp&&!wq&&!wh;)");
  wait_text("Wiz cancel 1");
  enter_setup(R"(wok=GetLink(LK_FILE,&wt,&wl,&wp,&wq,&wh);"Link ok %d\n",wok;)");
  wait_text("Tag Text      :");
  key("down");
  type("Pick.HC");
  key("esc");
  wait_text("Link ok 1");
  enter_setup(R"("Wiz link %d %s %s\n",wok,wt,wl;)");
  wait_text("Wiz link 1 Pick.HC FI:Pick.HC");
  enter_setup("Free(wt);Free(wl);Free(wh);");
  enter_setup(R"("WCT %X %X %X\n",Fs,&sys_focus_task,&Fs->popup_task;)");
  const auto tasks=addresses("WCT ");
  enter_setup(R"(wtype=PopUpWidgetType;"Wiz on %d\n",wtype==WIZ_HIGHLIGHT_ON;)");
  wait_text("Text Widgets Menu");
  for (unsigned i=0;i<13;i++)
    key("down");
  key("spc");
  wait([&](const Cells &cells) {
    return cursor_after_prompt(cells,visible(cells),"Wiz on 1",prompt) &&
           input_ready(tasks,false,TASKF_IDLE|TASKF_CMD_LINE_PMT);
  },"Widget type selection did not return to the prompt");
  std::cout << "Verified widget footer, canceled links, filename tags and highlight choice\n";
  vm.ResetDeadline(180s);
  constexpr std::string_view tag = "Tag Text      :";
  prompt_command(R"("WMS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = addresses("WMS ", {16, 1, 1});
  OpenDocWidget(1);
  wait_text(tag);
  type("TextMark");
  key("down");
  key("down");
  constexpr std::string_view unchecked = "[ ] Center X";
  constexpr std::string_view checked = "[X] Center X";
  const auto center = visible(wait_text(unchecked)).find(unchecked);
  click_pixel((center % 81) * 8 + 4, (center / 81) * 8 + 4, mouse, true);
  const auto after_right = visible(wait_text("Center X"));
  const auto clear = after_right.find(unchecked);
  Check(clear != std::string::npos,
        "Right click toggled the Center X checkbox");
  click_cell(clear, mouse);
  wait_text(checked);
  for (unsigned i = 0; i < 4; i++)
    key("down");
  key("spc");
  wait_text("[X] Invert");
  CompleteDocWidget("widget-text.dd", tag, "$TX+CX+IV,\"TextMark\"$");

  OpenDocWidget(2);
  wait_text("Indention:2");
  type("BranchMark");
  CompleteDocWidget("widget-tree.dd", tag, "$TR,\"BranchMark\"$\n$ID,2$*\n$ID,-2$");

  OpenDocWidget(15);
  wait_text("Html Code:");
  type("<b>HtmlMark</b>");
  CompleteDocWidget("widget-html.dd", "Html Code:", "$HC,\"<b>HtmlMark</b>\"$");

  OpenDocWidget(16);
  wait_text("Song          :");
  type("CueMark");
  key("down");
  type("4CDE");
  wait_text("Song          :4CDE");
  CompleteDocWidget("widget-song.dd", "Song          :", "$SO,\"CueMark\",A=\"4CDE\"$");

  OpenDocWidget(3);
  wait_text("Color Type Menu");
  key("spc");
  wait_text("__BLACK");
  for (unsigned i = 0; i < 4; i++)
    key("down");
  key("spc");
  wait([](const Cells &cells) {
    const auto text = visible(cells);
    return text.find("__BLACK") == std::string::npos && text.find("Line:") != std::string::npos;
  }, "The color chooser did not return to the editor");
  SaveDocWidget("widget-color.dd", "$FG,4$");

  OpenDocWidget(4);
  wait_text("Page Setting Menu");
  key("spc");
  wait_text("Setting Val:");
  type("42");
  key("down");
  key("spc");
  wait_text("[X] Win Relative");
  CompleteDocWidget("widget-page.dd", "Setting Val:", "$PL+WR,42$");

  OpenDocWidget(5);
  wait_text("X Expression (LE):");
  type("3");
  key("down");
  key("down");
  key("spc");
  wait_text("[X] Left   X");
  CompleteDocWidget("widget-cursor.dd", "X Expression (LE):", "$CM-RE+LX,LE=3$");
  std::cout << "Saved content, color, page, and cursor widgets from their forms\n";

  vm.ResetDeadline(80s);
  enter_setup("CDoc *vd=DocNew;CTask *vt;");
  enter_setup(R"(DocPrint(vd,"Doc viewer %d\n",41);)");
  enter_setup(R"("VPTR %X %X %X\n",&vt,vd,Fs;)");
  const auto view = addresses("VPTR ");
  const auto close_view = [&](std::string_view label) {
    const auto screen = visible(wait_text(label));
    const auto task = ReadPhysical<1>(vm, view[0])[0];
    Check(in_memory(task, sizeof(CTask)) &&
              ReadPhysical<1>(vm, task + offsetof(CTask, parent_task))[0] ==
                  view[2],
          "The popup viewer did not return its child task");
    click_cell(screen.find(label), mouse);
    key("shift-esc");
    wait(
        [&](const Cells &cells) {
          return visible(cells).find(label) == std::string::npos &&
                 ReadPhysical<1>(vm, task + offsetof(CTask, task_signature),
                                 'w')[0] != TASK_SIGNATURE_VAL;
        },
        "The popup viewer task survived Escape");
  };

  enter_setup("vt=PopUpViewDoc(vd,DOF_SIZE_MIN);");
  close_view("Doc viewer 41");
  const auto saved = save_diagnostic("popup-view-document.dd", true, "vd");
  Check(saved.find("Doc viewer 41") != std::string::npos,
        "The caller's document was lost when the viewer closed");
  enter_setup("DocDel(vd);");

  enter_setup(R"(vt=PopUpViewPrint("Print viewer %d\n",42);)");
  close_view("Print viewer 42");
  std::cout
      << "Both viewers ran in child tasks and the caller kept its document\n";
}

inline void CCharacterGraphicsTest::RunDocWidgetControls()
{
  StartDocWidgetTest();
  constexpr std::string_view tag = "Tag Text      :";
  constexpr std::string_view macro_tag = "Tag Text                  :";
  OpenDocWidget(6);
  wait_text(macro_tag);
  type("MacroMark");
  key("down");
  type("6*7;");
  wait_text("Left Click Macro          :6*7;");
  CompleteDocWidget("widget-macro.dd", macro_tag, R"($MA,"MacroMark",LM="6*7;"$)", 1);

  OpenDocWidget(10);
  wait_text(macro_tag);
  type("ValueMark");
  key("down");
  key("down");
  type("42");
  CompleteDocWidget("widget-menu-value.dd", macro_tag, R"($MU,"ValueMark",LE=42$)", 1);

  OpenDocWidget(7);
  wait_text(tag);
  type("ButtonMark");
  for (unsigned i = 0; i < 9; i++)
    key("down");
  type("42");
  wait_text("Left Click Expression:42");
  CompleteDocWidget("widget-button.dd", tag, R"($BT,"ButtonMark",LE=42$)", 1);

  OpenDocWidget(8);
  wait_text(tag);
  type("CheckMark");
  CompleteDocWidget("widget-check.dd", tag, R"($$CB,\"CheckMark\"$$)", 2);

  OpenDocWidget(9);
  wait_text("Dft Sel    :");
  key("down");
  type("ST_COLORS");
  wait_text("Define Str    :ST_COLORS");
  CompleteDocWidget("widget-list.dd", "Dft Sel    :", R"($$LS,D=\"ST_COLORS\"$$)", 2);

  OpenDocWidget(11);
  wait_text("String");
  key("spc");
  wait_text("Format Str:");
  type("Value:%d");
  CompleteDocWidget("widget-data.dd", "Format Str:", R"($$DA,RT=I8,A=\"Value:%d\"$$)", 2);

  OpenDocWidget(12);
  wait_text("Count:128");
  wait_text("Columns:4");
  CompleteDocWidget("widget-hex.dd", "Count:", "$$HX,128,4$$", 2);
  std::cout << "Saved macro, menu value, button, check box, list, data, and hex widgets\n";

  vm.ResetDeadline(90s);
  enter_setup(R"("WCT %X %X %X\n",Fs,&sys_focus_task,&Fs->popup_task;)");
  const auto tasks=addresses("WCT ");
  const auto wait_closed = [&](std::string_view header) {
    wait([&](const Cells &cells) {
      const auto screen = visible(cells);
      // An earlier command can leave the prompt visible behind the popup.
      return screen.find(header)==std::string::npos &&
             screen.find("T:/Home>")!=std::string::npos &&
             input_ready(tasks,false,TASKF_IDLE|TASKF_CMD_LINE_PMT);
    }, "The popup did not return keyboard focus to the command prompt");
  };
  const auto select_second = [&](std::string_view header) {
    wait_text(header);
    key("down");
    key("spc");
    wait_closed(header);
  };
  enter_setup(R"(I64 pv=PopUpRangeI64(3,9,3,"Range\x20choices\n");)");
  select_second("Range choices");
  enter_setup(R"("POP range %d\n",pv;)");
  wait_text("POP range 6");

  enter_setup(R"(pv=PopUpGetI64("Integer value (%d):",4,2,8);)");
  constexpr std::string_view prompt = "Integer value (4):";
  wait_text(prompt);
  cmd("99");
  wait([&](const Cells &cells) {
    const auto screen = visible(cells);
    const auto first = screen.find(prompt);
    return first != std::string::npos &&
           screen.find(prompt, first + prompt.size()) != std::string::npos;
  }, "The integer popup did not retry after an out-of-range input");
  cmd("2*3");
  wait_closed(prompt);
  enter_setup(R"("POP number %d\n",pv;)");
  wait_text("POP number 6");

  const auto answer = [&](bool yes) {
    enter_setup(R"(DocClear(,1);pv=PopUpNoYes("Pick\x20answer\n");)");
    wait_text("Pick answer");
    if (!yes)
      key("tab");
    key("spc");
    wait_closed("Pick answer");
  };
  answer(false);
  enter_setup(R"("POP no %d\n",pv;)");
  wait_text("POP no 0");
  answer(true);
  enter_setup(R"("POP yes %d\n",pv;)");
  wait_text("POP yes 1");
  std::cout << "Integer and yes/no popups returned the expected values\n";

  vm.ResetDeadline(100s);
  enter_setup(R"(F64 pf=PopUpGetF64("Float value (%3.1f):",1.0,1.0,2.0);)");
  wait_text("Float value (1.0):");
  cmd("1.25+0.5");
  wait_closed("Float value (1.0):");
  enter_setup(R"("POP float %.2f\n",pf;)");
  wait_text("POP float 1.75");

  enter_setup(R"(pf=PopUpRangeF64(0.5,1.5,0.5,"%.2f","Linear\x20range\n");)");
  select_second("Linear range");
  enter_setup(R"("POP linear %.2f\n",pf;)");
  wait_text("POP linear 1.00");

  enter_setup(R"(pf=PopUpRangeF64Exp(1.0,8.0,2.0,,"Factor\x20range\n");)");
  select_second("Factor range");
  enter_setup(R"("POP factor %.2f\n",pf;)");
  wait_text("POP factor 2.00");

  enter_setup(R"(pf=PopUpRangeF64Log(1.0,8.0,4,,"Log\x20range\n");)");
  select_second("Log range");
  enter_setup(R"("POP log %.2f\n",pf;)");
  wait_text("POP log 2.00");
  std::cout << "Floating point popups returned the entered and selected values\n";
}

inline void CCharacterGraphicsTest::RunSpriteResourceActions()
{
  StartDocWidgetTest();
  vm.ResetDeadline(210s);
  enter_setup("U8 wdsprite[1];wdsprite[0]=0;");
  enter_setup(R"("SRMS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = addresses("SRMS ", {16, 1, 1});
  const auto choose = [&](std::string_view label) {
    click_cell(visible(wait_text(label)).find(label), mouse);
  };
  const auto open = [&](std::string_view label, bool seeded) {
    enter_setup("wd=DocNew;");
    if (seeded)
      enter_setup("DocSprite(wd,wdsprite);DocBottom(wd);");
    enter_setup("DocEd(wd,DOF_WIN_MAX+DOF_DONT_HOME);");
    wait_text("Line:0001");
    key("ctrl-r");
    wait_text("Graphic Sprite Resource Menu");
    choose(label);
  };
  const auto draw = [&] {
    wait_text("Sprite SideBar");
    choose("+] Sprite Edit Menu");
    choose("Edit as Text");
    wait_text("Sprite Edit as Text");
    type("Pt{(8,13)};");
    wait_text("Pt{(8,13)};");
    key("esc");
    choose("Exit  Sprite");
    wait([](const Cells &cells) {
      const auto text = visible(cells);
      return text.find("Sprite SideBar") == std::string::npos && text.find("Line:") != std::string::npos;
    }, "The new sprite did not return to the document editor");
  };

  open("Ptr to Sprite", true);
  wait_text("Bin Num:1");
  type("Ptr");
  CompleteDocWidget("sprite-pointer.dd", "Bin Num:", R"($IB,"Ptr",BI=1$)");

  open("Duplicate Sprite", true);
  wait_text("Bin Num:1");
  type("Dup");
  CompleteDocWidget("sprite-duplicate.dd", "Bin Num:", R"($SP,"Dup",BI=1$)");

  open("Sprite Size", true);
  wait_text("Bin Num:1");
  type("Len");
  CompleteDocWidget("sprite-size.dd", "Bin Num:", R"($IS,"Len",BI=1$)");

  open("Sprite Macro", false);
  wait_text("Tag Text       :");
  type("50%Mark");
  key("down");
  type("6*7;");
  wait_text("Macro          :6*7;");
  key("esc");
  draw();
  SaveDocWidget("sprite-macro.dd", R"("50%Mark",LM="6*7;",BI=1$)");

  open("Sprite Menu Item", false);
  wait_text("Tag Text       :");
  type("MenuMark");
  key("down");
  type("42");
  wait_text("Expression     :42");
  key("esc");
  draw();
  SaveDocWidget("sprite-menu-item.dd", R"("MenuMark",LE=42,BI=1$)");

  open("Sprite Link", false);
  wait_text("Link Type Menu");
  key("spc");
  wait_text("File          :");
  type("LinkMark");
  key("down");
  type("T:/Doc/Resource.DD");
  wait_text("File          :T:/Doc/Resource.DD");
  key("esc");
  draw();
  SaveDocWidget("sprite-link.dd", R"("LinkMark",A="FI:T:/Doc/Resource.DD",BI=1$)");

  std::cout << "Saved sprite pointers, duplicates, sizes, macros, menu items, and links\n";
}

inline void CCharacterGraphicsTest::RunDocRunKey()
{
  if (reference)
    upload(fs::absolute("Linux/Fixtures/DocRunKeyProbe.HC"), true);
  else
    cmd(R"(ExeFile2("::/DocRunKeyProbe.HC");0;)");
  wait_text("DR setup 1");
  if (reference)
    upload(fs::absolute("Linux/Fixtures/DocSaveKeyProbe.HC"), true);
  else
    cmd(R"(ExeFile2("::/DocSaveKeyProbe.HC");0;)");
  wait_text("DR link setup 1");
  cmd(R"("DRMS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = addresses("DRMS ", {16, 1, 1});
  const auto close_popup = [&](std::string_view marker, std::string_view source) {
    key("ctrl-alt-x");
    const auto editor = visible(wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find(marker) == std::string::npos &&
             text.find(source) != std::string::npos;
    }, "The run popup did not return to the editor"));
    click_cell(editor.find(source), mouse);
  };
  const auto close_editor = [&](std::string_view source) {
    key("shift-esc");
    wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find(source) == std::string::npos &&
             text.find("T:/Home>") != std::string::npos;
    }, "The editor did not return to its terminal");
  };
  cmd(R"(Ed("B:/DocRun/Saved.HC");)");
  wait_text(R"(DR file ran\n)");
  key("ctrl-up");
  type(R"("DR saved change\n";)");
  key("ret");
  wait_text(R"(DR saved change\n)");
  key("f5");
  wait_text("DR saved change ");
  wait_text("DR file ran ");
  cmd(R"("DR interactive %d\n",6*7;)");
  wait_text("DR interactive 42");
  snapshot("doc-run-file");
  close_popup("DR file ran ", R"(DR file ran\n)");
  close_editor(R"(DR file ran\n)");

  cmd(R"(Ed("B:/DocRun/Project/Entry.HC");)");
  wait_text(R"(DR doc only\n)");
  key("f5");
  wait_text("DR project ran ");
  snapshot("doc-run-project");
  close_popup("DR project ran ", R"(DR doc only\n)");
  key("shift-f5");
  close_editor(R"(DR doc only\n)");
  cmd(R"("DR owner %d\n",DRAdamValue;)");
  wait_text("DR owner 57");
  snapshot("doc-run-adam");
  std::cout << "F5 ran the document and sibling Run.HC.Z in servants and Shift-F5 included in Adam\n";
  cmd(R"("DR result %d\n",PopUpRunFile("B:/DocRun/Args",0,11,9);)");
  wait_text("DR result 42");
  snapshot("doc-run-arguments");

  cmd(R"(Ed("B:/DocRun/Links.DD");)");
  constexpr std::string_view link = "DR linked entry";
  constexpr std::string_view old_name = "FileName:B:/DocRun/Links.DD";
  const auto edit_name = [&](std::string_view name) {
    key("ctrl-a");
    const auto form = visible(wait_text(old_name));
    click_cell(form.find(old_name) + std::string_view("FileName:").size(), mouse);
    type(name);
    wait_text(std::string("FileName:") + std::string(name));
  };
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find(link) != std::string::npos &&
           text.find("Line:0001") != std::string::npos;
  }, "The link document did not open in the editor");
  edit_name("B:/DocRun/Cancel.DD");
  key("shift-esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find(link) != std::string::npos &&
           text.find("FileName:") == std::string::npos;
  }, "Cancel did not return to the original editor");

  edit_name("B:/DocRun/Moved/Links.DD");
  key("esc");
  wait([&](const Cells &cells) {
    const auto text = visible(cells);
    return text.find(link) != std::string::npos &&
           text.find("FileName:") == std::string::npos;
  }, "Save As did not return to the editor");
  constexpr std::string_view saved_edit = "DR saved with Ctrl-S";
  key("ctrl-down");
  type(saved_edit);
  wait_text(saved_edit);
  key("ctrl-s");
  key("ctrl-up");
  key("f5");
  wait_text("DR relative link ran ");
  snapshot("doc-run-saved-link");
  close_popup("DR relative link ran ", saved_edit);
  close_editor(saved_edit);

  cmd("DocSaveKeyReport;");
  wait_text("DR saved 1 original 1 canceled 1 cwd T:/Home");
  std::cout << "Save As kept canceled edits out of the filesystem, retargeted a relative F5 link, and Ctrl-S saved the new file\n";
}
