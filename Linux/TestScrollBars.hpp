#pragma once

static void VerifyScrollBars(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("SC %X %X %X\n",Fs,&winmgr.updates,Fs;)");
  const auto [task,updates,unused]=test.addresses("SC ",{sizeof(CTask),8,1});
  test.enter_setup(R"("MS %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MS ",{16,1,1});
  test.enter_setup("WinHorz(6,73);WinVert(4,55);Seed(1);");
  test.enter_setup("MsSet(320,240);");

  const auto draw=task+offsetof(CTask,draw_it);
  const auto previous_draw=ReadPhysical<1>(vm,draw)[0];
  test.enter_setup(test.reference ? R"(ExeFile("ScrollBars.HC.Z");)" :
                                    R"(ExeFile("ScrollBars.HC");)");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]!=previous_draw;},
            "ScrollBars did not install its draw callback");

  const auto horz=task+offsetof(CTask,horz_scroll);
  const auto vert=task+offsetof(CTask,vert_scroll);
  const auto hctrl=ReadPhysical<1>(vm,task+offsetof(CTask,next_ctrl))[0];
  Check(test.in_memory(hctrl,sizeof(CCtrl)),"Invalid horizontal scrollbar");
  const auto vctrl=ReadPhysical<1>(vm,hctrl+offsetof(CCtrl,next))[0];
  Check(test.in_memory(vctrl,sizeof(CCtrl)),"Invalid vertical scrollbar");
  Check(ReadPhysical<1>(vm,hctrl+offsetof(CCtrl,type))[0]==CTRLT_WIN_HSCROLL &&
        ReadPhysical<1>(vm,vctrl+offsetof(CCtrl,type))[0]==CTRLT_WIN_VSCROLL,
        "ScrollBars did not retain the two window controls");

  const auto verify=[&](const char *name,uint64_t x,uint64_t y,uint64_t expected) {
    const auto frame=ReadPhysical<1>(vm,updates)[0];
    test.wait([&](const auto &) {return ReadPhysical<1>(vm,updates)[0]-frame>=3;},
              "ScrollBars did not redraw the map");
    Check(ReadPhysical<3>(vm,horz)==std::array<uint64_t,3>{0,x,1504} &&
          ReadPhysical<3>(vm,vert)==std::array<uint64_t,3>{0,y,1632},
          "ScrollBars map origin differs from stock TempleOS");
    const auto rgb=CaptureDemoVGA(test,name);
    const auto &tree=vga_colors[GREEN],&border=vga_colors[BROWN];
    uint64_t mask=14695981039346656037ULL;
    for (size_t row=48;row<440;++row)
      for (size_t col=52;col<580;++col) {
        const auto pixel=rgb.begin()+3*(row*640+col);
        const bool green=std::equal(tree.begin(),tree.end(),pixel);
        const bool brown=std::equal(border.begin(),border.end(),pixel);
        mask=(mask^unsigned(green+2*brown))*1099511628211ULL;
      }
    Check(mask==expected,"ScrollBars tree and border raster differs from stock TempleOS");
  };
  const auto drag=[&](uint64_t ctrl,int64_t dx,int64_t dy) {
    const auto box=ReadPhysical<4>(vm,ctrl+offsetof(CCtrl,scrn_left));
    const int64_t x=box[0]+3,y=box[2]+3;
    test.move_pointer(x,y,mouse,0);
    test.pointer_button(true,mouse);
    test.move_pointer(x+dx,y+dy,mouse,0);
    test.pointer_button(false,mouse);
  };

  verify("scroll-bars-initial",0,0,0x8351AA9092D3EFF1ULL);
  drag(hctrl,160,0);
  verify("scroll-bars-horizontal",451,0,0x555661FF7AC9BB67ULL);
  drag(vctrl,0,132);
  verify("scroll-bars-vertical",451,530,0x5945237FBD61CF3FULL);
  test.key("q");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]==previous_draw;},
            "ScrollBars did not restore the previous draw callback");
  test.wait_text("T:/Demo/Graphics>");
  std::cout << "ScrollBars matched stock in the initial and both scrolled views\n";
}
