#pragma once

static void VerifyToTheFront(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.enter_setup(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MOUSE ",{16,1,1});
  test.enter_setup(R"("GAME %X %X %X\n",Fs,&winmgr.updates,&Fs->draw_it;)");
  const auto [task,updates,draw]=test.addresses("GAME ");
  const auto read=[&](uint64_t addr) {return ReadPhysical<1>(test.vm,addr)[0];};
  const auto number=[&](uint64_t addr) {return std::bit_cast<double>(read(addr));};
  const auto global=[&](const char *name) {return SpriteGameGlobal(test,task,name);};
  const auto settings=task+offsetof(CTask,next_settings);
  const auto menu=task+offsetof(CTask,cur_menu);
  const auto end_cb=task+offsetof(CTask,task_end_cb);
  const auto popup=task+offsetof(CTask,popup_task);
  const auto old_draw=read(draw),old_settings=read(settings),old_menu=read(menu),
             old_end=read(end_cb);
  const bool profile=std::getenv("SCHEDULED_PROFILE");
  const bool los=std::getenv("SCHEDULED_LOS");
  const bool scheduled=profile || los || std::getenv("SCHEDULED_FRAMES");
  std::array<uint64_t,3> observations{};
  std::array<uint64_t,2> profiler{};
  uint64_t starts=0;
  if (scheduled) {
    if (test.reference)
      test.upload("Linux/Fixtures/ScheduledFramesProbe.HC");
    else
      test.cmd(R"(ExeFile("::/Linux/Fixtures/ScheduledFramesProbe.HC");)");
    test.cmd(R"("SFADDR %X %X %X\n",&sf_count,sf_times,sf_updates;)");
    observations=test.addresses("SFADDR ",{8,91*8,91*8});
    test.cmd(R"("SFSTART %X %X %X\n",sf_starts,&pf_array,&pf_buf_in_ptr;)");
    const auto fields=test.addresses("SFSTART ",{91*8,8,8});
    starts=fields[0];
    if (profile)
      profiler={fields[1],fields[2]};
    test.move_pointer(320,240,mouse);
    test.cmd("SFArm("+std::string(los ? "3" : "2")+","+
             (profile ? "TRUE);" : "FALSE);"));
  }
  test.cmd(test.reference ? R"(ExeFile("T:/Apps/ToTheFront/Run.HC.Z");)" :
                            R"(ExeFile("T:/Apps/ToTheFront/Run.HC");)");
  test.wait_text("GameSeed(0x");
  // OSTestSuite accepts the seed prompt. Set a reproducible value instead.
  test.type("12345");
  test.key("ret");
  for (unsigned player=1;player<=2;player++) {
    test.wait_text("Player "+std::to_string(player)+" Type");
    const auto cells=test.wait_text("Human");
    test.click_cell(test.visible(cells).find("Human"),mouse);
  }
  test.wait_text("to move or fire units.");
  const auto cells=test.wait_text("OKAY");
  test.click_cell(test.visible(cells).find("OKAY"),mouse);
  test.wait([&](const auto &) {
    return read(draw)!=old_draw && read(settings)!=old_settings &&
           read(menu)!=old_menu && read(end_cb)!=old_end && !read(popup);
  },"ToTheFront did not enter gameplay",1200);
  const auto phase=global("phase"),turn=global("turn"),player=global("cur_player"),
             view=global("view_player"),map=read(global("map_dc"));
  test.wait([&](const auto &) {return read(turn)==1 && read(phase)==0 && read(player)==0;},
            "ToTheFront did not start its first turn",1200);
  if (scheduled) {
    if (los) {
      test.move_pointer(320,240,mouse);
      KeyboardKey(test.vm,"shift",true);
    }
    ScheduledFrameReport(test,los ? "to-the-front-los" : "to-the-front",
                         observations,starts,updates,profiler);
    if (los) {
      test.snapshot("to-the-front-los");
      KeyboardKey(test.vm,"shift",false);
    }
  }
  const auto alive=global("alive_cnt");
  std::cout<<"ToTheFront initial "<<read(alive)<<" "<<read(alive+8)
           <<" player "<<read(player)<<std::endl;
  Check(read(alive)==32 && read(alive+8)==32 && read(player)==0,
        "ToTheFront initial unit counts or turn differ");
  const auto dimensions=ReadPhysical<2>(test.vm,map+offsetof(CDC,width));
  const auto width=uint32_t(dimensions[0]),stride=uint32_t(dimensions[0]>>32),
             height=uint32_t(dimensions[1]);
  Check(width==640 && height==464 && stride>=width && stride<=1024,
        "ToTheFront map extent differs");
  const auto body=read(map+offsetof(CDC,body));
  Check(test.in_memory(body,size_t(stride)*height),"Invalid ToTheFront map bitmap");
  const auto image=CaptureCompilerMemory(test.vm,test.dir/"ttf-map.bin",body,
                                         size_t(stride)*height);
  std::array<size_t,16> colors{};
  uint64_t hash=14695981039346656037ULL;
  for (uint32_t y=0;y<height;y++)
    for (uint32_t x=0;x<width;x++) {
      const auto c=image[y*stride+x];
      if (c<colors.size()) colors[c]++;
      hash=(hash^c)*1099511628211ULL;
    }
  std::cout<<"ToTheFront map "<<std::hex<<hash<<std::dec;
  for (auto n:colors) std::cout<<" "<<n;
  std::cout<<std::endl;
  Check(colors[BLACK]>1000 && colors[LTGREEN]>1000 && colors[GREEN]>1000 &&
        colors[DKGRAY]>1000 && colors[RED]>100 && colors[BLUE]>100,
        "ToTheFront map is missing terrain, roads or rivers");
  Check(hash==0x88DABE733466F129ULL,"ToTheFront seeded map differs from stock");
  const auto rows=int64_t(read(global("map_rows"))),
             cols=int64_t(read(global("map_cols")));
  Check(rows>10 && rows<64 && cols>10 && cols<32,"Invalid hex grid dimensions");
  const auto centers=global("hex_centers"),units=global("units");
  const auto box=ReadPhysical<8>(test.vm,task+offsetof(CTask,pix_left));
  const auto x0=int64_t(read(global("x0")))+int64_t(box[0])+int64_t(box[6]);
  const auto y0=int64_t(read(global("y0")))+int64_t(box[3])+int64_t(box[7]);
  const auto point=[&](int64_t row,int64_t col) {
    const auto center=centers+16*(row*cols+col);
    return std::pair{int64_t(number(center)+x0),int64_t(number(center+8)+y0)};
  };
  const auto visible=[&](int64_t row,int64_t col) {
    if (row<0 || row>=rows || col<0 || col>=cols) return false;
    const auto [x,y]=point(row,col);
    return x>24 && x<616 && y>32 && y<448;
  };
  const auto pointer=[&](int64_t row,int64_t col) {
    const auto [x,y]=point(row,col);
    test.move_pointer(x,y,mouse);
  };
  // Unit in TTFGlbls.HC: seven words followed by sixteen byte fields.
  constexpr uint64_t unit_size=72;
  const auto byte=[&](uint64_t addr) {return ReadPhysical<1>(test.vm,addr,'b')[0];};
  const auto unit_row=[&](uint64_t addr) {return int64_t(read(addr+16));};
  const auto unit_col=[&](uint64_t addr) {return int64_t(read(addr+24));};
  const auto occupied=[&](int64_t row,int64_t col) {
    for (unsigned i=0;i<64;i++) {
      const auto u=units+i*unit_size;
      if (unit_row(u)==row && unit_col(u)==col && byte(u+60)) return true;
    }
    return false;
  };
  uint64_t artillery=0;
  for (unsigned i=30;i<32;i++) {
    const auto u=units+i*unit_size;
    if (visible(unit_row(u),unit_col(u))) {artillery=u;break;}
  }
  Check(artillery && byte(artillery+68) && !byte(artillery+66),
        "No visible player one artillery unit");
  const auto orders=global("indirect_head");
  Check(read(orders)==orders,"ToTheFront initial artillery queue not empty");
  const auto ar=unit_row(artillery),ac=unit_col(artillery);
  pointer(ar,ac);
  test.pointer_button(true,mouse);
  const auto fire_radius=global("fire_radius");
  test.wait([&](const auto &) {return number(fire_radius)>0;},
            "ToTheFront did not select artillery",800);
  test.pointer_button(false,mouse);
  test.wait([&](const auto &) {return read(orders)!=orders && byte(artillery+66);},
            "ToTheFront did not queue the artillery order",800);
  const auto order=read(orders);
  Check(read(order+16)==artillery && int64_t(read(order+24))==ar &&
        int64_t(read(order+32))==ac,"ToTheFront artillery order differs from input");
  const auto start=read(updates);
  test.key("2");
  test.wait([&](const auto &) {return read(view)==1;},
            "ToTheFront did not switch player view");
  test.key("1");
  test.wait([&](const auto &) {return read(view)==0;},
            "ToTheFront did not restore player view");
  // Both human players end their artillery phase through the original input path.
  test.key("spc");
  test.wait([&](const auto &) {return read(phase)==1 && read(player)==1;},
            "ToTheFront did not advance the artillery phase",1200);
  test.click_pixel(200,200,mouse,true);
  test.wait([&](const auto &) {return read(phase)==2 && read(player)==0;},
            "ToTheFront did not advance to movement with the mouse",1200);
  uint64_t infantry=0;
  int64_t destination=0;
  for (unsigned i=16;i<30 && !infantry;i++) {
    const auto u=units+i*unit_size;
    const auto r=unit_row(u),c=unit_col(u);
    for (int64_t dr:{2,-2})
      if (visible(r,c) && visible(r+dr,c) && !occupied(r+dr,c)) {
        infantry=u;
        destination=r+dr;
        break;
      }
  }
  Check(infantry && byte(infantry+67) && byte(infantry+62)==4,
        "No movable player one infantry unit");
  const auto ic=unit_col(infantry);
  pointer(unit_row(infantry),ic);
  test.pointer_button(true,mouse);
  pointer(destination,ic);
  test.pointer_button(false,mouse);
  test.wait([&](const auto &) {
    return unit_row(infantry)==destination && unit_col(infantry)==ic &&
           byte(infantry+62)>0 && byte(infantry+62)<4;
  },"ToTheFront did not move the selected infantry",1200);
  std::cout<<"ToTheFront artillery and infantry orders passed"<<std::endl;
  const auto cursor_row=global("cursor_row"),cursor_col=global("cursor_col");
  const auto row=rows/2,col=cols/2;
  Check(visible(row,col),"Hex center outside window");
  pointer(row,col);
  test.wait([&](const auto &) {return int64_t(read(cursor_row))==row && int64_t(read(cursor_col))==col;},
            "ToTheFront did not track the pointer on the hex grid",800);
  Check(read(updates)>start,"ToTheFront stopped drawing");
  test.snapshot("to-the-front");
  test.key("esc");
  test.wait([&](const auto &c) {
    return read(draw)==old_draw && read(settings)==old_settings && read(menu)==old_menu &&
           read(end_cb)==old_end && !read(popup) &&
           test.visible(c).find("T:/Apps/ToTheFront>")!=std::string::npos;
  },"ToTheFront did not restore its task",1200);
  if (scheduled) {
    test.enter_setup("SFRestore;");
    test.cmd(R"("SF %d\n",gr.fp_final_scrn_update==sf_old_final;)");
    test.wait_text("SF 1");
  }
  test.cmd("Cd(\"T:/Home\");6*7;");
  test.wait_text("=42");
  std::cout<<"ToTheFront rendered its map, advanced phases and restored its task\n";
}
