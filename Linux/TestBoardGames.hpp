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

static void ScheduledFrameSetup(CCharacterGraphicsTest &test,bool profile,
                                std::array<uint64_t,3> &observations,
                                uint64_t &starts,std::array<uint64_t,2> &profiler)
{
  if (test.reference)
    test.upload("Linux/Fixtures/ScheduledFramesProbe.HC");
  else
    test.cmd(R"(ExeFile("::/Linux/Fixtures/ScheduledFramesProbe.HC");)");
  // Stock HolyC globals can hold old data until SFArm runs. Initialize
  // the counter before the host can poll it, even with queued input.
  test.cmd(R"(sf_mode=sf_count=0;"SFADDR %X %X %X\n",&sf_count,sf_times,sf_updates;)");
  observations=test.addresses("SFADDR ",{8,91*8,91*8});
  test.cmd(R"("SFSTART %X %X %X\n",sf_starts,&pf_array,&pf_buf_in_ptr;)");
  const auto fields=test.addresses("SFSTART ",{91*8,8,8});
  starts=fields[0];
  if (profile)
    profiler={fields[1],fields[2]};
}

static void ScheduledFrameReport(CCharacterGraphicsTest &test,const char *name,
                                 const std::array<uint64_t,3> &fields,
                                 uint64_t starts,uint64_t updates,
                                 const std::array<uint64_t,2> &prof)
{
  constexpr size_t count=91;
  // Poll the counter directly. Copying TextBase to a host file every
  // poll can stall the VM, especially across a mounted Windows drive.
  uint64_t first = 0;
  Clock::time_point start, finish;
  for (unsigned attempt = 0;; ++attempt) {
    Check(attempt < 1200, "Scheduled screen observation did not complete");
    const auto observed = ReadPhysical<1>(test.vm, fields[0])[0];
    Check(observed <= count, "Invalid scheduled frame count");
    if (observed == count) {
      finish = Clock::now();
      break;
    }
    if (observed && !first) {
      start = Clock::now();
      first = observed;
    }
    std::this_thread::sleep_for(30ms);
  }
  const auto capture=[&](uint64_t addr,const char *suffix) {
    return CaptureCompilerMemory(test.vm,test.dir/(std::string(name)+suffix),
                                 addr,count*sizeof(uint64_t));
  };
  const auto times=capture(fields[1],"-times.bin");
  const auto seq=capture(fields[2],"-updates.bin");
  const auto begin=capture(starts,"-starts.bin");
  const auto last=ReadLE(seq,(count-1)*8,8);
  test.wait([&](const auto &) {return ReadPhysical<1>(test.vm,updates)[0]>last;},
            "Last observed screen update did not complete");
  auto time=[](const auto &b,size_t i) {
    return std::bit_cast<double>(ReadLE(b,i*8,8));
  };
  std::array<double,count-1> intervals{};
  std::array<double,count> work{};
  unsigned late=0;
  for (size_t i=0;i<count;i++) {
    work[i]=(time(times,i)-time(begin,i))*1000;
    Check(std::isfinite(work[i]) && work[i]>=0,"Invalid screen work interval");
    if (i) {
      Check(ReadLE(seq,i*8,8)==ReadLE(seq,(i-1)*8,8)+1,
            "Scheduled observer skipped a window update");
      intervals[i-1]=(time(times,i)-time(times,i-1))*1000;
      Check(std::isfinite(intervals[i-1]) && intervals[i-1]>0,
            "Invalid scheduled frame interval");
      late+=intervals[i-1]>50;
    }
  }
  const auto fps=(count-1)/(time(times,count-1)-time(times,0));
  if (first && count - first >= count / 2) {
    const auto elapsed = std::chrono::duration<double>(finish - start).count();
    const auto guest = time(times, count - 1) - time(times, first - 1);
    std::cout << name << " host observed " << (count - first) / elapsed
              << " FPS over " << count - first << " intervals, guest/host time "
              << guest / elapsed << '\n';
  }
  std::ranges::sort(intervals);
  std::ranges::sort(work);
  std::cout<<name<<" scheduled "<<fps<<" FPS; frame ms p50 "
           <<intervals[44]<<" p95 "<<intervals[85]<<" max "<<intervals.back()
           <<"; >50ms "<<late<<"/90; pre-presentation work ms p50 "
           <<work[45]<<" p95 "<<work[86]<<'\n';
  if (prof[0]) {
    const auto size=ReadPhysical<1>(test.vm,prof[1])[0];
    const auto ptr=ReadPhysical<1>(test.vm,prof[0])[0];
    Check(size && size<1000000 && test.in_memory(ptr,size*8),
          "Missing scheduled profiler samples");
    CaptureCompilerMemory(test.vm,test.dir/(std::string(name)+"-profile.bin"),ptr,size*8);
    std::cout<<name<<" profiled "<<size<<" instruction samples\n";
  }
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
  const bool profile=std::getenv("SCHEDULED_PROFILE");
  const bool scheduled=profile || std::getenv("SCHEDULED_FRAMES");
  std::array<uint64_t,3> observations{};
  std::array<uint64_t,2> profiler{};
  uint64_t starts=0;
  if (scheduled) {
    test.vm.ResetDeadline(180s);
    ScheduledFrameSetup(test,profile,observations,starts,profiler);
    test.move_pointer(320,240,mouse);
    test.cmd("DocClear(,1);SFDesktopText;");
    test.wait_text("Scheduled desktop row 40");
    test.cmd(profile ? "SFArm(1,TRUE);" : "SFArm(1,FALSE);");
    ScheduledFrameReport(test,"desktop",observations,starts,updates,profiler);
    const auto start=Clock::now();
    test.vm.Hmp("sendkey 6 35");
    test.wait_text("T:/Home>6");
    std::cout<<"Desktop key-to-text "
             <<std::chrono::duration<double,std::milli>(Clock::now()-start).count()
             <<" ms\n";
    test.cmd("*7;");
    test.wait_text("=42");
    test.cmd(profile ? "SFArm(2,TRUE);" : "SFArm(2,FALSE);");
  }
  uint64_t focus=0;
  if (!guns) {
    test.cmd(R"("TCFOCUS %X %X %X\n",&sys_focus_task,Fs,&Fs->popup_task;)");
    focus=test.addresses("TCFOCUS ")[0];
  }
  const std::string path=guns ? "::/Demo/Games/BigGuns.HC" :
                                "::/Demo/Games/TreeCheckers.HC";
  test.cmd("ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  if (guns) {
    // The heading can appear a frame before the button.
    for (const auto *heading:{"I refuse to rip-off the original","The map scrolls."}) {
      size_t button=std::string::npos;
      test.wait([&](const auto &cells) {
        const auto screen=test.visible(cells);
        button=screen.find("OKAY");
        return screen.find(heading)!=std::string::npos && button!=std::string::npos;
      },"BigGuns instructions did not finish drawing");
      test.click_cell(button,mouse);
    }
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
    if (scheduled) {
      ScheduledFrameReport(test,"big-guns",observations,starts,updates,profiler);
      const auto active=read(SpriteGameGlobal(test,task,"active_map"));
      const auto maps=SpriteGameGlobal(test,task,"map_dcs");
      const auto map=read(maps+(active&1)*8);
      Check(test.in_memory(map,sizeof(CDC)),"Missing BigGuns map");
      const auto stride=ReadPhysical<1>(test.vm,map+offsetof(CDC,width_internal),'w')[0];
      const auto height=ReadPhysical<1>(test.vm,map+offsetof(CDC,height),'w')[0];
      const auto body=read(map+offsetof(CDC,body));
      Check(stride==2048 && height==456 && test.in_memory(body,stride*height),
            "Invalid BigGuns map dimensions");
      const auto raster=CaptureCompilerMemory(test.vm,test.dir/"big-guns-map.bin",
                                              body,stride*height);
      uint64_t hash=14695981039346656037ULL;
      for (auto pixel:raster)
        hash=(hash^pixel)*1099511628211ULL;
      Check(hash==0xd130910a2810f49ULL,
            "BigGuns map differs from the pinned DVD");
      std::cout<<"BigGuns map "<<stride<<'x'<<height<<" FNV "<<std::hex<<hash<<std::dec<<'\n';
    }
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
    if (scheduled) {
      ScheduledFrameReport(test,"tree-checkers",observations,starts,updates,profiler);
      const auto map=read(SpriteGameGlobal(test,task,"map_dc"));
      Check(test.in_memory(map,sizeof(CDC)),"Missing TreeCheckers map");
      const auto stride=ReadPhysical<1>(test.vm,map+offsetof(CDC,width_internal),'w')[0];
      const auto height=ReadPhysical<1>(test.vm,map+offsetof(CDC,height),'w')[0];
      const auto body=read(map+offsetof(CDC,body));
      Check(stride==640 && height>0 && height<=480 && test.in_memory(body,stride*height),
            "Invalid TreeCheckers map dimensions");
      const auto raster=CaptureCompilerMemory(test.vm,test.dir/"tree-checkers-map.bin",
                                              body,stride*height);
      uint64_t hash=14695981039346656037ULL;
      for (auto pixel:raster)
        hash=(hash^pixel)*1099511628211ULL;
      Check(hash==0xc6790e3a6a968265ULL,
            "TreeCheckers map differs from the pinned DVD");
      std::cout<<"TreeCheckers map "<<stride<<'x'<<height<<" FNV "<<std::hex<<hash<<std::dec<<'\n';
    }
    const auto king=ReadPhysical<3>(test.vm,u);
    const auto box=ReadPhysical<8>(test.vm,task+offsetof(CTask,pix_left));
    const auto x=int64_t(king[1]+box[0]+box[6]);
    const auto y=int64_t(king[2]+box[3]+box[7]);
    Check(x>0 && x<600 && y>0 && y<450,"TreeCheckers king is outside window");
    if (scheduled) {
      const auto show=SpriteGameGlobal(test,task,"show_start");
      test.move_pointer(x,y,mouse);
      // Exclude the clock row and the king/pointer at the left margin.
      // The blue link markers blink; sample the exact stock off phase
      // while player zero is still active, before the click changes it.
      Check(x<64,"TreeCheckers cursor is outside the raster exclusion");
      test.wait([&](const auto &) {
        test.snapshot("tree-checkers-stock-raster");
        const auto pixels=ReadVGA(test.dir/"tree-checkers-stock-raster.ppm");
        uint64_t hash=14695981039346656037ULL;
        for (size_t y=8;y<480;y++)
          for (size_t i=(y*640+64)*3;i<(y+1)*640*3;i++)
            hash=(hash^pixels[i])*1099511628211ULL;
        return hash==0x11b699a32afa4482ULL;
      },"TreeCheckers board raster did not match the stock blink-off phase",120);
      std::cout<<"TreeCheckers matched the stock board raster\n";
      test.pointer_button(true,mouse);
      test.wait([&](const auto &) {return ReadPhysical<1>(test.vm,show,'b')[0]!=0;},
                "TreeCheckers did not process the press");
      const auto start=Clock::now();
      MouseButton(test.vm,"left",false);
      test.wait([&](const auto &) {return read(player)==1;},
                "TreeCheckers did not process the release",600);
      std::cout<<"TreeCheckers release-to-turn "
               <<std::chrono::duration<double,std::milli>(Clock::now()-start).count()
               <<" ms\n";
    } else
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
  if (scheduled) {
    test.cmd(R"(SFRestore;"SF restored %d\n",gr.fp_final_scrn_update==sf_old_final;)");
    test.wait_text("SF restored 1");
  }
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<(guns ? "BigGuns fired and updated its shot" :
                    "TreeCheckers completed a turn")
           <<" and restored the task settings\n";
}
