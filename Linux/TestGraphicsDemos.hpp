#pragma once

inline void CCharacterGraphicsTest::RunGames()
{
  if (screen_capture) {
    if (reference) {
      upload(fs::absolute("Linux/Fixtures/CaptureProbe.HC"));
      wait_text("capture probe 7F");
      snapshot("capture-probe");
      std::cout << "Capture probe 7F: exact success and missing-file returns\n";
    }
    return;
  }
  if (flood_fill || sprite_flood) {
    upload(fs::absolute(sprite_flood ? "Linux/Fixtures/SpriteFloodProbe.HC"
                                    : "Linux/Fixtures/FloodFillProbe.HC"));
    auto cells = wait_text(sprite_flood ? "sprite flood F" : "flood fill 1FF");
    const auto screen = visible(cells);
    auto lines = sprite_flood ? sprite_flood_output : flood_fill_output;
    while (!lines.empty()) {
      auto end = lines.find('\n');
      Check(screen.find(lines.substr(0, end)) != std::string::npos,
            "Flood-fill reference output mismatch");
      lines.remove_prefix(end + 1);
    }
    snapshot(sprite_flood ? "sprite-flood" : "flood-fill");
    std::cout << (sprite_flood ? sprite_flood_output : flood_fill_output);
    return;
  }
  if (spline) {
    cmd(R"("SP1 %X %X %X\n",gr.dc->body,&ms.pos.x,&winmgr.updates;)");
    auto [pixels, mouse, updates] = addresses("SP1 ", {640 * 480, 16, 8});
    cmd(R"("SP2 %X %X %X\n",&Fs->pix_left,&Fs->pix_top,&Fs->win_inhibit;)");
    auto [left, top, inhibit] = addresses("SP2 ", {8, 8, 4});
    cmd(R"("SP3 %X %X %X\n",&ms.lb,&ms.rb,&Fs->scroll_x;)");
    auto [lb, rb, scroll] = addresses("SP3 ", {1, 1, 24});
    auto old_inhibit = ReadPhysical<1>(vm, inhibit, 'w')[0];
    auto old_scroll = ReadPhysical<3>(vm, scroll);
    cmd("DocClear(,1);MsSet(32,32);");
    cmd(R"(ExeFile("::/Demo/Graphics/BSpline.HC");)");
    wait_text("Sel ctrl points with left mouse.");
    auto x0 = int(ReadPhysical<1>(vm, left)[0]);
    auto y0 = int(ReadPhysical<1>(vm, top)[0]);
    Check(x0 >= 0 && x0 + 410 < 640 && y0 >= 0 && y0 + 330 < 480,
          "BSpline points outside the window");
    auto frames = [&](uint64_t n) {
      auto start = ReadPhysical<1>(vm, updates)[0];
      for (unsigned i = 0; i < 300; i++) {
        if (ReadPhysical<1>(vm, updates)[0] - start >= n)
          return;
        std::this_thread::sleep_for(30ms);
      }
      throw std::runtime_error("Spline window did not refresh");
    };
    const std::array<uint64_t, 3> pointer{mouse, lb, rb};
    auto bitmap = [&](std::string name) {
      auto file = dir / (name + ".raw");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(pixels) + R"(,"size":307200,"filename":")" +
                 file.string() + R"("}})");
      auto bytes = FileRead(file);
      Check(bytes.size() == 640 * 480, "Incomplete spline drawing");
      return bytes;
    };
    auto fingerprint = [](const auto &bytes) {
      uint64_t hash = 0xCBF29CE484222325;
      for (auto pixel : bytes)
        hash = (hash ^ pixel) * 0x100000001B3;
      return hash;
    };
    auto click = [&](const char *name, uint64_t addr, int x, int y) {
      move_pointer(x0 + x, y0 + y, pointer, 0);
      frames(2);
      const std::array<uint64_t, 2> target{uint64_t(x0 + x), uint64_t(y0 + y)};
      Check(ReadPhysical<2>(vm, mouse) == target,
            "Spline mouse drifted before the click");
      for (bool down : {true, false}) {
        MouseButton(vm, name, down);
        unsigned tries = 0;
        while (bool(ReadPhysical<1>(vm, addr, 'b')[0]) != down && tries++ < 100)
          std::this_thread::sleep_for(30ms);
        Check(tries < 100, "Spline mouse button was not consumed");
        frames(2);
        Check(ReadPhysical<2>(vm,mouse)==target,"Spline mouse moved during the click");
      }
    };
    // BSpline.HC draws after GetMsg returns the button release. The mouse
    // state can change before GrCircle has finished writing the buffer.
    auto drawing = [&](const std::string &name,uint64_t expected) {
      uint64_t hash=0;
      for (unsigned attempt=0;attempt<30;attempt++) {
        auto bytes=bitmap(name);
        hash=fingerprint(bytes);
        if (hash==expected)
          return bytes;
        frames(1);
      }
      std::ostringstream error;
      error<<name<<" drawing hash "<<std::hex<<hash<<", expected "<<expected;
      throw std::runtime_error(error.str());
    };
    // These complete drawing buffers were captured on the pinned guest.
    constexpr uint64_t initial = 0x24CDA718D8961325;
    constexpr uint64_t point_hashes[] = {
        0xF989890895D2A096, 0xDCF117DDEBC20395, 0x924113F1B3D82546,
        0xE7FD6E2559370945, 0x6324DC5288E4889E};
    auto before = drawing("spline-initial",initial);
    unsigned i = 0;
    for (auto [x,y] : {std::pair{130,130}, std::pair{360,100},
                       std::pair{400,290}, std::pair{200,320},
                       std::pair{110,230}}) {
      click("left", lb, x, y);
      auto after = drawing("spline-point" + std::to_string(i+1),point_hashes[i]);
      ++i;
      Check(std::count(after.begin(), after.end(), uint8_t(2)) >
                std::count(before.begin(), before.end(), uint8_t(2)),
            "BSpline did not mark a clicked control point");
      before = std::move(after);
    }
    click("right", rb, 300, 380);
    wait_text("PRESS A KEY");
    auto drawn = drawing("spline-drawn",0xFE26C3D4972FD4F0);
    Check(std::count(drawn.begin(), drawn.end(), uint8_t(4)) > 100 &&
              std::count(drawn.begin(), drawn.end(), uint8_t(1)) > 100,
          "BSpline did not draw both closed curves");
    auto hash = fingerprint(drawn);
    std::cout << "BSpline drawing " << std::hex << hash << std::dec << '\n';
    snapshot("spline-drawn");
    key("ret");
    wait_text("T:/Home>");
    cmd(R"("Done Spline exit %d\n",7*9;)");
    wait_text("Spline exit 63");
    auto restored_inhibit = ReadPhysical<1>(vm, inhibit, 'w')[0];
    auto restored_scroll = ReadPhysical<3>(vm, scroll);
    std::cout << "BSpline settings " << std::hex << old_inhibit << ' '
              << restored_inhibit << std::dec << " scroll";
    for (auto v : old_scroll) std::cout << ' ' << int64_t(v);
    for (auto v : restored_scroll) std::cout << ' ' << int64_t(v);
    std::cout << '\n';
    Check(restored_inhibit == old_inhibit && restored_scroll == old_scroll,
          "BSpline did not restore task settings");
    auto cleared = bitmap("spline-cleared");
    Check(fingerprint(cleared) == initial &&
              std::all_of(cleared.begin(), cleared.end(),
                          [](uint8_t p) { return p == 0xFF; }),
          "BSpline did not clear the screen");
    snapshot("spline-exit");
    return;
  }
  if (breaks) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/RemoteBreakProbe.HC"));
    else
      cmd(R"(ExeFile("::/RemoteBreakProbe.HC");)");
    wait_text("Remote break FFFF DONE");
    snapshot("remote-break");
    std::cout << "Remote break FFFF DONE\n";
    cmd(R"("BR %X %X %X\n",&Fs->task_flags,&Fs->except_ch,&Fs->last_except;)");
    auto [flags, exception, last] = addresses("BR ");
    auto old_last = ReadPhysical<1>(vm, last)[0];
    if (reference)
      upload(fs::absolute("Linux/Fixtures/BreakProbe.HC"));
    else
      cmd(R"(ExeFile("::/BreakProbe.HC");)");
    wait_text("Break probe locked");
    Check((ReadPhysical<1>(vm, flags)[0] & 0x1C00) == 0x400,
          "BreakLock did not lock the task");
    snapshot("break-locked");
    key("ctrl-alt-c");
    wait_text("Break probe shift");
    Check((ReadPhysical<1>(vm, flags)[0] & 0x1C00) == 0x1000 &&
              ReadPhysical<1>(vm, exception)[0] == 0x6B61657242,
          "Pending break was not caught and cleared");
    snapshot("break-shift");
    key("ctrl-alt-c");
    wait_text("Break probe 7F");
    wait([&](const Cells &) {
      return !(ReadPhysical<1>(vm, flags)[0] & 0x1C00) &&
             ReadPhysical<1>(vm, last)[0] == old_last;
    }, "Break probe leaked task flags or exception frames");
    snapshot("break-complete");
    std::cout << "Break probe 7F: direct, locked, pending and Shift-Esc delivery\n";
    if (reference)
      upload(fs::absolute("Linux/Fixtures/DocBreakProbe.HC"));
    else
      cmd(R"(ExeFile("::/DocBreakProbe.HC");)");
    wait_text("Doc break locked");
    Check((ReadPhysical<1>(vm, flags)[0] & 0xC00) == 0x400,
          "DocLock did not defer Break");
    key("ctrl-alt-c");
    wait_text("Doc break 1F DONE");
    wait([&](const Cells &) {
      return !(ReadPhysical<1>(vm, flags)[0] & 0xC00) &&
             ReadPhysical<1>(vm, last)[0] == old_last;
    }, "DocUnlock leaked task flags or exception frames");
    return;
  }
  if (tic) {
    cmd(R"("TT1 %X %X %X\n",gr.dc->body,Fs->hash_table,&ms.pos.x;)");
    auto [pixels, table, mouse] = addresses("TT1 ", {640 * 480, 32, 16});
    cmd(R"("TT2 %X %X %X\n",&Fs->pix_left,&Fs->pix_top,&ms.lb;)");
    auto [left, top, button] = addresses("TT2 ", {8, 8, 1});
    cmd(R"("TT3 %X %X %X\n",&winmgr.updates,&Fs->task_flags,&Fs->except_ch;)");
    auto [updates, flags, exception] = addresses("TT3 ");
    cmd("DocClear(,1);MsSet(32,32);");
    cmd(R"(ExeFile("::/Demo/Games/TicTacToe.HC");)");
    wait_text("CTRL-ALT-c to exit.");
    const auto x0 = int(ReadPhysical<1>(vm, left)[0]);
    const auto y0 = int(ReadPhysical<1>(vm, top)[0]);
    Check(x0 >= 0 && x0 + 403 < 640 && y0 >= 0 && y0 + 403 < 480,
          "TicTacToe board outside the graphics buffer");
    // Resolve the original program's global array from the guest hash table.
    uint64_t hash = 0;
    for (char c : std::string_view("board"))
      hash = (hash << 1) + (hash >> 63) + uint8_t(c);
    hash += (hash >> 16) + ((hash >> 15) & 1);
    uint64_t board_addr = 0;
    for (unsigned tries = 0; tries < 20 && !board_addr; tries++) {
      for (uint64_t tab = table; tab && !board_addr;) {
        Check(in_memory(tab, 32), "Invalid TicTacToe hash table");
        auto hdr = ReadPhysical<4>(vm, tab);
        auto slot = hash & hdr[1];
        Check(in_memory(hdr[3], 8) && slot <= (memory_limit - hdr[3] - 8) / 8,
              "Invalid TicTacToe hash bucket");
        auto entry = ReadPhysical<1>(vm, hdr[3] + slot * 8)[0];
        for (unsigned i = 0; entry && i < 128; i++) {
          Check(in_memory(entry, 24), "Invalid TicTacToe hash entry");
          auto h = ReadPhysical<3>(vm, entry);
          if ((h[2] & 8) && h[1])
            Check(in_memory(h[1], 6), "Invalid TicTacToe global name");
          if ((h[2] & 8) && h[1] &&
              ReadPhysical<6>(vm, h[1], 'b') ==
                  std::array<uint64_t, 6>{'b','o','a','r','d',0}) {
            Check(in_memory(entry, 128), "Invalid TicTacToe global record");
            board_addr = ReadPhysical<1>(vm, entry + 120)[0];
            break;
          }
          entry = h[0];
        }
        tab = hdr[0];
      }
      if (!board_addr)
        std::this_thread::sleep_for(100ms);
    }
    Check(in_memory(board_addr, 9), "TicTacToe board was not compiled");
    using Board = std::array<uint64_t, 9>;
    Board expected{};
    auto board = [&] { return ReadPhysical<9>(vm, board_addr, 'b'); };
    auto wait_board = [&] {
      for (unsigned i = 0; i < 120; i++) {
        if (board() == expected)
          return;
        std::this_thread::sleep_for(35ms);
      }
      std::ostringstream message;
      message << "TicTacToe board state differs: expected ";
      for (auto v : expected) message << v;
      message << ", got ";
      for (auto v : board()) message << v;
      throw std::runtime_error(message.str());
    };
    auto frames = [&](uint64_t count) {
      auto start = ReadPhysical<1>(vm, updates)[0];
      for (unsigned i = 0; i < 500; i++) {
        if (ReadPhysical<1>(vm, updates)[0] - start >= count)
          return;
        std::this_thread::sleep_for(30ms);
      }
      throw std::runtime_error("TicTacToe window manager did not refresh");
    };
    auto move = [&](int x, int y) {
      if (!reference) {
        move_pointer(x,y,{mouse,button,button+1},0);
        return;
      }
      for (unsigned i = 0; i < 50; i++) {
        auto pos = ReadPhysical<2>(vm, mouse);
        auto dx = x - int64_t(pos[0]), dy = y - int64_t(pos[1]);
        if (!dx && !dy)
          return;
        MouseMove(vm, std::clamp(dx, int64_t(-40), int64_t(40)) * 2,
                  std::clamp(dy, int64_t(-40), int64_t(40)) * 2);
        std::this_thread::sleep_for(60ms);
      }
      throw std::runtime_error("TicTacToe mouse did not reach target");
    };
    auto click = [&](int x, int y) {
      move(x0 + x, y0 + y);
      frames(4);
      for (bool down : {true, false}) {
        MouseButton(vm, "left", down);
        unsigned tries = 0;
        while (ReadPhysical<1>(vm, button, 'b')[0] != down && ++tries < 100)
          std::this_thread::sleep_for(25ms);
        Check(tries < 100, "TicTacToe mouse button did not change");
        frames(5);
      }
    };
    auto image_path = dir / "tic-bitmap.bin";
    auto image_hash = [&] {
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(pixels) + R"(,"size":307200,"filename":")" +
                 image_path.string() + R"("}})");
      auto bitmap = FileRead(image_path);
      Check(bitmap.size() == 640 * 480, "Incomplete TicTacToe graphics buffer");
      uint64_t value = 0xCBF29CE484222325;
      for (int y = 97; y <= 403; y++)
        for (int x = 97; x <= 403; x++)
          value = (value ^ bitmap[(y0 + y) * 640 + x0 + x]) * 0x100000001B3;
      return value;
    };
    // The settled board region in each phase is measured on the pinned guest.
    constexpr std::pair<std::string_view, uint64_t> oracle[] = {
      {"tic-empty",0x9611FC41100952A6}, {"tic-x0",0x55A64FE52AD3D56F},
      {"tic-occupied",0x55A64FE52AD3D56F}, {"tic-outside",0x55A64FE52AD3D56F},
      {"tic-o3",0x4AB62BD7737049FD}, {"tic-x1",0xB3036FCE078BDB44},
      {"tic-o4",0xF362F90B89421FF6}, {"tic-x-win",0x9611FC41100952A6},
      {"tic-next-x0",0x55A64FE52AD3D56F}, {"tic-next-o3",0x4AB62BD7737049FD},
      {"tic-next-x1",0xB3036FCE078BDB44}, {"tic-next-o4",0xF362F90B89421FF6},
      {"tic-next-x8",0x6C21CB8B7740621F}, {"tic-o-win",0x9611FC41100952A6}};
    size_t phase = 0;
    auto draw = [&](const char *name) {
      move(x0 + 32, y0 + 32);
      // TakeTurn beeps for 500 ms, then sleeps another 200 ms before
      // drawing the next frame. Do not compare a stale cursor preview.
      frames(35);
      uint64_t value = 0;
      bool have_frame = false;
      for (unsigned i = 0; i < 120; i++) {
        std::this_thread::sleep_for(40ms);
        // DrawBoard clears the live surface before drawing the pieces.
        // Refresh sets TASKf_IDLE after DrawBoard returns.
        vm.Command(R"({"execute":"stop"})");
        if (!(ReadPhysical<1>(vm, flags, 'w')[0] & TASKF_IDLE)) {
          vm.Command(R"({"execute":"cont"})");
          continue;
        }
        auto next = image_hash();
        vm.Command(R"({"execute":"cont"})");
        if (have_frame && next == value) {
          std::cout << "TicTacToe " << name << ' ' << std::hex << value
                    << std::dec << '\n';
          fs::copy_file(image_path, dir / (std::string(name) + ".raw"),
                        fs::copy_options::overwrite_existing);
          snapshot(name);
          Check(phase < std::size(oracle) && oracle[phase].first == name &&
                    oracle[phase].second == value,
                "TicTacToe board pixels differ from the pinned guest");
          ++phase;
          return value;
        }
        value = next;
        have_frame = true;
      }
      throw std::runtime_error(std::string("TicTacToe graphics did not settle at ") + name);
    };
    wait_board();
    const auto empty = draw("tic-empty");
    uint64_t prior = empty;
    auto play = [&](unsigned cell, unsigned player, const char *name,
                    bool reset = false) {
      click(150 + int(cell % 3) * 100, 150 + int(cell / 3) * 100);
      expected[cell] = player;
      wait_board();
      if (reset) {
        expected = {};
        wait_board();
      }
      auto value = draw(name);
      Check(reset ? value == empty : value != prior,
            "TicTacToe did not redraw after the move");
      prior = value;
    };
    play(0, 1, "tic-x0");
    click(150, 150);
    wait_board();
    Check(draw("tic-occupied") == prior, "TicTacToe accepted an occupied cell");
    click(50, 50);
    wait_board();
    Check(draw("tic-outside") == prior, "TicTacToe accepted an outside click");
    play(3, 2, "tic-o3");
    play(1, 1, "tic-x1");
    play(4, 2, "tic-o4");
    play(2, 1, "tic-x-win", true);
    play(0, 1, "tic-next-x0");
    play(3, 2, "tic-next-o3");
    play(1, 1, "tic-next-x1");
    play(4, 2, "tic-next-o4");
    play(8, 1, "tic-next-x8");
    play(5, 2, "tic-o-win", true);
    key("ctrl-alt-c");
    // Printing the prompt can temporarily lock Break through DolDoc.
    // Check the flags once CmdLinePmt has entered its input wait.
    constexpr auto ready = TASKF_IDLE | TASKF_CMD_LINE_PMT;
    uint64_t exit_flags = 0;
    wait([&](const Cells &cells) {
      exit_flags = ReadPhysical<1>(vm, flags, 'w')[0];
      return (exit_flags & ready) == ready &&
             visible(cells).find("T:/Home>") != std::string::npos;
    }, "TicTacToe did not return to its idle command prompt");
    Check(ReadPhysical<1>(vm, exception)[0] == 0x6B61657242,
          "TicTacToe exit did not catch Break");
    Check(!(exit_flags & (TASKF_PENDING_BREAK | TASKF_BREAK_LOCKED)),
          "TicTacToe exit left a pending or locked break");
    auto cleared = image_hash();
    Check(cleared != empty, "TicTacToe did not clear graphics on exit");
    auto bitmap = FileRead(image_path);
    for (int y = 97; y <= 403; y++)
      for (int x = 97; x <= 403; x++)
        Check(bitmap[(y0 + y) * 640 + x0 + x] == 0xFF,
              "TicTacToe left graphics in the board region");
    Check(phase == std::size(oracle), "Missing TicTacToe board checkpoint");
    snapshot("tic-exit");
    cmd(R"("TicTacToe exit %d\n",7*9;)");
    wait_text("TicTacToe exit 63");
    std::cout << "TicTacToe.HC rejected invalid moves, reset both wins and exited on Ctrl-Alt-C\n";
    return;
  }
  if (reference) {
    // Transfer the exact HolyC probe to an allocated guest buffer.
    upload(fs::absolute("Linux/Fixtures/MemSetProbe.HC"));
    wait_text("Memory set probe 3FF");
    snapshot("reference-memset");
    std::cout << "Reference memory set and cursor flags probe 3FF\n";
  }
  cmd("CDoc *cgdoc=DocPut;");
  cmd(R"("CG1 %X %X %X\n",&text.font,&gr.pan_text_x,&gr.hide_row;)");
  auto [font_slot, pan_slot, hide_slot] = addresses("CG1 ", {8, 16, 2});
  cmd(R"("CG2 %X %X %X\n",&Fs->draw_it,&Fs->animate_task,&cgdoc->flags;)");
  auto [draw_slot, anim_slot, flags_slot] = addresses("CG2 ");
  cmd(R"("CG3 %X %X %X\n",&ms.pos.x,&Fs->win_left,&Fs->scroll_x;)");
  auto [mouse_slot, window_slot, scroll_slot] = addresses("CG3 ", {16, 32, 24});
  // The prompt restores the cursor flags after printing the addresses.
  wait([&](const Cells &cells) {
    return cursor_after_prompt(cells,visible(cells),"CG3 ","T:/Home>");
  },"Missing prompt before the character graphics checks");
  auto old_font = ReadPhysical<1>(vm, font_slot)[0];
  auto old_draw = ReadPhysical<1>(vm, draw_slot)[0];
  auto old_anim = ReadPhysical<1>(vm, anim_slot)[0];
  auto old_flags = ReadPhysical<1>(vm, flags_slot)[0] & 0x3800;
  // DrawCtrls temporarily expands the maximized window by a cell on
  // every side. Read the normal bounds between border callbacks.
  const auto display=window_slot-offsetof(CTask,win_left)+offsetof(CTask,display_flags);
  const uint64_t border=!(ReadPhysical<1>(vm,display)[0]&DISPLAYF_NO_BORDER);
  const std::array<uint64_t,4> old_window{border,79-border,1+border,59-border};
  wait([&](const Cells &) {
    return ReadPhysical<4>(vm,window_slot)==old_window;
  },"The maximized command window did not settle");
  auto old_scroll = ReadPhysical<3>(vm, scroll_slot);
  auto restored = [&] {
    return ReadPhysical<1>(vm, font_slot)[0] == old_font &&
           ReadPhysical<1>(vm, draw_slot)[0] == old_draw &&
           ReadPhysical<1>(vm, anim_slot)[0] == old_anim &&
           (ReadPhysical<1>(vm, flags_slot)[0] & 0x3800) == old_flags &&
           ReadPhysical<4>(vm, window_slot) == old_window &&
           ReadPhysical<3>(vm, scroll_slot) == old_scroll &&
           ReadPhysical<2>(vm, pan_slot) == std::array<uint64_t, 2>{0, 0} &&
           ReadPhysical<2>(vm, hide_slot, 'b') == std::array<uint64_t, 2>{0, 0};
  };
  auto wait_restored = [&] {
    for (unsigned i = 0; i < 100; i++) {
      if (restored())
        return;
      std::this_thread::sleep_for(35ms);
    }
    auto compare=[](const char *field,const auto &before,const auto &after) {
      if (before!=after) {
        std::cerr<<field<<" expected";
        for (auto n:before) std::cerr<<' '<<std::hex<<n;
        std::cerr<<", found";
        for (auto n:after) std::cerr<<' '<<n;
        std::cerr<<std::dec<<'\n';
      }
    };
    compare("font",std::array{old_font},ReadPhysical<1>(vm,font_slot));
    compare("draw callback",std::array{old_draw},ReadPhysical<1>(vm,draw_slot));
    compare("animate task",std::array{old_anim},ReadPhysical<1>(vm,anim_slot));
    compare("document flags",std::array{old_flags},std::array{ReadPhysical<1>(vm,flags_slot)[0]&0x3800});
    compare("window",old_window,ReadPhysical<4>(vm,window_slot));
    compare("scroll",old_scroll,ReadPhysical<3>(vm,scroll_slot));
    compare("pan",std::array<uint64_t,2>{},ReadPhysical<2>(vm,pan_slot));
    compare("hide",std::array<uint64_t,2>{},ReadPhysical<2>(vm,hide_slot,'b'));
    throw std::runtime_error("Character graphics did not restore task and font state");
  };
  constexpr uint32_t water = 0x195E, land = 0xE020, tree = 0xE22A;
  auto map_visible = [&](const Cells &cells) {
    for (size_t y = 2; y < 58; y++)
      for (size_t x = 2; x < 78; x++)
        if (auto c = cells[y * 80 + x]; c != water && c != land && c != tree)
          return false;
    return std::count(cells.begin(), cells.end(), water) > 500 &&
           std::count(cells.begin(), cells.end(), land) > 200 &&
           std::count(cells.begin(), cells.end(), tree) > 200;
  };
  auto terrain_hash = [](const Cells &cells) {
    uint64_t hash = 0xCBF29CE484222325;
    for (size_t y = 8; y < 53; y++)
      for (size_t x = 8; x < 73; x++)
        for (unsigned shift = 0; shift < 32; shift += 8)
          hash = (hash ^ uint8_t(cells[y * 80 + x] >> shift)) * 0x100000001B3;
    return hash;
  };
  // Load identical test-only source on both guests. Long keyboard-entered
  // definitions and address commands can leave the terminal panned or still
  // editing when the host expects the observer's setup output.
  cmd("DocClear(,1);");
  if (reference)
    upload(fs::absolute("Linux/Fixtures/CharPanObserver.HC"),true);
  else
    cmd(R"(ExeFile("::/CharPanObserver.HC");)");
  // Column zero belongs to the window border (the reference spells its
  // title vertically there). Match the complete marker inside the window.
  const std::regex observer_marker(R"((?:^|\n). *CGPAN:([0-9A-Fa-f]+):END *\n)");
  std::smatch observer_match;
  std::string observer_screen;
  wait([&](const Cells &cells) {
    observer_screen=visible(cells);
    return std::regex_search(observer_screen,observer_match,observer_marker) &&
           observer_screen.find("T:/Home>",observer_match.position()+observer_match.length())!=std::string::npos;
  },"CharDemo pan observer setup did not finish");
  const auto pan_watch=std::stoull(observer_match[1].str(),nullptr,16);
  Check(in_memory(pan_watch,32),"Invalid CharDemo pan observer address");
  const auto initial_observer = ReadPhysical<4>(vm, pan_watch);
  Check(initial_observer==std::array<uint64_t,4>{},
        "CharDemo pan observer was not initialized");
  // Start the observer and enter the demo in one guest operation.
  cmd("CGRun;");
  wait([&](const Cells &) {
    const auto observed = ReadPhysical<4>(vm, pan_watch);
    return !observed[2] && observed[3] > initial_observer[3];
  },
       "CharDemo pan observer did not start");
  auto initial = wait(map_visible, "CharDemo did not draw its terrain");
  Check(terrain_hash(initial) == 0xB980E584B8EAAC9C,
        "CharDemo initial terrain differs from the pinned seed");
  snapshot("char-initial");
  constexpr std::array<uint64_t, 4> waves{
      0x0011AA440011AA44, 0x0022558800225588,
      0x0044AA110044AA11, 0x0088552200885522};
  uint64_t font = 0;
  for (unsigned i = 0; i < 100; i++) {
    font = ReadPhysical<1>(vm, font_slot)[0];
    if (font)
      Check(in_memory(font, ('^' + 1) * 8), "Invalid animated font buffer");
    if (font && font != old_font &&
        ReadPhysical<1>(vm, font + '*' * 8)[0] == 0x18187E7E3C3C18) {
      auto wave = ReadPhysical<1>(vm, font + '^' * 8)[0];
      if (std::find(waves.begin(), waves.end(), wave) != waves.end())
        break;
    }
    font = 0;
    std::this_thread::sleep_for(25ms);
  }
  Check(font != 0, "CharDemo did not install its animated font");
  Check(ReadPhysical<1>(vm, font + '*' * 8)[0] == 0x18187E7E3C3C18,
        "CharDemo tree glyph differs");
  std::set<uint64_t> observed;
  for (unsigned i = 0; i < 40 && observed.size() < waves.size(); i++) {
    auto wave = ReadPhysical<1>(vm, font + '^' * 8)[0];
    Check(std::find(waves.begin(), waves.end(), wave) != waves.end(),
          "Unexpected animated water glyph");
    observed.insert(wave);
    std::this_thread::sleep_for(45ms);
  }
  Check(observed.size() == waves.size(), "CharDemo did not animate all four water glyphs");
  Check(ReadPhysical<2>(vm, hide_slot, 'b') == std::array<uint64_t, 2>{1, 1},
        "CharDemo did not hide the last text row and column");
  auto matches_shift = [](const Cells &before, const Cells &after, int dx, int dy) {
    // Exclude the screen header and the panned last row/column.
    for (int y = 8; y < 53; y++)
      for (int x = 8; x < 73; x++)
        if (before[(y + dy) * 80 + x + dx] != after[y * 80 + x])
          return false;
    return true;
  };
  // A capture can include unfinished rows outside the checked rectangle.
  // Compare each viewport with the initial terrain, never those outer rows.
  int offset_x = 0, offset_y = 0;
  auto scroll = [&](const char *button, int dx, int dy, const char *name) {
    const size_t axis = dx ? 0 : 1;
    offset_x += dx;
    offset_y += dy;
    const auto start = ReadPhysical<4>(vm, pan_watch);
    key(button);
    std::array<uint64_t, 2> pan{};
    std::array<uint64_t, 4> observed{};
    bool shifted = false;
    Cells cells;
    try {
      cells = wait([&](const Cells &now) {
        pan = ReadPhysical<2>(vm, pan_slot);
        observed = ReadPhysical<4>(vm, pan_watch);
        shifted = matches_shift(initial, now, offset_x, offset_y);
        return observed[axis] > start[axis] && pan[0] == 7 && pan[1] == 7 && shifted;
      }, "CharDemo did not scroll exactly four cells");
    } catch (...) {
      std::cerr << name << " pan " << pan[0] << ' ' << pan[1]
                << " observer " << start[0] << ' ' << start[1] << ' ' << start[3]
                << " -> " << observed[0] << ' ' << observed[1] << ' ' << observed[3]
                << " shifted " << shifted << '\n';
      throw;
    }
    snapshot(name);
    return cells;
  };
  auto right = scroll("right", 4, 0, "char-right");
  auto down = scroll("down", 0, 4, "char-down");
  auto left = scroll("left", -4, 0, "char-left");
  auto up = scroll("up", 0, -4, "char-up");
  Check(terrain_hash(right) == 0x60215F375DAD5EB8 &&
            terrain_hash(down) == 0xE000320614958604 &&
            terrain_hash(left) == 0x25FF83C4E708EFD8 &&
            terrain_hash(up) == 0xB980E584B8EAAC9C,
        "CharDemo scrolled terrain differs from the pinned seed");
  Check(matches_shift(initial, up, 0, 0), "CharDemo did not return to its first viewport");
  key("ret");
  auto restart = wait([&](const Cells &cells) {
    return map_visible(cells) && !matches_shift(initial, cells, 0, 0);
  }, "CharDemo did not regenerate its map");
  Check(map_visible(restart), "CharDemo restart has no terrain");
  Check(terrain_hash(restart) == 0xA38CC20CF8367694,
        "CharDemo restarted terrain differs from the pinned seed");
  snapshot("char-restart");
  key("esc");
  wait_text("T:/Home>");
  wait_restored();
  snapshot("char-exit");
  wait([&](const Cells &) {
    return ReadPhysical<4>(vm, pan_watch)[2] == 2;
  }, "CharDemo pan observer did not stop");
  wait([&](const Cells &cells) {
    auto screen=visible(cells);
    auto done=screen.find("CGWATCH 2");
    return done!=std::string::npos && screen.find("T:/Home>",done)!=std::string::npos;
  },"CharDemo pan observer did not exit");
  cmd("CGDone;");
  wait([&](const Cells &cells) {
    auto screen=visible(cells);
    auto done=screen.find("CGDONE");
    return done!=std::string::npos && screen.find("T:/Home>",done)!=std::string::npos;
  },"CharDemo pan observer cleanup did not finish");
  std::cout << "CharDemo.HC animated all four glyphs, scrolled four ways, restarted and restored state\n";

  auto move_to = [&](int x, int y) {
    for (unsigned i = 0; i < 40; i++) {
      auto pos = ReadPhysical<2>(vm, mouse_slot);
      auto dx = x - int64_t(pos[0]), dy = y - int64_t(pos[1]);
      if (!dx && !dy)
        return;
      MouseMove(vm, std::clamp(dx, int64_t(-40), int64_t(40)) * 2,
                std::clamp(dy, int64_t(-40), int64_t(40)) * 2);
      std::this_thread::sleep_for(80ms);
    }
    throw std::runtime_error("Could not move the maze mouse to its target");
  };
  cmd("DocClear(,1);MsSet(240,416);");
  cmd(R"(ExeFile("::/Demo/Games/Maze.HC");)");
  wait_text("Draw a maze with left bttn.");
  wait_text("Solve maze starting at right click.");
  snapshot("maze-initial");
  constexpr uint32_t wall = 0x20000F20, start = 0xF2A, dot = 0xF2E;
  move_to(240, 416);
  MouseButton(vm, "left", true);
  wait([&](const Cells &cells) {
    return std::count(cells.begin(), cells.end(), wall) >= 1;
  }, "Maze left button did not draw a wall");
  for (int x = 248; x <= 288; x += 8) {
    move_to(x, 416);
    std::this_thread::sleep_for(100ms);
  }
  MouseButton(vm, "left", false);
  auto walls = wait([&](const Cells &cells) {
    return std::count(cells.begin(), cells.end(), wall) == 7;
  }, "Maze mouse drag did not draw a wall");
  for (size_t x = 30; x <= 36; x++)
    Check(walls[52 * 80 + x] == wall, "Maze wall coordinate differs");
  snapshot("maze-wall");
  move_to(264, 392);
  MouseButton(vm, "right", true);
  auto started = wait([&](const Cells &cells) {
    return std::count(cells.begin(), cells.end(), start) == 1;
  }, "Maze right click did not start solving");
  MouseButton(vm, "right", false);
  auto solved = wait([&](const Cells &cells) {
    return cells[53 * 80 + 37] == dot;
  }, "Maze did not follow a path around the wall");
  for (size_t i = 0; i < walls.size(); i++)
    if (walls[i] == wall)
      Check(solved[i] == wall, "Maze solution overwrote a wall");
  auto start_at = std::find(started.begin(), started.end(), start) - started.begin();
  Check(start_at == 49 * 80 + 33 && solved[start_at] == start,
        "Maze starting point differs");
  constexpr std::array<size_t, 8> path_cells{
      50 * 80 + 33, 51 * 80 + 33, 51 * 80 + 34, 51 * 80 + 35,
      51 * 80 + 36, 51 * 80 + 37, 52 * 80 + 37, 53 * 80 + 37};
  for (auto i : path_cells)
    Check(solved[i] == dot, "Maze solution path differs");
  snapshot("maze-solved");
  // Wait for the solver to reach the bottom before giving its GetChar a key.
  wait([&](const Cells &cells) {
    return std::count(cells.begin() + 57 * 80, cells.end(), dot) > 0;
  }, "Maze solver did not reach the lower boundary");
  std::this_thread::sleep_for(600ms);
  key("ret");
  wait([&](const Cells &cells) {
    return std::count(cells.begin(), cells.end(), wall) == 0 &&
           std::count(cells.begin(), cells.end(), start) == 0 &&
           std::count(cells.begin() + 3 * 80, cells.end(), dot) == 0 &&
           visible(cells).find("Draw a maze with left bttn.") != std::string::npos;
  }, "Maze did not clear its board after solving");
  snapshot("maze-reset");
  key("esc");
  wait_text("T:/Home>");
  wait_restored();
  snapshot("maze-exit");
  std::cout << "Maze.HC drew a wall, solved around it, cleared and restored state\n";
}
