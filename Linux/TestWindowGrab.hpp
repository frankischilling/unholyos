#pragma once

static void VerifyWindowControlPass(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.enter_setup("CCtrl *df_ctrl=CAlloc(sizeof(CCtrl));");
  test.enter_setup("I64 df_calls,df_draw,df_task;");
  test.cmd("U0 CountControlUpdate(CCtrl *c){if(c)df_calls++;}");
  test.enter_setup("df_ctrl->update_derived_vals=&CountControlUpdate;");
  test.cmd("U0 ControlFrames(){U8 *old_update=fp_update_ctrls;"
           "PUSHFD CLI df_calls=0;fp_update_ctrls=NULL;"
           "QueIns(df_ctrl,Fs->last_ctrl);POPFD Refresh(3);"
           "PUSHFD CLI df_draw=df_calls;fp_update_ctrls=old_update;"
           "TaskDerivedValsUpdate(Fs,FALSE);df_task=df_calls-df_draw;"
           R"(QueRem(df_ctrl);POPFD}"Control ready %d\n",6*7;)");
  test.wait_text("Control ready 42", 600);
  test.enter_setup("ControlFrames;Free(df_ctrl);");
  test.cmd(R"("%s %d %d DONE\n","Frame ctrl",df_draw,df_task;)");
  // The menu can echo the format argument before the result reaches the terminal.
  test.wait_text("Frame ctrl 0 1 DONE");
  std::cout << "The task update hook controlled widget geometry across three frames\n";
}

static void VerifyWindowGrab(CCharacterGraphicsTest &test,
                             const std::array<uint64_t, 3> &mouse)
{
  auto &vm = test.vm;
  test.cmd(R"(WinMax;if(!ac.task)ACInit;WinToTop;"Pane ready %d\n",TaskValidate(ac.task);)");
  test.wait_text("Pane ready 1");
  // Suspending AutoComplete inside DocLock can block WinCursorPosSet on the first click.
  test.cmd("CTask *pane=ac.task;CDoc *pd=DocPut(pane);");
  test.cmd(R"(DocLock(pd);Suspend(pane);"Pane free %d\n",DocUnlock(pd);)");
  test.wait_text("Pane free 1");
  test.cmd("pd->flags&=~DOCF_SIZE_MIN;");
  test.cmd("WinHorz(45,72,pane);WinVert(10,34,pane);");
  test.cmd("U8 *gp=&winmgr.grab_scroll;");
  test.cmd("I64 *gx=&Fs->scroll_x,*gq=&pane->scroll_x;");
  test.cmd(R"("GRAB %X %X %X\n",gp,gx,gq;)");
  const auto [grab, scroll, pane_scroll] = test.addresses("GRAB ", {2, 24, 24});
  // Wait for the last scan codes to reach the guest before holding Ctrl.
  test.cmd(R"(Bts(&pane->display_flags,DISPLAYf_SHOW);WinZBufUpdate;"Grab ready %d\n",6*7;)");
  test.wait_text("Grab ready 42");

  auto wait_grab = [&](bool open, bool closed, const char *message) {
    test.wait([&](const auto &) {
      return ReadPhysical<2>(vm, grab, 'b') ==
             std::array<uint64_t, 2>{open, closed};
    }, message);
  };
  auto wait_pan = [&](uint64_t x, uint64_t y, const char *message) {
    test.wait([&](const auto &) {
      return ReadPhysical<3>(vm, scroll) == std::array<uint64_t, 3>{x, y, 0};
    }, message);
  };

  test.move_pointer(320, 144, mouse, 0);
  KeyboardKey(vm, "ctrl", true);
  wait_grab(true, false, "Ctrl did not arm grab scrolling outside AutoComplete");
  test.move_pointer(352, 144, mouse, 0);
  wait_grab(false, false, "The AutoComplete border retained the open grab");
  test.move_pointer(416, 144, mouse, 0);
  test.pointer_button(true, mouse);
  wait_grab(false, false, "Ctrl-left captured a grab inside AutoComplete");
  test.pointer_button(false, mouse);

  test.move_pointer(320, 144, mouse, 0);
  wait_grab(true, false, "Grab scrolling did not rearm outside AutoComplete");
  test.pointer_button(true, mouse);
  wait_grab(true, true, "Ctrl-left did not close the grab");
  test.move_pointer(416, 160, mouse, 0);
  wait_pan(96, 16, "The active drag lost its original window over AutoComplete");
  wait_grab(true, true, "The active drag released at the AutoComplete boundary");
  test.pointer_button(false, mouse);
  wait_grab(false, false, "Releasing over AutoComplete left the grab armed");
  Check(ReadPhysical<3>(vm, pane_scroll) == std::array<uint64_t, 3>{},
        "Grab scrolling changed the AutoComplete pane");

  test.move_pointer(320, 144, mouse, 0);
  test.pointer_button(true, mouse, true);
  wait_pan(0, 0, "Ctrl-right did not reset the terminal pan");
  test.pointer_button(false, mouse, true);
  KeyboardKey(vm, "ctrl", false);
  wait_grab(false, false, "Releasing Ctrl left the grab armed");
  test.cmd("Suspend(pane,0);AutoComplete(0);0x4321;");
  test.wait_text("ans=0x00004321");
  std::cout << "AutoComplete border blocked a new grab and preserved an active drag\n";
  VerifyWindowControlPass(test);
}
