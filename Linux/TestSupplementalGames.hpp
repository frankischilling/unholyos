#pragma once

#include <initializer_list>

static void VerifyAfterEgypt(CCharacterGraphicsTest &test,const fs::path &boot_media)
{
  test.vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  std::string root="T:/Home/Supplemental/Sup1Games/AfterEgypt/";
  if (test.reference) {
    const char *media_dir=std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media_dir,"Set UNHOLYOS_SUPPLEMENTAL_MEDIA to the original disc directory");
    test.cmd("CBlkDev *aebd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.cmd("aebd->max_blk=4095;BlkDevAdd(aebd,,0,1);");
    test.enter_setup("Drv('B');");
    ChangeDVD(test.vm,fs::path(media_dir)/"TOS_Supplemental1.ISO.C");
    test.cmd("DskChg('T');\"        AE DISC DONE\\n\";");
    test.wait_text("AE DISC DONE");
    test.cmd("I64 ae_count=CopyTree(\"T:/Sup1Games/AfterEgypt\",\"B:/AfterEgypt\");");
    test.cmd("\"        AE COPY %d DONE\\n\",ae_count;");
    // Stock CopyTree counts both directories as well as the 24 files.
    test.wait_text("AE COPY 26 DONE");
    ChangeDVD(test.vm,boot_media);
    test.cmd("DskChg('T');\"        AE DVD DONE\\n\";");
    test.wait_text("AE DVD DONE");
    root="B:/AfterEgypt/";
  }
  test.cmd(R"(DocClear(,1);"        AE %X %X %X\n",Fs,&winmgr.updates,gr.dc;)");
  const auto [task,updates,dc]=test.addresses("AE ");
  (void)dc;
  const auto read=[&](uint64_t addr) {return ReadPhysical<1>(test.vm,addr)[0];};
  const auto animate=task+offsetof(CTask,animate_task),draw=task+offsetof(CTask,draw_it),
             settings=task+offsetof(CTask,next_settings),song=task+offsetof(CTask,song_task);
  const auto old_animate=read(animate),old_draw=read(draw),old_settings=read(settings),
             old_song=read(song),first=read(updates);
  test.cmd(R"(DocClear(,1);"        MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MOUSE ",{16,1,1});
  test.cmd("ExeFile(\""+root+"Run.HC.Z\");");
  test.wait([&](const auto &) {return read(draw)!=old_draw && read(animate)!=old_animate &&
                                     read(settings)!=old_settings && read(song)!=old_song;},
            "AfterEgypt did not compile its project and enter Camp",1800);
  const auto camp_update=read(updates);
  test.wait([&](const auto &) {return read(updates)>camp_update+1;},
            "AfterEgypt camp stopped refreshing",600);
  test.snapshot("AfterEgypt-camp");
  // A capture can land partway through a redraw. Locate the buttons in
  // order in one screen so that the click uses the same menu we checked.
  auto wait_menu=[&](std::initializer_list<std::string_view> buttons,const char *error) {
    return test.visible(test.wait([&](const auto &cells) {
      const auto screen=test.visible(cells);
      size_t pos=0;
      for (auto button:buttons) {
        pos=screen.find(button,pos);
        if (pos==std::string::npos)
          return false;
        pos+=button.size();
      }
      return true;
    },error));
  };
  auto turn=[&] {
    return wait_menu({"Break Camp","Hold Court","Quit"},"AfterEgypt turn menu is incomplete");
  };
  test.key("spc");
  auto menu=turn();
  test.snapshot("AfterEgypt-turn");
  test.click_cell(menu.find("Hold Court"),mouse);
  const auto court=wait_menu({"Show Mercy","Punish","Really Punish"},
                             "AfterEgypt court is missing its choices");
  test.snapshot("AfterEgypt-court");
  test.click_cell(court.find("Show Mercy"),mouse);
  test.wait([&](const auto &) {return read(draw)!=old_draw && read(animate)!=old_animate &&
                                     read(song)!=old_song;},
            "AfterEgypt did not start its next turn",600);
  const auto next_update=read(updates);
  test.wait([&](const auto &) {return read(updates)>next_update+1;},
            "AfterEgypt next camp stopped refreshing",600);
  test.key("spc");
  menu=turn();
  test.click_cell(menu.find("Quit"),mouse);
  test.wait([&](const auto &cells) {
    return read(animate)==old_animate && read(draw)==old_draw &&
           read(settings)==old_settings && read(song)==old_song &&
           test.visible(cells).find("AfterEgypt>")!=std::string::npos;
  },"AfterEgypt did not restore the terminal",600);
  Check(read(updates)>first,"AfterEgypt stopped updating");
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<"AfterEgypt ran its original project, rendered two camps, held court and restored the terminal\n";
}

static void VerifySupplementalGame(CCharacterGraphicsTest &test,std::string_view mode)
{
  test.vm.ResetDeadline(160s);
  const bool b17=mode.starts_with("--sup1-b17"),coach=mode.starts_with("--sup1-coach");
  const bool missile=mode.starts_with("--sup1-missile-defense");
  const bool rocks=mode.starts_with("--sup1-rocks"),chess=mode.starts_with("--sup1-chess");
  const bool dining=mode.starts_with("--sup1-dining-stars");
  const bool pilgrims=mode.starts_with("--sup1-pilgrims");
  const std::string name=b17 ? "B17" : coach ? "Coach" : missile ? "MissileDefense" :
      rocks ? "Rocks" : chess ? "Chess" : dining ? "DiningStars" :
      pilgrims ? "Pilgrims" : "Flappy";
  const auto relative=pilgrims ? name+"/"+name : name;
  const auto source=fs::path("Home/Supplemental/Sup1Games")/(relative+".HC");
  std::string path=std::string(dining || pilgrims ? "T:/Home/Supplemental/Sup1Games/" :
      "T:/Home/Sup1/Sup1Games/")+relative+".HC.Z";
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  if (test.reference) {
    test.cmd("CBlkDev *sgbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.cmd("sgbd->max_blk=511;BlkDevAdd(sgbd,,0,1);");
    const auto copy=[&](const fs::path &file,const std::string &dest) {
      test.cmd("DocClear(,1);");
      test.upload(fs::absolute(file),false,false);
      test.cmd("\"        Game copied %d\\n\",!!FileWrite(\""+dest+"\",cgprobe,"+
               std::to_string(fs::file_size(file))+ ");Free(cgprobe);");
      test.wait_text("Game copied 1");
    };
    path="B:/"+relative+".HC";
    if (pilgrims) {
      test.enter_setup(R"(DirMk("B:/Pilgrims");)");
      copy(source.parent_path()/"GrVectMap.HC","B:/Pilgrims/GrVectMap.HC");
      copy(source.parent_path()/"NewEngland.GR","B:/Pilgrims/NewEngland.GR.Z");
    }
    copy(source,path);
  }
  test.cmd(R"(DocClear(,1);"        GAME %X %X %X\n",Fs,&winmgr.updates,gr.dc;)");
  const auto [task,updates,dc]=test.addresses("GAME ");
  (void)dc;
  const auto read=[&](uint64_t addr) {return ReadPhysical<1>(test.vm,addr)[0];};
  const auto number=[&](uint64_t addr) {return std::bit_cast<double>(read(addr));};
  const auto animate=task+offsetof(CTask,animate_task),draw=task+offsetof(CTask,draw_it),
             settings=task+offsetof(CTask,next_settings),menu=task+offsetof(CTask,cur_menu),
             song=task+offsetof(CTask,song_task),ode_head=task+offsetof(CTask,next_ode);
  const auto old_animate=read(animate),old_draw=read(draw),old_settings=read(settings),
             old_menu=read(menu),old_song=read(song),old_ode=read(ode_head),first=read(updates);
  std::array<uint64_t,3> mouse{};
  if (dining) {
    test.cmd(R"(DocClear(,1);"        MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
    mouse=test.addresses("MOUSE ",{16,1,1});
  }
  if (mode.ends_with("-include")) {
    const auto old=pilgrims ? "Apps/Pilgrims/Run" : "Demo/Games/"+name;
    if (missile || pilgrims)
      // The popup macros end at the closing quote. ExePutS supplies
      // end of input where the interactive compiler asks for another line.
      test.cmd("ExePutS(\"#include \\\"::/TempleOS/"+old+"\\\"\");");
    else
      test.cmd("#include \"::/TempleOS/"+old+"\";");
  } else
    test.cmd("ExeFile(\""+path+"\");");
  if (missile || rocks) {
    test.wait_text("Write games, don't play them.");
    test.key("spc");
  }
  if (missile) {
    test.wait_text("Press '1', '2', or '3' to launch.");
    test.key("spc");
  }
  if (chess) {
    test.wait_text("WHITE is human?");
    test.key("spc");
    test.wait_text("BLACK is human?");
    test.key("spc");
  }
  if (pilgrims) {
    test.wait([&](const auto &cells) {
      return test.visible(cells).find("try 'z'")!=std::string::npos;
    },"Pilgrims did not initialize its map and display the introduction",1200);
    test.key("spc");
  }
  const auto global=[&](const char *sym) {return SpriteGameGlobal(test,task,sym);};
  uint64_t blueprint_draw=0;
  if (dining) {
    test.wait_text("Draw Floor Plan:");
    test.wait([&](const auto &) {return read(draw)!=old_draw;},
              "Dining Stars did not display its floor plan");
    blueprint_draw=read(draw);
    const auto walls=global("walls_head");
    Check(read(walls)==walls,"Dining Stars initial wall queue");
    const int64_t x=read(task+offsetof(CTask,pix_left))+
        read(task+offsetof(CTask,pix_width))/2;
    const int64_t y=read(task+offsetof(CTask,pix_top))+
        read(task+offsetof(CTask,pix_height))/2;
    test.move_pointer(x-32,y,mouse);
    test.pointer_button(true,mouse);
    test.move_pointer(x+32,y,mouse);
    test.pointer_button(false,mouse);
    test.wait([&](const auto &) {return read(walls)!=walls;},
              "Dining Stars did not retain the drawn wall");
    Check(read(read(walls))==walls,"Dining Stars wall queue has an unexpected entry");
    test.snapshot("DiningStars-blueprint");
    test.key("spc");
  }
  test.wait([&](const auto &) {return read(draw)!=old_draw && read(settings)!=old_settings &&
                                    (rocks ? read(ode_head)!=old_ode && read(song)!=old_song :
                                     chess ? read(menu)!=old_menu :
                                     dining ? read(draw)!=blueprint_draw && read(song)!=old_song &&
                                         read(animate)!=old_animate : read(animate)!=old_animate);},
            "Supplemental game did not install callbacks",400);
  if (b17) {
    const auto plane=global("plane"),bomb_in=global("bomb_in"),bombs=global("bombs");
    const auto x=number(plane);
    test.wait([&](const auto &) {return number(plane)>x+0.5;},"B17 plane did not move");
    test.key("left");
    test.wait([&](const auto &) {return std::abs(number(plane+32)-0.1)<0.00001;},
              "B17 did not respond to left key");
    Check(read(bomb_in)==0,"B17 initial bomb index");
    test.key("spc");
    test.wait([&](const auto &) {return read(bomb_in)==1;},"B17 did not release a bomb");
    Check(number(bombs+8)>0,"B17 bomb position was not initialized");
  } else if (coach) {
    const auto t0=global("t0"),ball_x=global("ball_x"),ball_y=global("ball_y");
    Check(number(t0)==0 && number(ball_x)==0 && number(ball_y)==0,"Coach initial ball state");
    test.key("spc");
    test.wait([&](const auto &) {return number(t0)>0;},"Coach did not swing");
    test.wait([&](const auto &) {return number(ball_x)>0;},"Coach did not animate its hit",400);
    test.key("ret");
    test.wait([&](const auto &) {return number(t0)==0;},"Coach did not restart");
  } else if (missile) {
    const auto ammo=global("ammo"),shots=global("s"),missiles=global("m");
    Check(read(ammo)==100,"Missile Defense initial ammunition");
    const auto before=read(missiles+8);
    test.wait([&](const auto &) {return read(missiles+8)!=before;},
              "Missile Defense did not advance its missiles");
    test.key("2");
    test.wait([&](const auto &) {return read(ammo)==99;},"Missile Defense did not fire");
    Check(int64_t(read(shots+32))>0,"Missile Defense shot did not initialize its countdown");
    test.key("ret");
    test.wait([&](const auto &) {return read(ammo)==100;},"Missile Defense did not restart");
  } else if (rocks) {
    const auto objs=read(global("objs")),state=read(global("o_state"));
    Check(test.in_memory(objs,40*256) && test.in_memory(state,48*256),"Rocks object buffers");
    const auto cargo_x=number(state+48);
    test.wait([&](const auto &) {return number(state+48)!=cargo_x;},"Rocks cargo did not move");
    test.key("b");
    test.wait([&](const auto &) {return read(objs)>>32==1;},"Rocks did not toggle its shield");
    test.key("b");
    test.wait([&](const auto &) {return read(objs)>>32==0;},"Rocks did not restore its shield");
    test.key("spc");
    test.wait([&](const auto &) {
      for (unsigned i=2;i<256;i++)
        if (read(objs+40*i)==(uint64_t(3)<<32|1)) return true;
      return false;
    },"Rocks did not spawn a shot");
  } else if (chess) {
    const auto state=global("cur_state"),cursor_x=global("cursor_x"),cursor_y=global("cursor_y");
    Check((read(state+184)&0xffff)==0x101,"Chess did not select both human players");
    Check(read(cursor_x)==3 && read(cursor_y)==3,"Chess initial cursor");
    test.key("right");
    test.wait([&](const auto &) {return read(cursor_y)==4;},"Chess did not move its cursor");
    test.key("left");
    test.wait([&](const auto &) {return read(cursor_y)==3;},"Chess did not return its cursor");
  } else if (dining) {
    const auto x=global("man_xx"),y=global("man_yy");
    Check(read(global("blueprint_width"))==64 && read(x)==1024 && read(y)==62*1024,
          "Dining Stars initial map and player position");
    const auto start=read(updates);
    test.wait([&](const auto &) {return read(updates)>start+1;},
              "Dining Stars did not finish its wall rendering jobs",600);
    test.key("up");
    test.wait([&](const auto &) {return read(x)==1536;},"Dining Stars did not move forward");
    Check(read(y)==62*1024,"Dining Stars changed the player's other coordinate");
    test.key("down");
    test.wait([&](const auto &) {return read(x)==1024;},"Dining Stars did not move backward");
  } else if (pilgrims) {
    const auto ship=global("ship"),scale=global("new_view_scale"),view=global("view_scale");
    Check(read(global("master_map")) && read(global("vm")) && number(scale)==1.0,
          "Pilgrims did not retain its bitmap and vector map");
    const auto x=number(ship);
    test.wait([&](const auto &) {return number(ship)<x;},"Pilgrims ship did not sail");
    test.key("z");
    test.wait([&](const auto &) {return number(scale)==1.5 && number(view)>1.0;},
              "Pilgrims did not zoom toward its new scale");
    test.key("shift-z");
    test.wait([&](const auto &) {return number(scale)==1.0;},"Pilgrims did not zoom out");
    test.key("ret");
    test.wait([&](const auto &) {return number(scale)==1.0 && number(view)==1.0;},
              "Pilgrims did not restore its view on restart");
  } else {
    const auto scroll=global("scroll_x"),y=global("y"),dy=global("dy");
    test.wait([&](const auto &) {return number(scroll)>1;},"Flappy did not scroll");
    const auto before=number(y);
    test.key("spc");
    test.wait([&](const auto &) {return number(dy)>0 || number(y)<before;},"Flappy did not flap");
    test.key("ret");
    test.wait([&](const auto &) {return number(scroll)<25;},"Flappy did not reset");
  }
  Check(read(updates)>first,"Supplemental game stopped updating");
  test.snapshot((name+"-play").c_str());
  test.key("esc");
  test.wait([&](const auto &cells) {
    return read(animate)==old_animate && read(draw)==old_draw &&
           read(settings)==old_settings && read(menu)==old_menu &&
           read(song)==old_song && read(ode_head)==old_ode &&
           test.visible(cells).find(pilgrims ? "Pilgrims>" : "Home>")!=std::string::npos;
  },"Supplemental game did not restore task settings",400);
  test.cmd("6*7;");
  test.wait_text("=42");
  if (b17 || coach || mode.starts_with("--sup1-flappy")) {
    test.cmd("DocClear(,1);CDC *sgdc=DCNew(640,480);");
    test.cmd("Init;DCFill(sgdc,WHITE);");
    if (b17) {
      test.cmd("plane.x=300;plane.y=180;DropBomb(Fs);");
      test.cmd("bombs[0].x=120;bombs[0].y=200;");
    } else if (!coach) {
      test.cmd("scroll_x=100;y=240;dy=0;");
      test.cmd("pipes[0].y=240-(Fs->pix_height>>1);");
      test.cmd("I64 sg_i;for(sg_i=1;sg_i<16;sg_i++) pipes[sg_i].x=1000;");
    }
    for (unsigned pose=0;pose<(b17 || coach ? 1U : 2U);pose++) {
      if (pose)
        test.cmd("y=330;game_over=FALSE;DCFill(sgdc,WHITE);");
      test.cmd("DrawIt(Fs,sgdc);");
      // Both poses use the same DC. Wait for this draw to finish before reading it.
      const auto marker="RASTER"+std::to_string(pose)+" ";
      test.cmd("\"        "+marker+R"(%X %X %X\n",sgdc->body,sgdc,&sgdc->collision_cnt;)");
      const auto raster=test.addresses(marker,{640*480,1,8});
      const auto image=CaptureCompilerMemory(test.vm,
          test.dir/(name+"-pose-"+std::to_string(pose)+".bin"),raster[0],640*480);
      uint64_t hash=14695981039346656037ULL;
      size_t pixels=0;
      for (auto c:image) {
        hash=(hash^c)*1099511628211ULL;
        pixels+=c!=WHITE;
      }
      std::cout<<name<<" pose "<<pose<<" "<<pixels<<" "<<std::hex<<hash<<std::dec
               <<" collisions "<<read(raster[2])<<'\n';
      // Captured by executing the same original game and pose on stock TempleOS 5.03.
      const uint64_t stock_hash=b17 ? 0x665cd4573fbde677ULL : coach ? 0xc5d80e74a23d3f9eULL :
          pose ? 0x9cf257fe09a307e1ULL : 0x8114e1c18443068cULL;
      const size_t stock_pixels=b17 ? 1270 : coach ? 463 : pose ? 8497 : 8860;
      Check(hash==stock_hash && pixels==stock_pixels && read(raster[2])==(pose ? 363U : 0U),
            "Supplemental game fixed pose differs from stock");
      if (!b17 && !coach)
        Check(bool(read(global("game_over"))&0xff)==bool(pose),"Flappy fixed-pose collision");
      test.cmd("DocClear(,1);");
    }
    test.cmd("DCDel(sgdc);");
  }
  std::cout<<name<<" ran unmodified, processed input and restored the terminal\n";
}
