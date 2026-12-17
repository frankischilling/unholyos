#pragma once

struct CWallPaperCtrlTest {
  uint64_t link,previous,control;
};

static CWallPaperCtrlTest InstallWallPaperCtrl(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  test.cmd("WinMax;AutoComplete(0);Fs->win_inhibit|=WIF_SELF_MS_L;");
  test.enter_setup(R"("WPR %X %X %X\n",&Fs->win_left,&Fs->win_right,&winmgr.updates;)");
  const auto [left_edge,right_edge,updates]=test.addresses("WPR ");
  test.enter_setup(R"("WPC %X %X %X\n", &ms.pos.x,&ms.lb,&sys_winmgr_task->last_ctrl;)");
  const auto mouse=test.addresses("WPC ",{16,1,8});
  const auto previous=ReadPhysical<1>(vm,mouse[2])[0];
  test.enter_setup(
      test.reference
          ? R"hc(Adam("ExeFile(\"::/Demo/Graphics/WallPaperCtrl.HC.Z\");");)hc"
          : R"hc(Adam("ExeFile(\"::/Demo/Graphics/WallPaperCtrl.HC\");");)hc");
  uint64_t control=0;
  std::array<uint64_t,4> bounds{};
  test.wait([&](const auto &) {
    control=ReadPhysical<1>(vm,mouse[2])[0];
    if (control==previous || !test.in_memory(control,sizeof(CCtrl)))
      return false;
    bounds=ReadPhysical<4>(vm,control+offsetof(CCtrl,scrn_left));
    return bounds[1]>bounds[0] && bounds[3]>bounds[2];
  },"Adam did not install a wallpaper control with screen bounds");
  const uint64_t x=bounds[0],y=bounds[2];
  Check(x>224 && x<=640-76 && y>=9 && y<=480-71 &&
        bounds[1]-x==62 && bounds[3]-y==70,
        "Wallpaper control derived unexpected bounds");
  const auto state=ReadPhysical<1>(vm,control+offsetof(CCtrl,state))[0];
  Check(test.in_memory(state,16),"Wallpaper control state is outside guest memory");
  auto wait_pos=[&](uint64_t left,uint64_t right) {
    test.wait([&](const auto &) {
      return ReadPhysical<2>(vm,state)==std::array<uint64_t,2>{left,right};
    },"Wallpaper slider returned an unexpected position");
  };
  auto click=[&](uint64_t col,uint64_t row) {
    test.move_pointer(col,row,mouse,0);
    test.pointer_button(true,mouse);
  };
  click(x+20,y+31);
  test.pointer_button(false,mouse);
  wait_pos(0,0);
  test.cmd("CTask *wpc_task=sys_winmgr_task->next_task;");
  test.cmd("while(wpc_task!=sys_winmgr_task){if(wpc_task!=Fs) "
           "LBtr(&wpc_task->display_flags,DISPLAYf_SHOW);wpc_task=wpc_task->next_task;}");
  // The task loop can scroll the stock prompt past the first character
  // of WinHorz. Restore the origin before verifying the typed command.
  test.cmd("WinZBufUpdate;DocPut->line_start_col=0;");
  test.enter_setup("WinHorz(1,26);");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,left_edge)[0]==1 && ReadPhysical<1>(vm,right_edge)[0]==26;
  },"Terminal still covers the wallpaper slider");
  const auto resized=ReadPhysical<1>(vm,updates)[0];
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,updates)[0]-resized>=2;
  },"Terminal did not redraw after exposing the slider");

  click(x+20,y+31);
  wait_pos(18,0);
  test.move_pointer(x+20,y-5,mouse,0);
  wait_pos(29,0);
  test.pointer_button(false,mouse);
  click(x+41,y+25);
  wait_pos(29,24);
  test.pointer_button(false,mouse);
  test.move_pointer(x+75,y-5,mouse,0);

  test.wait([&](const auto &) {
    const auto frame=CaptureDemoVGA(test,"wallpaper-ctrl");
    uint64_t hash=14695981039346656037ULL;
    for (auto row=y;row<y+70;row++) {
      const auto first=3*(row*640+x);
      for (auto i=first;i<first+62*3;i++)
        hash=(hash^frame[i])*1099511628211ULL;
    }
    return hash==0x67D8A9C9090C8161ULL;
  },"Wallpaper slider pixels differ from TempleOS");
  return {mouse[2],previous,control};
}

static void VerifyWallPaperCtrl(CCharacterGraphicsTest &test)
{
  const auto slider=InstallWallPaperCtrl(test);
  test.cmd(R"hc(Adam("SliderDel(sys_winmgr_task->last_ctrl);");)hc");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,slider.link)[0]==slider.previous;
  },"Wallpaper control remained linked after SliderDel");
  std::cout << "Original wallpaper sliders ignored a covered click, captured "
               "a drag, drew positions 29 and 24, and detached in Adam\n";
}
