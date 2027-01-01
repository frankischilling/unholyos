#pragma once

inline void CCharacterGraphicsTest::RunDebuggerSession(bool demo, unsigned crash_cpus)
{
  const bool unhandled = desktop == CDesktopTest::UnhandledException;
  const bool keyboard_shortcuts = desktop == CDesktopTest::KeyboardShortcuts;
  constexpr size_t cols = 80, rows = 60, font_size = 256 * 8;
  constexpr size_t raw_size = cols * rows * 8;
  auto debugger_setup = [&](std::string_view line) {
    if (unhandled || keyboard_shortcuts)
      enter_setup(line);
    else
      cmd(line);
  };
  debugger_setup("U8 dr=0;");
  debugger_setup(R"("DBGADDR %X %X %X\n",text.raw_scrn_image,text.font,&Fs->fault_num;)");
  const auto state = addresses("DBGADDR ", {raw_size, font_size, 8});
  auto fault_address = state[2];
  debugger_setup(R"("DBGSTATE %X %X %X\n",&text.raw_col,&Fs->rip,&dr;)");
  const auto saved = addresses("DBGSTATE ", {8, 8, 1});
  auto save_memory = [&](uint64_t addr, size_t size, const char *name) {
    auto dest = dir / name;
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(addr) + R"(,"size":)" + std::to_string(size) +
               R"(,"filename":")" + dest.string() + R"("}})");
    auto bytes = FileRead(dest);
    Check(bytes.size() == size, "Incomplete raw debugger capture");
    return bytes;
  };
  auto font = save_memory(state[1], font_size, "debugger-font.bin");
  // RawPutChar reverses the bits of each font row before writing VRAM.
  for (auto &row : font) {
    auto bits = ((row & 0x55) << 1) | ((row & 0xAA) >> 1);
    bits = ((bits & 0x33) << 2) | ((bits & 0xCC) >> 2);
    row = uint8_t((bits << 4) | (bits >> 4));
  }
  auto match_text = [&](const Bytes &screen, std::string_view wanted,
                        size_t x, size_t y) {
    for (size_t i = 0; i < wanted.size(); ++i)
      for (size_t j = 0; j < 8; ++j)
        if (screen[(y * 8 + j) * cols + x + i] !=
            font[uint8_t(wanted[i]) * 8 + j])
          return false;
    return true;
  };
  auto has_text = [&](const Bytes &screen, std::string_view wanted) {
    for (size_t y = 0; y < rows; ++y)
      for (size_t x = 0; x + wanted.size() <= cols; ++x)
        if (match_text(screen, wanted, x, y))
          return true;
    return false;
  };
  if (crash_cpus) {
    // Finish the run here. The failing Seth task halts its processor.
    vm.ResetDeadline(120s);
    const bool divide=crash_cpus==2;
    cmd(R"("MPC %X %X %X\n",dbg.mp_crash,cpu_structs[1].seth_task,&mp_cnt;)");
    const auto [record,seth,count]=addresses("MPC ",{sizeof(CMPCrash),8,8});
    // Check the definition and the queue request separately. After the
    // interrupt the terminal no longer shows what reached the command line.
    enter_setup(divide ? "I64 CrashJob(I64 n){return 12345/n;}" :
                         R"(I64 CrashJob(I64 n){Panic("AP probe",n);return 0;})");
    cmd(R"("AP entry %X ready\n",&CrashJob;)");
    const std::regex compiled("AP entry [1-9A-F][0-9A-F]* ready");
    wait([&](const Cells &cells) {
      const auto screen=visible(cells);
      return std::regex_search(screen,compiled);
    },"The secondary CPU job did not compile");
    Check(ReadPhysical<1>(vm,count)[0]==crash_cpus,"Wrong CPU count before the fault");
    enter_setup(divide ? "JobQue(&CrashJob,0,1,0);0;" : "JobQue(&CrashJob,42,1,0);0;");
    const auto message=divide ? "!!! Div Zero !!!" : "!!! AP probe000000000000002A !!!";
    for (unsigned i=0;i<300;i++) {
      if (ReadPhysical<1>(vm,count)[0]==1) {
        const auto crash=ReadPhysical<5>(vm,record);
        const auto raw=save_memory(state[0],raw_size,"mp-crash-raw.bin");
        if (has_text(raw,"MP Crash CPU01 Task:") && has_text(raw,"TempleOS Debugger") &&
            has_text(raw,message)) {
          Check(crash[0]==1 && crash[1]==seth && in_memory(crash[2],1) &&
                    crash[3] && crash[4]==(divide ? 0U : 42U),
                "Wrong CPU, task, instruction pointer or message in CMPCrash");
          if (divide) {
            const auto opcode=ReadPhysical<1>(vm,crash[2])[0];
            // Skip the REX prefix on a 64-bit DIV or IDIV.
            const auto op=(opcode&0xF0)==0x40 ? opcode>>8 : opcode;
            Check((op&0x30FF)==0x30F7,"CMPCrash RIP does not point to DIV or IDIV");
          } else {
            Check(crash[2]>=2 && (ReadPhysical<1>(vm,crash[2]-2)[0]&0xFFFF)==0x32CD,
                  "CMPCrash RIP does not follow INT I_DBG");
          }
          snapshot("mp-crash");
          std::cout<<"CPU 0 reported CPU 1's "<<(divide ? "divide error" : "panic")<<'\n';
          return;
        }
      }
      std::this_thread::sleep_for(40ms);
    }
    snapshot("mp-crash-timeout");
    const auto crash=ReadPhysical<5>(vm,record);
    const auto raw=save_memory(state[0],raw_size,"mp-crash-raw.bin");
    std::cerr<<"MP timeout, mp_cnt="<<ReadPhysical<1>(vm,count)[0]
             <<" CPU="<<crash[0]<<" task="<<std::hex<<crash[1]<<" RIP="<<crash[2]
             <<" message="<<crash[3]<<" argument="<<crash[4]<<std::dec
             <<" banner="<<has_text(raw,"MP Crash CPU01 Task:")
             <<" debugger="<<has_text(raw,"TempleOS Debugger")
             <<" reason="<<has_text(raw,message)<<'\n';
    std::cerr<<"Raw cursor "<<ReadPhysical<1>(vm,saved[0])[0]<<'\n';
    for (size_t y=0;y<rows;y++) {
      std::string line(cols,'?');
      for (size_t x=0;x<cols;x++)
        for (char ch=' ';ch<127;ch++)
          if (match_text(raw,std::string_view(&ch,1),x,y)) {
            line[x]=ch;
            break;
          }
      line.resize(line.find_last_not_of(' ')+1);
      if (!line.empty())
        std::cerr<<y<<" | "<<line<<'\n';
    }
    throw std::runtime_error("Missing secondary processor fault in CPU 0 debugger");
  }
  auto wait_raw = [&](std::string_view text, int64_t fault, bool wallpaper = false) {
    for (unsigned attempt = 0; attempt < 260; ++attempt) {
      if (ReadPhysical<1>(vm, fault_address)[0] == uint64_t(fault)) {
        const auto cursor = ReadPhysical<1>(vm, saved[0])[0];
        const auto col = cursor % cols;
        if (wallpaper || col == prompt.size() || col == prompt.size() + 1) {
          const auto raw = save_memory(state[0], raw_size, "debugger-raw.bin");
          const auto row = cursor / cols % rows;
          const bool ready = wallpaper
              ? (col && match_text(raw, ">", col-1, row)) ||
                (col>1 && match_text(raw, "> ", col-2, row))
              : match_text(raw, prompt, 0, row);
          if (ready && has_text(raw, text))
            return;
        }
      }
      std::this_thread::sleep_for(35ms);
    }
    snapshot("debugger-timeout");
    throw std::runtime_error("Missing debugger output: " + std::string(text));
  };
  auto wait_state = [&](uint8_t value, const char *error) {
    for (unsigned attempt = 0; attempt < 180; ++attempt) {
      if (ReadPhysical<1>(vm, saved[2], 'b')[0] == value)
        return;
      std::this_thread::sleep_for(30ms);
    }
    snapshot("debugger-state-timeout");
    throw std::runtime_error(error);
  };
  // A VGA flush or debugger transition can outlast HMP's timed key release.
  // Queue all six scan codes together and wait for KbdHndlr to consume them.
  const auto chord=[&](const char *letter) {
    if (reference) {
      key(std::string("ctrl-alt-")+letter);
      return;
    }
    const auto kbd=ReadBootExport(vm,"kbd");
    const auto fifo=ReadPhysical<1>(vm,kbd+offsetof(CKbdStateGlbls,fifo2))[0];
    Check(fifo,"Missing shortcut keyboard FIFO");
    const auto [mask,initial]=ReadPhysical<2>(vm,fifo+offsetof(CFifoU8,mask));
    KeyboardEvents(vm,KeyboardEvent("ctrl",true)+","+KeyboardEvent("alt",true)+","+
                      KeyboardEvent(letter,true)+","+KeyboardEvent(letter,false)+","+
                      KeyboardEvent("alt",false)+","+KeyboardEvent("ctrl",false));
    const auto until=Clock::now()+1600ms;
    do {
      const auto [in,out]=ReadPhysical<2>(vm,fifo+offsetof(CFifoU8,in_ptr));
      if (((in-initial)&mask)>=6 && in==out &&
          !(ReadPhysical<1>(vm,kbd+offsetof(CKbdStateGlbls,scan_code))[0]&KEYBOARD_MODIFIERS))
        return;
      std::this_thread::sleep_for(5ms);
    } while (Clock::now()<until);
    throw std::runtime_error(std::string("Guest did not process Ctrl-Alt-")+letter+" release");
  };
  if (demo) {
    vm.ResetDeadline(120s);
    const std::string path=reference ? "T:/Demo/DbgDemo.HC.Z" : "T:/Demo/DbgDemo.HC";
    const auto start_loop=[&](const char *label,const std::string &run) {
      cmd(std::string("DocClear(,1);\"")+label+"\\n\";"+run);
      wait([&](const Cells &cells) {
        const auto screen=visible(cells);
        const auto label_pos=screen.find(label);
        return label_pos!=screen.npos &&
            screen.find("............",label_pos)!=screen.npos;
      },"DbgDemo did not reach the new run's print loop");
    };
    start_loop("Dbg break run","ExeFile(\""+path+"\");");
    chord("c");
    cmd(R"("Dbg break %d\n",6*7;)");
    wait_text("Dbg break 42");

    cmd("DocClear(,1);DbgDemoArm(&DbgDemo);");
    const auto code=addresses("DBGDMCODE ");
    const auto raw_flags=ReadPhysical<1>(vm,code[1])[0];
    start_loop("Dbg interrupt run","DbgDemo;");
    // Outside the loop the original IRQ callback can break into the window manager.
    for (unsigned attempt=0;attempt<10 && !ReadPhysical<1>(vm,code[2])[0];attempt++)
      chord("d");
    Check(ReadPhysical<1>(vm,code[2])[0]==1,"The keyboard IRQ did not set a DbgDemo breakpoint");
    wait_raw("Fault:0x03",3);
    const auto rip=ReadPhysical<1>(vm,saved[1])[0];
    Check(rip>=code[0] && rip-code[0]<256,
          "Ctrl-Alt-D did not stop inside DbgDemo");
    raw_cmd("Dr;");
    wait_raw("RAX:",3);
    cmd(R"(Uf("DbgDemo");)");
    wait_raw("Code Size:",3);
    snapshot("dbg-demo-disassembly");
    raw_cmd("G2;");
    wait([&](const Cells &) {
      return ReadPhysical<1>(vm,code[1])[0]==raw_flags;
    },"DbgDemo remained in the debugger");
    chord("c");
    cmd(R"("Dbg returned %d\n",6*7;)");
    wait_text("Dbg returned 42");
    cmd("keydev.fp_ctrl_alt_cbs[3]=dbg_key;");
    std::cout<<"DbgDemo handled Ctrl-Alt-C, registers, disassembly and resume\n";

    vm.ResetDeadline(75s);
    cmd("DocClear(,1);DbgMouseArm;");
    const auto entry=addresses("DBGENTRY ",{8,8,1});
    const auto install_attempts=ReadPhysical<1>(vm,entry[1])[0];
    Check(install_attempts,"The VM did not finish its initial mouse setup");
    cmd(R"(ms_hard.install_attempts=0;Spawn(&DbgMouseReady);Dbg("Mouse startup probe");)");
    wait_raw("Mouse startup probe",0x32);
    Check(ReadPhysical<1>(vm,entry[0])[0]==1 &&
          ReadPhysical<1>(vm,entry[1])[0]==install_attempts,
          "The debugger opened before the mouse startup task could run");
    Check(ReadPhysical<1>(vm,entry[2]+SEMA_SINGLE_USER*sizeof(CSema),'b')[0]&1,
          "The debugger did not restore single-user mode after mouse setup");
    snapshot("debugger-mouse-startup");
    if (!reference) {
      raw_cmd("G;");
      wait([&](const Cells &) {
        return ReadPhysical<1>(vm,code[1])[0]==raw_flags;
      },"The mouse startup probe did not leave the debugger");
      cmd(R"("Mouse resume %d DONE\n",6*7;)");
      wait_text("Mouse resume 42 DONE");
    }
    std::cout<<"Debugger waited for mouse setup before entering single-user mode\n";
    return;
  }
  if (keyboard_shortcuts) {
    enter_setup("I64 kc=0;");
    enter_setup("U0 KQ(I64 s){kc=kc+1+(s==0);}");
    enter_setup(R"(CtrlAltCBSet('Q',&KQ,"Cmd /Q","Cmd /SQ",1);"Q ready %d\n",kc;)");
    wait_text("Q ready 0 ");
    key("ctrl-alt-q");
    enter_setup(R"("IRQ chord %d\n",kc;)");
    wait_text("IRQ chord 1 ");
    key("ctrl-alt-shift-q");
    enter_setup(R"("Shift chord %d\n",kc;)");
    wait_text("Shift chord 3 ");

    enter_setup(R"(Mute(0);"Mute ready %d\n",IsMute;)");
    wait_text("Mute ready 0 ");
    chord("m");
    enter_setup(R"("Muted %d\n",IsMute;)");
    wait_text("Muted 1 ");
    chord("m");
    enter_setup(R"("Unmuted %d\n",IsMute;)");
    wait_text("Unmuted 0 ");

    enter_setup("U8 *kv=&sys_semas[SEMA_FLUSH_VGA_IMAGE].val;");
    enter_setup("U0 KCV(){LBtr(kv,0);dr=1;while(Bt(kv,0)==0){}dr=2;}");
    enter_setup("KCV;");
    wait_state(1, "The VGA test did not enter its busy loop");
    chord("v");
    wait_state(2, "Ctrl-Alt-V did not request a VGA flush from the IRQ");

    enter_setup("U0 KCD(){dr=3;while(dr==3){}dr=5;}");
    enter_setup(R"("KBDFUN %X %X %X\n",&KCD,&Fs->rip,&dr;)");
    const auto code = addresses("KBDFUN ");
    enter_setup("KCD;");
    wait_state(3, "The debugger test did not enter its busy loop");
    key("ctrl-alt-d");
    wait_raw("Fault:0x03", 3);
    const auto rip = ReadPhysical<1>(vm, saved[1])[0];
    Check(rip >= code[0] && rip - code[0] < 256,
          "The debugger did not stop inside the interrupted HolyC function");
    snapshot("keyboard-debugger");
    cmd("dr=4;G2;");
    wait_state(5, "The interrupted HolyC function did not resume");
    std::cout << "Ctrl-Alt-M toggled mute, V requested a VGA flush, and D interrupted HolyC\n";
    return;
  }
  if (unhandled) {
    enter_setup("CTask *dt=NULL;");
    enter_setup(R"(Bool ExRaw(Bool r){return IsRaw==r&&IsDbgMode==0;})");
    enter_setup(R"(U0 Ex2(){Bool r=IsRaw;throw('Uncaught',1);dr=2*ExRaw(r);})");
    enter_setup(R"(U0 Ex(U8*d){dt=Fs;if(d) Yield;Ex2;})");
    enter_setup(R"("DBGTASK %X %X %X\n",Fs,&dt,&Fs->fault_num;)");
    const auto task = addresses("DBGTASK ");
    const auto fault_offset = task[2] - task[0];
    Check(fault_offset < 4096, "Invalid offset to the task fault number");
    auto spawn_fault = [&] {
      enter_setup("dt=NULL;");
      wait([&](const Cells &) { return !ReadPhysical<1>(vm, task[1])[0]; },
           "Could not clear the debugger task address");
      enter_setup("Spawn(&Ex);");
      uint64_t child = 0;
      for (unsigned attempt = 0; attempt < 180; ++attempt) {
        child = ReadPhysical<1>(vm, task[1])[0];
        if (child)
          break;
        std::this_thread::sleep_for(30ms);
      }
      if (!in_memory(child, fault_offset + 8)) {
        const auto screen = visible(capture());
        snapshot("exception-task-timeout");
        save_memory(state[0], raw_size, "exception-task-raw.bin");
        throw std::runtime_error(
            "The exception task did not start. Task pointer was " +
            std::to_string(child) + "\n" + vm.Hmp("info registers") + "\n" +
            screen);
      }
      fault_address = child + fault_offset;
      wait_raw("Except:Uncaught:", 0x32);
      wait_raw("!!! Unhandled Exception !!!", 0x32);
      return child;
    };
    spawn_fault();
    snapshot("exception-debugger");
    raw_cmd("G;");
    wait_state(2, "The HolyC task did not continue after throw");
    snapshot("exception-resumed");
    std::cout
        << "Unhandled HolyC exception entered the debugger and resumed\n";

    enter_setup("dr=0;");
    enter_setup(R"("DBGEXIT %X %X %X\n",sys_semas,&text.raw_flags,&dr;)");
    const auto flags = addresses("DBGEXIT ");
    const auto raw_flags = ReadPhysical<1>(vm, flags[1])[0];
    auto sema = [&](size_t bit) {
      return ReadPhysical<1>(vm, flags[0] + bit * sizeof(CSema))[0] & 1;
    };
    auto end_debugger = [&](uint64_t child, std::string_view action) {
      const auto signature = child + offsetof(CTask, task_signature);
      Check(ReadPhysical<1>(vm, signature, 'w')[0] == TASK_SIGNATURE_VAL,
            "The faulting task was already invalid");
      cmd(action);
      for (unsigned attempt = 0; attempt < 180; ++attempt) {
        if (ReadPhysical<1>(vm, signature, 'w')[0] != TASK_SIGNATURE_VAL)
          break;
        std::this_thread::sleep_for(30ms);
      }
      const auto debug_mode = sema(SEMA_DBG_MODE);
      const auto single_user = sema(SEMA_SINGLE_USER);
      const bool raw_restored = ReadPhysical<1>(vm, flags[1])[0] == raw_flags;
      std::cout << action << " debugger exit state " << debug_mode << ' '
                << single_user << ' ' << raw_restored << '\n';
      Check(ReadPhysical<1>(vm, signature, 'w')[0] != TASK_SIGNATURE_VAL,
            "The debugger did not end the faulting task");
      Check(!debug_mode && !single_user && raw_restored,
            "The debugger did not restore the machine state on exit");
      Check(!ReadPhysical<1>(vm, flags[2], 'b')[0],
            "The debugger returned to the faulting task after exit");
    };
    end_debugger(spawn_fault(), "G(,adam_task);");
    const auto nested = spawn_fault();
    cmd(R"(Dbg("Nested exit");)");
    wait_raw("!!! Nested exit !!!", 0x32);
    end_debugger(nested, "Exit;");

    enter_setup("CTask *nt;");
    enter_setup("U0 DebugNext(){dr=17;}");
    enter_setup("U0 MakeNext(){nt=Spawn(&DebugNext);Suspend(nt);}");
    enter_setup("MakeNext;");
    enter_setup(R"("NEXTDBG %X %X %X\n",nt,&nt->fault_num,&dr;)");
    const auto next = addresses("NEXTDBG ");
    const auto abandoned = spawn_fault();
    cmd("S(," + std::to_string(next[0]) + "(CTask *));");
    fault_address = next[1];
    wait_raw("Fault:0x01", 1);
    raw_cmd("G2;");
    wait_state(17, "The stepped task did not resume");
    const auto signature = abandoned + offsetof(CTask, task_signature);
    Check(ReadPhysical<1>(vm, signature, 'w')[0] != TASK_SIGNATURE_VAL,
          "S did not end the faulting task");
    Check(!sema(SEMA_DBG_MODE) && !sema(SEMA_SINGLE_USER) &&
              ReadPhysical<1>(vm, flags[1])[0] == raw_flags,
          "S did not restore the machine state on transfer");
    std::cout << "Cross-task S stepped and resumed the target\n";
    return;
  }
  vm.ResetDeadline(120s);
  cmd("I64 wp_start,wp_delta=-1;");
  cmd("I64 *wf=&sys_winmgr_task->fault_num;");
  cmd(R"("%s %X %X %X\n","WP",wf,&wp_delta,&winmgr.updates;)");
  const auto wp = addresses("WP ");
  cmd(R"(U0 DbgProbe() {Silent;Dbg("Debugger context",7);)"
      R"(dr=IsSilent && IsDbgMode==0 && IsRaw==0;Silent(0);})");
  cmd("DbgProbe;");
  wait_raw("TempleOS Debugger", 0x32);
  wait_raw("!!! Debugger context0000000000000007 !!!", 0x32);
  snapshot("debugger-entry");
  raw_cmd("Help;");
  wait_raw("//Resume execution.", 0x32);
  snapshot("debugger-help");
  raw_cmd("G;");
  wait_state(1, "Debugger did not restore the console state");

  // Fault2 normally forces raw output. Call Dbg2 directly with a document.
  vm.ResetDeadline(120s);
  cmd("DocClear(,1);");
  enter_setup(R"(CHash *d2sym=HashFind("Dbg2",Fs->hash_table,HTT_EXPORT_SYS_SYM);)");
  enter_setup("U0 (*d2)()=HashVal(d2sym);");
  enter_setup("U8 *d2code=CAlloc(32);*d2code=0xC3;");
  // Fault3 disables interrupts. Queue G before the window stops refreshing.
  enter_setup("U0 D2Doc(){I64 old=Fs->rip,flags=GetRFlags;");
  enter_setup(R"(U8 *s="G;\n";DocClear(,1);)");
  enter_setup("CLI");
  enter_setup("while (*s) TaskMsg(Fs,NULL,MSG_KEY_DOWN,*s++,0,0);");
  enter_setup("DbgMode(1);Fs->rip=d2code;(*d2)();Fs->rip=old;");
  enter_setup("DbgMode(0);SetRFlags(flags);s=DocSave(DocPut);");
  enter_setup(R"("D2 highlight %d\n",!!StrMatch("HL,1",s)&&!!StrMatch("HL,0",s);)");
  enter_setup("Free(s);}");
  enter_setup("D2Doc;");
  wait_text("C3           RET");
  wait_text("D2 highlight 1");
  cmd("Free(d2code);");
  std::cout<<"Dbg2 highlighted the instruction in the terminal document\n";
  vm.ResetDeadline(120s);

  cmd("U0 DbgProbeLeaf() {dr=dr+2;}");
  cmd("B(&DbgProbeLeaf);DbgProbeLeaf;dr=dr+4*(B2==0);");
  wait_raw("Fault:0x03", 3);
  const auto break_rip = ReadPhysical<1>(vm, saved[1])[0];
  Check(in_memory(break_rip, 15), "Invalid saved breakpoint address");
  snapshot("debugger-breakpoint");
  // WinMgr cannot refresh the terminal while the debugger owns the screen.
  raw_cmd(R"(_RAX=0x12345678;"DBGREG %d\n",_RAX==0x12345678 && _RIP==&DbgProbeLeaf;)");
  wait_raw("DBGREG 1", 3);
  raw_cmd("G;");
  wait_raw("Do one of the following, first:", 3);
  raw_cmd("S;");
  wait_raw("Fault:0x01", 1);
  const auto step_rip = ReadPhysical<1>(vm, saved[1])[0];
  Check(step_rip > break_rip && step_rip - break_rip <= 15,
        "Single step did not advance the saved instruction pointer");

  std::this_thread::sleep_for(650ms);
  wait_raw("Fault:0x01", 1);
  snapshot("debugger-step");
  raw_cmd("G2;");
  wait_state(7, "Debugger did not resume the function and clear its breakpoints");
  snapshot("debugger-resumed");
  std::cout << "Debugger entry, breakpoint, single-step and resume passed\n";
  vm.ResetDeadline(120s);
  cmd("U0 (*bad_alloc)(I64 *)=&SysBadMAlloc;");
  cmd("(*bad_alloc)(0x1234);dr=8;");
  wait_raw("!!! Bad MAlloc:0000000000001234 !!!",0x32);
  snapshot("debugger-bad-alloc");
  raw_cmd("G;");
  wait_state(8,"SysBadMAlloc did not return from Panic");
  cmd("U0 (*bad_free)(I64 *)=&SysBadFree;");
  cmd("(*bad_free)(0x5678);dr=9;");
  wait_raw("!!! Bad Free:0000000000005678 !!!",0x32);
  snapshot("debugger-bad-free");
  raw_cmd("G;");
  wait_state(9,"SysBadFree did not return from Panic");
  std::cout<<"Heap diagnostics passed their addresses to Panic and resumed\n";
  vm.ResetDeadline(120s);
  cmd("U0 (*wp_old)(CTask *t)=gr.fp_wall_paper;");
  cmd("U0 GoodPaper(CTask *t){wp_delta=winmgr.updates-wp_start;"
      "gr.fp_wall_paper=wp_old;if(wp_old)(*wp_old)(t);}");
  cmd("U0 BadPaper(CTask *t){no_warn t;wp_start=winmgr.updates;"
      "gr.fp_wall_paper=&GoodPaper;throw('Wall');}");
  fault_address = wp[0];
  cmd("WinHorz(0,59);WinVert(2,45);WinToTop;");
  cmd("gr.fp_wall_paper=&BadPaper;");
  wait_raw("!!! Exception in WinMgr !!!", 0x32, true);
  Check(ReadPhysical<1>(vm, wp[1])[0]==UINT64_MAX,
        "The wallpaper ran another frame while the debugger was active");
  snapshot("debugger-wallpaper");
  raw_cmd("G;");
  wait([&](const Cells &) {
    return ReadPhysical<1>(vm, wp[1])[0]!=UINT64_MAX;
  }, "The wallpaper did not resume after the debugger");
  Check(!ReadPhysical<1>(vm, wp[1])[0], "The failed wallpaper counted as a frame");
  const auto resumed = ReadPhysical<1>(vm, wp[2])[0];
  wait([&](const Cells &) {
    return ReadPhysical<1>(vm, wp[2])[0]>resumed;
  }, "Window updates stopped after the wallpaper exception");
  std::cout << "A wallpaper exception entered the window manager debugger and discarded the frame\n";
}
