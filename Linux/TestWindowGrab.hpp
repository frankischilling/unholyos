#pragma once

static void VerifyWindowGrab(CCharacterGraphicsTest &test,
                             const std::array<uint64_t, 3> &mouse)
{
  auto &vm = test.vm;
  test.cmd(R"(WinMax;if(!ac.task)ACInit;WinToTop;"Pane ready %d\n",TaskValidate(ac.task);)");
  test.wait_text("Pane ready 1");
  test.cmd("CTask *pane=ac.task;Suspend(pane);");
  test.cmd("DocPut(pane)->flags&=~DOCF_SIZE_MIN;");
  test.cmd("WinHorz(45,72,pane);WinVert(10,34,pane);");
  test.cmd("Bts(&pane->display_flags,DISPLAYf_SHOW);WinZBufUpdate;0;");
  test.cmd(R"("GRAB %X %X %X\n",&winmgr.grab_scroll,&Fs->scroll_x,&pane->scroll_x;)");
  const auto [grab, scroll, pane_scroll] = test.addresses("GRAB ", {2, 24, 24});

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
}
