#pragma once

static void VerifyTitaniumAsset(CCharacterGraphicsTest &test)
{
  const auto source=FileRead("Apps/Titanium/Titanium.HC");
  constexpr size_t header=offsetof(CDocBin,data)-offsetof(CDocBin,num);
  const auto nul=std::find(source.begin(),source.end(),0);
  Check(nul!=source.end(),"Missing original Titanium DolDoc bins");
  std::array<size_t,2> frames{};
  for (size_t pos=size_t(nul-source.begin())+1;pos+header<=source.size();) {
    const auto num=ReadLE(source,pos,4),size=ReadLE(source,pos+8,4);
    pos+=header;
    Check(size<=source.size()-pos,"Truncated Titanium DolDoc bin");
    if (num==8 || num==9) {
      Check(size==4042 && (source[pos]&0x7F)==24 &&
            ReadLE(source,pos+1,4)==112 && ReadLE(source,pos+5,4)==168 &&
            source[pos+size-1]==(num==8 ? 0 : 0x38),
            "Original Titanium mesh frame bytes differ from pinned DVD");
      frames[num-8]=pos;
    }
    pos+=size;
  }
  Check(frames[0] && frames[1],"Missing original Titanium mesh frames");
  test.enter_setup("I64 tasz;U8 *ta;");
  test.cmd(R"(ta=FileRead("T:/Apps/Titanium/Titanium.HC",&tasz);"        TA read %d DONE\n",!!ta;)");
  test.wait_text("TA read 1 DONE");
  test.cmd(R"("        TAS %X %X %X\n",ta,tasz,Fs;)");
  const auto [address,size,task]=test.addresses("TAS ",{1,1,1});
  Check(task && size==source.size() && test.in_memory(address,size) &&
        CaptureCompilerMemory(test.vm,test.dir/"Titanium.HC",address,size)==source,
        "Guest Titanium source bytes differ from pinned DVD");
  // At t>=0.5, SpriteInterpolate sizes the valid second frame. The malformed
  // first frame then reaches its nonzero end byte and raises Graphics.
  test.enter_setup("Bool tabad=FALSE;U8 *taout;");
  test.cmd("try{taout=SpriteInterpolate(0.75,ta+"+std::to_string(frames[1])+",ta+"+
           std::to_string(frames[0])+");Free(taout);}catch{tabad=Fs->except_ch=='Graphics';Fs->catch_except=TRUE;}");
  test.cmd(R"("        Titanium malformed frame %d DONE\n",tabad;Free(ta);)");
  test.wait_text("Titanium malformed frame 1 DONE");
  std::cout<<"Original Titanium frame 9 raised Graphics during interpolation\n";
}

static void VerifyOriginalApp(CCharacterGraphicsTest &test,std::string_view mode)
{
  test.vm.ResetDeadline(240s);
  const bool keep=mode.starts_with("--keep-away");
  const bool titanium=mode.starts_with("--titanium");
  const std::string app=keep ? "KeepAway" : titanium ? "Titanium" : "X-Caliber";
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  if (titanium) {
    VerifyTitaniumAsset(test);
    test.cmd("DocClear(,1);Seed(12345);");
  }
  test.setup_ram_disk("agbd", 'B', 511);
  test.enter_setup("CDoc *agsaved=sys_registry_doc;");
  test.enter_setup(R"(sys_registry_doc=DocNew("B:/AppGameRegistry.HC.Z");)");
  test.enter_setup(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MOUSE ",{16,1,1});
  test.enter_setup(R"("GAME %X %X %X\n",Fs,&winmgr.updates,&Fs->draw_it;)");
  const auto [task,updates,draw]=test.addresses("GAME ");
  uint64_t keys=0;
  if (!keep && !titanium) {
    test.enter_setup(R"("KEYS %X %X %X\n",kbd.down_bitmap,&kbd.cnt,&kbd.scan_code;)");
    keys=test.addresses("KEYS ",{32,8,8})[0];
  }
  const auto read=[&](uint64_t addr) {return ReadPhysical<1>(test.vm,addr)[0];};
  const auto number=[&](uint64_t addr) {return std::bit_cast<double>(read(addr));};
  const auto byte=[&](uint64_t addr) {return ReadPhysical<1>(test.vm,addr,'b')[0];};
  const auto global=[&](const char *name) {return SpriteGameGlobal(test,task,name);};
  const auto settings=task+offsetof(CTask,next_settings);
  const auto menu=task+offsetof(CTask,cur_menu);
  const auto animate=task+offsetof(CTask,animate_task);
  const auto song=task+offsetof(CTask,song_task);
  const auto ode=task+offsetof(CTask,next_ode);
  const auto ctrl=task+offsetof(CTask,next_ctrl);
  const auto last_ctrl=task+offsetof(CTask,last_ctrl);
  const auto popup=task+offsetof(CTask,popup_task);
  const auto old_draw=read(draw),old_settings=read(settings),old_menu=read(menu),
             old_animate=read(animate),old_song=read(song),old_ode=read(ode),
             old_ctrl=read(ctrl),old_last_ctrl=read(last_ctrl);
  const auto first=read(updates);
  uint64_t game_over=0;
  test.cmd("ExeFile(\"T:/Apps/"+app+"/Run.HC"+(test.reference ? ".Z" : "")+"\");");
  if (keep || !titanium) {
    test.wait_text(keep ? "Right-Click" : "Face away from Sun in solar storm.");
    const auto cells=test.wait_text("OKAY");
    test.click_cell(test.visible(cells).find("OKAY"),mouse);
    test.wait([&](const auto &) {return !read(popup);},
              "Original application popup did not close",600);
  } else {
    test.wait_text("PRESS A KEY");
    test.key("spc");
  }
  test.wait([&](const auto &) {
    return read(draw)!=old_draw && read(settings)!=old_settings &&
           read(menu)!=old_menu &&
           (!keep || read(animate)!=old_animate) &&
           (keep || titanium || (read(ode)!=old_ode &&
                                 (read(ctrl)!=old_ctrl || read(last_ctrl)!=old_last_ctrl)));
  },"Original application did not enter gameplay",1000);
  if (keep) {
    // Obj starts with its team, x, y, z and three velocity words.
    const auto human=read(global("human"));
    Check(test.in_memory(human,56),"Missing KeepAway player");
    const auto before=number(human+8);
    test.move_pointer(100,100,mouse);
    test.wait([&](const auto &) {
      return std::abs(number(human+8)-before)>4.0;
    },"KeepAway did not move the player",800);
    test.pointer_button(true,mouse,true);
    test.wait([&](const auto &) {return number(human+24)>4.0;},
              "KeepAway did not jump",800);
    test.pointer_button(false,mouse,true);
    std::cout<<"KeepAway followed the mouse and jumped\n";
  } else if (titanium) {
    const auto x=global("x"),dx=global("dx"),passes=global("main_loop_pass"),
               bullets=global("bullets_fired");
    const auto initial=read(passes);
    test.wait([&](const auto &) {return read(passes)>initial+1;},
              "Titanium did not advance its main loop",800);
    for (const auto *direction:{"right","left"}) {
      const int64_t sign=std::string_view(direction)=="right" ? 1 : -1;
      const auto before=int64_t(read(x));
      const auto fired=read(bullets);
      KeyboardKey(test.vm,"spc",true);
      KeyboardKey(test.vm,direction,true);
      test.wait([&](const auto &) {
        return int64_t(read(dx))==sign*2 &&
               sign*(int64_t(read(x))-before)>=4 && read(bullets)>fired;
      },"Titanium did not fire while steering",800);
      KeyboardKey(test.vm,direction,false);
      KeyboardKey(test.vm,"spc",false);
      test.wait([&](const auto &) {return read(dx)==0;},
                "Titanium did not stop steering",800);
    }
    std::cout<<"Titanium fired while steering in both directions\n";
  } else {
    game_over=global("game_over");
    const auto level_message=global("show_level_msg"),panel=global("ctrl_panel"),
               thrust=global("human_t_right"),human_ptr=global("human");
    const auto pressed=[&](unsigned sc) {
      return (ReadPhysical<1>(test.vm,keys+4*(sc/32),'w')[0]>>(sc%32))&1;
    };
    const auto start_level=[&] {
      test.wait([&](const auto &) {return !byte(game_over) && byte(level_message);},
                "X-Caliber did not reach its first level",800);
      test.key("spc");
      test.wait([&](const auto &) {return !byte(level_message);},
                "X-Caliber did not start its first level",800);
    };
    start_level();
    const auto radius=read(panel),fuse=read(panel+8);
    bool shift_down=false;
    const auto shift=[&](bool down) {
      if (shift_down!=down) {
        KeyboardKey(test.vm,"shift",down);
        shift_down=down;
        test.wait([&](const auto &) {return bool(pressed(SC_SHIFT))==down;},
                  down ? "X-Caliber did not receive Shift" :
                         "X-Caliber did not release Shift",800);
      }
    };
    unsigned restarts=0;
    const auto live=[&] {
      // XCaliber calls ScanChar rather than processing arrow messages after
      // CheckDamage sets game_over. Enter starts a new ship and retains the
      // control panel values. Only retry controls after an observed death.
      while (byte(game_over)) {
        Check(restarts++<3,"X-Caliber repeatedly ended before controls could be tested");
        shift(false);
        std::cout<<"X-Caliber game ended; restarting for remaining controls\n";
        test.key("ret");
        // The initial OKAY leaves the one-time warning unchecked, so
        // InitLevel displays it again when a new game starts.
        test.wait_text("Face away from Sun in solar storm.");
        const auto cells=test.wait_text("OKAY");
        test.click_cell(test.visible(cells).find("OKAY"),mouse);
        test.wait([&](const auto &) {return !read(popup);},
                  "X-Caliber restart popup did not close",600);
        start_level();
      }
    };
    const auto wait_live=[&](auto predicate,const char *message) {
      bool ready=false;
      test.wait([&](const auto &) {
        ready=predicate();
        return ready || byte(game_over);
      },message,800);
      return ready;
    };
    const auto change=[&](const char *key,unsigned sc,uint64_t addr,uint64_t expected) {
      for (;;) {
        live();
        shift(true);
        KeyboardKey(test.vm,key,true);
        test.wait([&](const auto &) {return pressed(sc);},
                  "X-Caliber did not receive the arrow press",800);
        KeyboardKey(test.vm,key,false);
        test.wait([&](const auto &) {return !pressed(sc);},
                  "X-Caliber did not release the arrow key",800);
        if (wait_live([&] {return read(addr)==expected;},
                      "X-Caliber did not apply the shifted arrow press"))
          return;
        Check(read(addr)==expected-2,"X-Caliber changed a control by an unexpected amount");
      }
    };
    // XCaliber consumes queued key-down messages between game updates. Wait
    // for each change before sending the next arrow, with Shift held throughout.
    for (unsigned i=0;i<5;i++) {
      change("up",SC_CURSOR_UP,panel,radius+2*(i+1));
      change("right",SC_CURSOR_RIGHT,panel+8,fuse+2*(i+1));
    }
    shift(false);
    Check(read(panel)==radius+10 && read(panel+8)==fuse+10,
          "X-Caliber did not change the shot radius and fuse");
    for (;;) {
      live();
      KeyboardKey(test.vm,"right",true);
      const bool applied=wait_live([&] {return pressed(SC_CURSOR_RIGHT) && number(thrust)==200.0;},
                                   "X-Caliber did not apply right thrust");
      KeyboardKey(test.vm,"right",false);
      test.wait([&](const auto &) {return !pressed(SC_CURSOR_RIGHT);},
                "X-Caliber did not release the right arrow key",800);
      if (applied && wait_live([&] {return number(thrust)==0.0;},
                               "X-Caliber did not release right thrust"))
        break;
    }
    // Ship has five leading words, eight MyMass records, sixteen MySpring
    // records, then fire_rate and reload_timeout (X-Caliber.HC).
    constexpr size_t reload_offset=5*8+8*(sizeof(CMass)+4*8+1)+
                                     16*(sizeof(CSpring)+2*8)+8;
    for (;;) {
      live();
      const auto human=read(human_ptr);
      Check(test.in_memory(human,reload_offset+8),"Missing X-Caliber ship");
      Check(number(human+reload_offset-8)==25.0,"X-Caliber ship fire rate differs from source");
      const auto reload=read(human+reload_offset);
      test.key("spc");
      if (wait_live([&] {return read(human+reload_offset)!=reload;},
                    "X-Caliber did not fire its human ship"))
        break;
    }
    std::cout<<"X-Caliber changed its control panel, thrust and fired\n";
  }
  Check(read(updates)>first && read(draw)!=old_draw,
        "Original application stopped updating its window");
  test.snapshot(app.c_str());
  const auto game_draw=read(draw),game_ode=read(ode);
  uint64_t death_frame=0;
  bool sent_after_death=false;
  test.key("esc");
  test.wait([&](const auto &cells) {
    // X-Caliber can read Esc in ScanMsg, lose the ship in CheckDamage
    // and replace ch with ScanChar in the same frame. Only send another
    // Esc if the same game is still drawing its game-over screen.
    if (game_over && !sent_after_death && game_draw!=old_draw &&
        read(draw)==game_draw && read(ode)==game_ode && byte(game_over)) {
      if (!death_frame)
        death_frame=read(updates);
      else if (read(updates)>=death_frame+8) {
        std::cout<<"X-Caliber still active after death, exiting with ScanChar\n";
        test.key("esc");
        sent_after_death=true;
      }
    }
    return read(draw)==old_draw && read(settings)==old_settings &&
           read(menu)==old_menu && read(animate)==old_animate &&
           read(song)==old_song && read(ode)==old_ode &&
           read(ctrl)==old_ctrl && read(last_ctrl)==old_last_ctrl &&
           test.visible(cells).find("T:/Apps/"+app+">")!=std::string::npos;
  },"Original application did not restore task state",800);
  test.cmd("Cd(\"T:/Home\");");
  test.cmd(R"(U8 *agbody=FileRead("B:/AppGameRegistry.HC.Z");)");
  const auto entry=keep ? "best_score0=" : "best_score=";
  test.cmd("\"        App saved %d DONE\\n\",agbody && !!StrMatch(\""+
           std::string(entry)+"\",agbody);");
  test.wait_text("App saved 1 DONE");
  test.cmd("Free(agbody);DocDel(sys_registry_doc);sys_registry_doc=agsaved;");
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<app<<" saved its score and restored the terminal\n";
}
