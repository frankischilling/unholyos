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
  const std::string path=guns ? "::/Demo/Games/BigGuns.HC" :
                                "::/Demo/Games/TreeCheckers.HC";
  test.cmd("ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  if (guns) {
    auto cells=test.wait_text("I refuse to rip-off the original");
    test.click_cell(test.visible(cells).find("OKAY"),mouse);
    cells=test.wait_text("The map scrolls.");
    test.click_cell(test.visible(cells).find("OKAY"),mouse);
  } else {
    auto cells=test.wait_text("Size");
    const auto screen=test.visible(cells);
    auto index=screen.find("Size");
    const auto column=index%81;
    index+=81;
    test.wait([&](const auto &c) {
      const auto v=test.visible(c);
      return v.find("Size")!=std::string::npos &&
             v.find("5",index)!=std::string::npos;
    },"TreeCheckers did not show its size chooser");
    // The size menu uses one line per number; click the row displaying 5.
    const auto text=test.visible(test.capture());
    for (size_t row=index/81;row<60;row++) {
      auto line=std::string_view(text).substr(row*81,80);
      auto five=line.find('5',column>10 ? column-10 : 0);
      if (five!=std::string::npos && five<column+16) {
        test.click_cell(row*81+five,mouse);
        break;
      }
    }
    cells=test.wait_text("Step on the link mid points.");
    test.click_cell(test.visible(cells).find("OKAY"),mouse);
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
