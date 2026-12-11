#pragma once

static void VerifyFlapBat(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  test.enter_setup("CBlkDev *fb=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("fb->max_blk=511;BlkDevAdd(fb,,FALSE,TRUE);");
  test.enter_setup("CDoc *fbsaved=sys_registry_doc;");
  test.enter_setup(R"(sys_registry_doc=DocNew("B:/FlapRegistry.HC.Z");)");
  test.enter_setup(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MOUSE ",{16,1,1});
  test.enter_setup(R"("GAME %X %X %X\n",Fs,&winmgr.updates,&Fs->draw_it;)");
  const auto [task,updates,draw]=test.addresses("GAME ");
  const auto read=[&](uint64_t addr) {return ReadPhysical<1>(test.vm,addr)[0];};
  const auto settings=task+offsetof(CTask,next_settings);
  const auto menu=task+offsetof(CTask,cur_menu);
  const auto song=task+offsetof(CTask,song_task);
  const auto animate=task+offsetof(CTask,animate_task);
  const auto old_draw=read(draw),old_settings=read(settings),old_menu=read(menu),
             old_song=read(song),old_animate=read(animate);
  const std::string path="::/Demo/Games/FlapBat.HC";
  test.cmd("ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  test.wait_text("Hold down to glide.");
  test.click_cell(test.visible(test.wait_text("OKAY")).find("OKAY"),mouse);
  test.wait([&](const auto &) {
    return read(draw)!=old_draw && read(settings)!=old_settings &&
           read(menu)!=old_menu && read(song)!=old_song && read(animate)!=old_animate;
  },"FlapBat did not start",600);
  const auto first=read(updates);
  const auto phase=SpriteGameGlobal(test,task,"flap_phase");
  const auto delta=SpriteGameGlobal(test,task,"delta_phase");
  const auto pos=SpriteGameGlobal(test,task,"frame_x");
  const auto x=read(pos);
  test.wait([&](const auto &) {return read(pos)!=x;},"FlapBat did not animate",600);
  std::this_thread::sleep_for(1000ms);
  test.key("spc",500ms);
  test.wait([&](const auto &) {return std::bit_cast<double>(read(delta))>0;},
            "FlapBat did not process space release",600);
  test.wait([&](const auto &) {return std::bit_cast<double>(read(phase))>0.1;},
            "FlapBat did not raise its wings",600);
  Check(read(updates)>first,"FlapBat stopped updating the window");
  test.snapshot("flap-bat");
  test.key("esc");
  test.wait([&](const auto &cells) {
    return read(draw)==old_draw && read(settings)==old_settings &&
           read(menu)==old_menu && read(song)==old_song &&
           read(animate)==old_animate &&
           test.visible(cells).find("T:/Home>")!=std::string::npos;
  },"FlapBat did not restore the terminal",600);
  test.cmd("DocDel(sys_registry_doc);sys_registry_doc=fbsaved;");
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<"FlapBat processed its wings and restored the task settings\n";
}

static void VerifyBoardGame(CCharacterGraphicsTest &test,bool guns)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  test.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MOUSE ",{16,1,1});
  test.cmd(R"("GAME %X %X %X\n",Fs,&winmgr.updates,&Fs->draw_it;)");
  const auto [task,updates,draw]=test.addresses("GAME ");
  const auto read=[&](uint64_t addr) {return ReadPhysical<1>(test.vm,addr)[0];};
  const auto settings=task+offsetof(CTask,next_settings);
  const auto menu=task+offsetof(CTask,cur_menu);
  const auto ode_head=task+offsetof(CTask,next_ode);
  const auto old_draw=read(draw),old_settings=read(settings),old_menu=read(menu),
             old_ode=read(ode_head);
  uint64_t focus=0;
  if (!guns) {
    test.cmd(R"("TCFOCUS %X %X %X\n",&sys_focus_task,Fs,&Fs->popup_task;)");
    focus=test.addresses("TCFOCUS ")[0];
  }
  const std::string path=guns ? "::/Demo/Games/BigGuns.HC" :
                                "::/Demo/Games/TreeCheckers.HC";
  test.cmd("ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  if (guns) {
    auto cells=test.wait_text("I refuse to rip-off the original");
    test.click_cell(test.visible(cells).find("OKAY"),mouse);
    cells=test.wait_text("The map scrolls.");
    test.click_cell(test.visible(cells).find("OKAY"),mouse);
  } else {
    // The popup can become visible while DocEd is still arranging its window.
    // Read the focused popup's actual selection once it is waiting for input.
    const auto popup_slot=task+offsetof(CTask,popup_task);
    const auto selected=[&] {
      const auto popup=read(popup_slot);
      if (!test.in_memory(popup,sizeof(CTask)) || read(focus)!=popup ||
          !(read(popup+offsetof(CTask,task_flags))&TASKF_AWAITING_MSG))
        return uint64_t{0};
      const auto doc=read(popup+offsetof(CTask,put_doc));
      if (!test.in_memory(doc,sizeof(CDoc)) ||
          read(doc+offsetof(CDoc,desc))!=0x756E654D)
        return uint64_t{0};
      const auto entry=read(doc+offsetof(CDoc,cur_entry));
      if (!test.in_memory(entry,sizeof(CDocEntryBase)) || entry==doc)
        return uint64_t{0};
      const auto tag=read(entry+offsetof(CDocEntryBase,tag));
      return test.in_memory(tag,8) ? read(tag) : uint64_t{0};
    };
    int size=0;
    test.wait([&](const auto &cells) {
      const auto tag=selected()&0xFFFF;
      if (test.visible(cells).find("Size")==std::string::npos ||
          tag<'1' || tag>'9')
        return false;
      size=int(tag-'0');
      return true;
    },"TreeCheckers size chooser did not become ready",600);
    while (size!=5) {
      const int next=size+(size<5 ? 1 : -1);
      test.key(size<5 ? "down" : "up");
      test.wait([&](const auto &) {return (selected()&0xFFFF)==uint64_t('0'+next);},
                "TreeCheckers size chooser did not advance its selection",600);
      size=next;
    }
    test.key("spc");
    test.wait([&](const auto &cells) {
      const auto screen=test.visible(cells);
      return screen.find("Step on the link mid points.")!=std::string::npos &&
             screen.find("OKAY")!=std::string::npos &&
             (selected()&0xFFFFFFFFFFULL)==0x59414B4FULL;
    },"TreeCheckers instructions did not become ready",600);
    test.key("spc");
  }
  test.wait([&](const auto &) {
    return read(draw)!=old_draw && read(settings)!=old_settings &&
           read(menu)!=old_menu && (!guns || read(ode_head)!=old_ode);
  },"Original game did not start",600);
  const auto first=read(updates);
  if (guns) {
    const auto recoil=SpriteGameGlobal(test,task,"gun_recoil");
    const auto ode=read(ode_head);
    const auto mass_head=ode+offsetof(CMathODE,next_mass);
    test.key("left");
    test.key("left");
    test.key("spc");
    test.wait([&](const auto &) {return read(mass_head)!=mass_head;},
              "BigGuns did not create a shot",600);
    const auto shot=read(mass_head);
    const auto x=ReadPhysical<1>(test.vm,shot+offsetof(CMass,saved_state))[0];
    test.wait([&](const auto &) {
      return read(mass_head)!=shot ||
             ReadPhysical<1>(test.vm,shot+offsetof(CMass,saved_state))[0]!=x;
    },"BigGuns shot did not advance",600);
    test.wait([&](const auto &) {return !read(recoil);},
              "BigGuns recoil did not end",600);
  } else {
    const auto player=SpriteGameGlobal(test,task,"cur_player");
    const auto u=SpriteGameGlobal(test,task,"u");
    const auto alive=SpriteGameGlobal(test,task,"num_alive");
    Check(ReadPhysical<2>(test.vm,alive)==std::array<uint64_t,2>{16,16},
          "TreeCheckers did not start with size 5");
    const auto king=ReadPhysical<3>(test.vm,u);
    const auto box=ReadPhysical<8>(test.vm,task+offsetof(CTask,pix_left));
    const auto x=int64_t(king[1]+box[0]+box[6]);
    const auto y=int64_t(king[2]+box[3]+box[7]);
    Check(x>0 && x<600 && y>0 && y<450,"TreeCheckers king is outside window");
    test.click_pixel(x,y,mouse);
    test.wait([&](const auto &) {return read(player)==1;},
              "TreeCheckers did not pass the turn",600);
  }
  Check(read(updates)>first,"Original game stopped updating");
  test.snapshot(guns ? "big-guns" : "tree-checkers");
  test.key("esc");
  test.wait([&](const auto &cells) {
    return read(draw)==old_draw && read(settings)==old_settings &&
           read(menu)==old_menu && read(ode_head)==old_ode &&
           test.visible(cells).find("T:/Home>")!=std::string::npos;
  },"Original game did not restore the terminal",600);
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<(guns ? "BigGuns fired and updated its shot" :
                    "TreeCheckers completed a turn")
           <<" and restored the task settings\n";
}
