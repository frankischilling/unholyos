#pragma once

static void VerifyWindowPointer(CCharacterGraphicsTest &t,
                                const std::array<uint64_t, 3> &mouse)
{
  auto &vm = t.vm;
  t.cmd("WinToTop;0;");
  if (t.reference)
    t.upload("Linux/Fixtures/WindowPointerProbe.HC", true);
  else
    t.cmd(R"(ExeFile2("::/WindowPointerProbe.HC");0;)");
  t.cmd("PointerStart;0;");
  const auto [events, scroll, grab] = t.addresses("PTRA ", {88, 24, 2});
  const auto [left, top, menu] = t.addresses("PTRB ", {32, 8, 1});
  const auto seen = [&] { return ReadPhysical<11>(vm, events); };
  const auto flags = [&] { return ReadPhysical<2>(vm, grab, 'b'); };
  const auto position = [&] { return ReadPhysical<3>(vm, scroll); };
  const auto manager = grab - offsetof(CWinMgrGlbls, grab_scroll);
  Check(t.in_memory(manager, sizeof(CWinMgrGlbls)) &&
            manager + offsetof(CWinMgrGlbls, show_menu) == menu,
        "Pointer probe returned inconsistent window manager addresses");
  const auto updates = manager + offsetof(CWinMgrGlbls, updates);
  const auto cursor = [&](CCursorPhase phase, bool armed, bool held) {
    // A hit callback can run before GrUpdateScrn. Allow the current
    // refresh to finish and one complete frame to reach VGA.
    const auto start = ReadPhysical<1>(vm, updates)[0];
    t.wait(
        [&](const auto &) {
          return ReadPhysical<1>(vm, updates)[0] - start >= 2;
        },
        "The window manager stopped before presenting the cursor");
    Check(flags() == std::array<uint64_t, 2>{armed, held},
          "Grab state changed before cursor capture");
    CheckCursorPhase(vm, t.dir, phase);
  };
  const auto queue = seen();
  Check(queue[9] == 2 && queue[10] == 1,
        "The pump consumed movement after a hit callback cleared focus");

  t.move_pointer(300, 4, mouse, 0);
  t.wait([&](const auto &) { return ReadPhysical<1>(vm, menu, 'b')[0]; },
         "The top row did not open the menu bar");
  constexpr std::array<uint8_t, 3> blue{0, 0, 168}, yellow{255, 255, 87},
      cyan{0, 168, 168};
  Check(flags() == std::array<uint64_t, 2>{}, "A grab survived without Ctrl");
  cursor({"idle", nullptr, 300, 4, 1, blue, yellow, 5, 4}, false, false);
  t.pointer_button(true, mouse, true);
  t.move_pointer(356, 52, mouse, 0);
  t.pointer_button(false, mouse, true);
  auto calls = seen();
  std::cout << "Menu capture " << calls[0] << " at " << calls[1] << ','
            << calls[2] << " with menu " << calls[3] << ", releases "
            << calls[4] << " at " << calls[5] << ',' << calls[6] << std::endl;
  Check(calls[0] >= 2 && calls[1] == 300 && calls[2] == 4 && calls[3] == 1 &&
            calls[4] == 1 && calls[5] == 356 && calls[6] == 52,
        "The desktop control lost a right click over the menu bar");

  t.move_pointer(300, 4, mouse, 0);
  KeyboardKey(vm, "ctrl", true);
  t.wait([&](const auto &) { return flags() == std::array<uint64_t, 2>{1, 0}; },
         "Ctrl did not arm the desktop grab");
  t.wait([&](const auto &) { return seen()[8] != 0; },
         "An open grab skipped the focused control hit test");
  cursor({"open", nullptr, 300, 4, 1, blue, yellow, 3, 3}, true, false);
  t.pointer_button(true, mouse);
  t.move_pointer(348, 28, mouse, 0);
  t.wait(
      [&](const auto &) {
        return flags() == std::array<uint64_t, 2>{1, 1} &&
               position() == std::array<uint64_t, 3>{48, 24, 0};
      },
      "The grab did not stay with the desktop over the terminal");
  // GrRect draws through the desktop context, including its scroll offsets.
  cursor({"held", nullptr, 348 + 48, 28 + 24, 1, blue, cyan, 3, 4}, true, true);
  std::cout << "Idle, open and scrolled grab cursors matched\n";
  t.pointer_button(false, mouse);
  t.pointer_button(true, mouse, true);
  t.wait([&](const auto &) { return position() == std::array<uint64_t, 3>{}; },
         "Ctrl-right did not reset the desktop scroll");
  t.pointer_button(false, mouse, true);
  KeyboardKey(vm, "ctrl", false);
  t.wait([&](const auto &) { return flags() == std::array<uint64_t, 2>{}; },
         "The desktop grab did not release");
  std::cout << "The desktop scrolled 48,24 and reset over the terminal\n";

  // Desktop grabs bypass WinQueIPMsgs. Only the border drags below
  // can wait for the sampled mouse state.
  t.border_input=!t.reference;
  t.cmd("WinBorder(ON);WinHorz(3,52);WinVert(8,42);WinToTop;0;");
  t.wait(
      [&](const auto &) {
        return ReadPhysical<1>(vm, left)[0] == 3 &&
               ReadPhysical<1>(vm, top)[0] == 8;
      },
      "The title bar did not move into place");
  t.move_pointer(124, 60, mouse, 0);
  t.pointer_button(true, mouse);
  Check(seen()[7] == 1, "The hit test did not change the window bounds");
  t.move_pointer(164, 84, mouse, 0);
  t.wait(
      [&](const auto &) {
        return ReadPhysical<1>(vm, left)[0] == 8 &&
               ReadPhysical<1>(vm, top)[0] == 11;
      },
      "Changing the live bounds redirected the title bar press");
  t.pointer_button(false, mouse);
  using Window = std::array<uint64_t, 4>;
  const auto bounds = [&] { return ReadPhysical<4>(vm, left); };
  Check(bounds() == Window{8, 57, 11, 45},
        "Title drag changed the window size");
  const auto drag = [&](int x, int y, int end_x, int end_y, Window expected,
                        const char *failure) {
    t.move_pointer(8 * x + 4, 8 * y + 4, mouse, 0);
    t.pointer_button(true, mouse);
    t.move_pointer(8 * end_x + 4, 8 * end_y + 4, mouse, 0);
    t.wait([&](const auto &) { return bounds() == expected; }, failure);
    t.pointer_button(false, mouse);
    Check(bounds() == expected,
          "Releasing the border changed the final window bounds");
  };
  drag(7, 20, 11, 18, {12, 61, 9, 43},
       "The left edge did not keep its vertical offset");
  drag(62, 44, 59, 42, {12, 58, 9, 41},
       "The lower right corner did not resize both axes");
  drag(39, 42, 36, 45, {12, 58, 9, 44},
       "The bottom edge did not resize just the height");
  drag(59, 16, 62, 20, {12, 61, 9, 44},
       "The right edge did not resize just the width");
  std::cout << "Both move handles and all three resize handles matched the "
               "expected bounds\n";
  t.cmd("PointerEnd;0;");
  t.wait_text("Pointer cleanup 42");
  std::cout << "The original target kept the title bar press through the "
               "control callback\n";
}
