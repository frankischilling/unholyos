#pragma once

constexpr std::string_view composite_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr CTextProbe composite_probe{
    "gr-composite","/GrCompositeProbe.HC","/GrCompositeProbe.BIN.Z",
    "Composite heap ","DONE","Composite heap FFF DONE\n",composite_exceptions,true};

inline void CCharacterGraphicsTest::RunSpriteDrawing()
{
  cmd("WinMax;AutoComplete(0);DocClear(,1);gr.fp_draw_ms=NULL;");
  if (reference)
    upload("Linux/Fixtures/SpriteMenuProbe.HC", true);
  else
    cmd(R"hc(DocClear(,1);ExeFile2("::/SpriteMenuProbe.HC");0;)hc");
  cmd(R"("SPMOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = addresses("SPMOUSE ", {16, 1, 1});
  cmd(R"("SPANCHOR %X %X %X\n",&sprite_menu_x,&sprite_menu_y,&sys_focus_task;)");
  const auto anchor = addresses("SPANCHOR ", {8, 8, 8});
  const auto owner = ReadPhysical<1>(vm, anchor[2])[0];
  Check(in_memory(owner, sizeof(CTask)), "Missing sprite drawing task");
  const auto choose = [&](std::string_view label) {
    click_cell(visible(wait_text(label)).find(label), mouse);
  };
  const auto choose_main = [&](std::string_view label) {
    size_t pos = std::string::npos;
    const auto failure = "Missing drawing menu item " + std::string(label);
    wait(
        [&](const Cells &cells) {
          const auto screen = visible(cells);
          const auto header = screen.find("Sprite Main Menu");
          const auto footer =
              screen.find("Right-Click to get back to this menu.", header);
          if (footer == std::string::npos)
            return false;
          const auto col = footer % 81;
          for (size_t row = header / 81 + 1; row < footer / 81; ++row) {
            const auto start = row * 81 + col;
            if (screen.compare(start, label.size(), label) == 0 &&
                screen[start + label.size()] == ' ') {
              pos = start;
              return true;
            }
          }
          return false;
        },
        failure.c_str());
    click_cell(pos, mouse);
  };
  const auto wait_for_action = [&](std::string_view title) {
    const auto failure =
        "The sprite drawing action did not take the pointer: " +
        std::string(title);
    wait(
        [&](const Cells &cells) {
          if (visible(cells).find("Sprite Main Menu") != std::string::npos ||
              ReadPhysical<1>(vm, anchor[2])[0] != owner ||
              ReadPhysical<1>(vm, owner + offsetof(CTask, popup_task))[0])
            return false;
          const auto name =
              ReadPhysical<4>(vm, owner + offsetof(CTask, task_title));
          const std::string_view raw(
              reinterpret_cast<const char *>(name.data()), sizeof(name));
          return raw.starts_with(title) && raw[title.size()] == '\0';
        },
        failure.c_str());
  };
  vm.ResetDeadline(210s);
  cmd("SpriteMenuProbe(7);");
  wait_text("Sprite resource probe");
  key("ctrl-r");
  wait_text("Sprite SideBar");
  wait_text("Sprite Main Menu");
  const auto draw_x = int64_t(ReadPhysical<1>(vm, anchor[0])[0]) + 4,
             draw_y = int64_t(ReadPhysical<1>(vm, anchor[1])[0]) + 3;
  const auto at = [&](int64_t x, int64_t y, bool right = false) {
    click_pixel(draw_x + x, draw_y + y, mouse, right);
  };
  const auto draw_drag = [&](int64_t x1, int64_t y1, int64_t x2, int64_t y2,
                             int64_t tolerance = 1) {
    move_pointer(draw_x + x1, draw_y + y1, mouse, tolerance);
    pointer_button(true, mouse);
    move_pointer(draw_x + x2, draw_y + y2, mouse, tolerance);
    pointer_button(false, mouse);
  };
  const auto draw_menu = [&] { wait_text("Sprite Main Menu"); };
  const auto choose_range = [&](std::string_view title,
                                std::string_view value) {
    size_t pos = std::string::npos;
    wait(
        [&](const Cells &cells) {
          const auto screen = visible(cells);
          const auto header = screen.rfind(title);
          if (header == std::string::npos ||
              screen.find("Sprite Main Menu") != std::string::npos)
            return false;
          for (size_t row = header / 81 + 1; row < screen.size() / 81; ++row) {
            const auto line = std::string_view(screen).substr(row * 81, 80);
            const auto col = header % 81;
            if (col + value.size() < line.size() &&
                line.substr(col, value.size()) == value &&
                line[col + value.size()] == ' ') {
              pos = row * 81 + col;
              return true;
            }
          }
          return false;
        },
        "The sprite drawing range chooser did not open");
    click_cell(pos, mouse);
  };
  const auto begin_draw = [&](const char *tool) {
    choose_main(tool);
    wait_for_action(tool);
  };
  const auto finish_draw = [&] {
    at(175, 128, true);
    draw_menu();
  };

  choose_main("Color (4-bit)");
  choose("LTGREEN");
  draw_menu();
  choose_main("Thick");
  choose_range("Thick", "3");
  draw_menu();
  choose_main("Transform Off");
  draw_menu();

  begin_draw("Point");
  at(22, 24);
  finish_draw();
  begin_draw("Line");
  draw_drag(32, 30, 48, 30);
  finish_draw();
  begin_draw("Arrow");
  draw_drag(52, 30, 66, 39);
  finish_draw();
  begin_draw("Rect");
  draw_drag(102, 54, 92, 47);
  finish_draw();
  begin_draw("Circle");
  draw_drag(116, 47, 119, 51);
  finish_draw();
  begin_draw("Ellipse");
  draw_drag(130, 54, 146, 62);
  at(138, 67);
  finish_draw();
  choose_main("Polygon");
  choose_range("Num of Sides", "5");
  wait_for_action("Polygon");
  draw_drag(152, 66, 168, 74);
  at(168, 74);
  draw_menu();

  begin_draw("PolyLine");
  at(28, 76);
  at(34, 81);
  at(42, 77);
  at(44, 82, true);
  finish_draw();
  begin_draw("BSpline3 Closed");
  at(62, 76);
  at(74, 83);
  at(80, 75);
  at(84, 86, true);
  finish_draw();
  begin_draw("PolyPoint");
  draw_drag(100, 84, 105, 84);
  finish_draw();

  choose_main("Planar Symmetry");
  wait_text("Right-click to turn-off symmetry.");
  choose("OKAY");
  wait_for_action("Planar Symmetry");
  draw_drag(42, 108, 58, 116);
  draw_menu();
  choose_main("Planar Symmetry");
  wait_text("Right-click to turn-off symmetry.");
  choose("OKAY");
  wait_for_action("Planar Symmetry");
  finish_draw();

  const auto capture_prompt = [&] {
    wait_text("Drag-out a rect for the extents of the");
    choose("OKAY");
  };
  choose_main("Insert Scrn-Captured BitMap");
  capture_prompt();
  wait_for_action("Insert Scrn BitMap");
  draw_drag(100, 51, 94, 48, 0);
  draw_menu();
  choose_main("Insert Transparent Scrn-Captured BitMap");
  wait_text("Color to Become Transparent");
  choose("LTGREEN");
  capture_prompt();
  wait_for_action("Insert Transparent Scrn BitMap");
  draw_drag(94, 48, 100, 51, 0);
  draw_menu();

  const auto text_prompt = [&](std::string_view tool) {
    choose_main(tool);
    wait_text("Enter text and press <ESC>.");
  };
  text_prompt("Text");
  key("esc");
  draw_menu();
  const auto place_text = [&](std::string_view tool, int64_t x, int64_t y) {
    key("esc");
    wait_for_action(tool);
    move_pointer(draw_x + x, draw_y + y, mouse, 0);
    pointer_button(true, mouse);
    snapshot(tool == "Text"       ? "text-preview"
             : tool == "Text Box" ? "text-box-preview"
                                  : "text-diamond-preview");
    if (tool == "Text Diamond") {
      const auto frame = FileRead(dir / "text-diamond-preview.ppm");
      constexpr std::string_view header = "P6\n640 480\n255\n";
      Check(HasBytes(frame, 0, header) &&
                frame.size() == header.size() + 640 * 480 * 3,
            "Invalid sprite preview frame");
      const auto green = [&](int64_t dx, int64_t dy) {
        const auto px = draw_x + x + dx, py = draw_y + y + dy;
        if (px < 0 || px >= 640 || py < 0 || py >= 480)
          return false;
        const auto off = header.size() + (py * 640 + px) * 3;
        return frame[off + 1] > frame[off] && frame[off + 1] > frame[off + 2];
      };
      Check(green(-42, 0) && green(42, 0) && green(0, -16) && green(0, 16),
            "Text diamond preview has incorrect outline extents");
    }
    pointer_button(false, mouse);
    draw_menu();
  };
  text_prompt("Text");
  type("a%b");
  place_text("Text", 182, 125);
  text_prompt("Text Box");
  type("box");
  key("ret");
  type("two");
  place_text("Text Box", 236, 142);
  text_prompt("Text Diamond");
  type("diamond");
  place_text("Text Diamond", 310, 162);

  choose_main("Exit  Sprite");
  wait(
      [&](const Cells &cells) {
        return visible(cells).find("Sprite SideBar") == std::string::npos;
      },
      "The sprite main menu stayed open after drawing");
  key("esc");
  const auto drawing = addresses("SPMENUB7 ", {1, 8, 1});
  const auto drawing_size = ReadPhysical<1>(vm, drawing[1])[0];
  constexpr size_t bitmap_offset = 274, bitmap_header = 17, stride = 8,
                   width = 7, height = 4,
                   bitmap_size = bitmap_header + height * stride;
  Check(drawing_size && drawing_size < 1024 && in_memory(drawing[0], drawing_size),
        "Invalid drawn sprite buffer");
  const auto drawn_path = dir / "sprite-menu-drawing.bin";
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
             std::to_string(drawing[0]) + R"(,"size":)" +
             std::to_string(drawing_size) + R"(,"filename":")" +
             drawn_path.string() + R"("}})");
  auto bytes = FileRead(drawn_path);
  constexpr size_t text_offset = bitmap_offset + 2 * bitmap_size;
  Check(bytes.size() == text_offset + (9 + 4) + (9 + 8) + (9 + 8) + 1,
        "Invalid drawn sprite extent");
  auto shapes = Bytes(bytes.begin(), bytes.begin() + bitmap_offset);
  shapes.push_back(0);
  constexpr uint32_t expected[]{0xEB2FA072};
  CheckSpriteFrames(shapes, shapes.size(), expected);
  const auto check_bitmap = [&](size_t off, uint8_t color) {
    Check(bytes[off] == 23 && !ReadLE(bytes, off + 1, 8) &&
              ReadLE(bytes, off + 9, 4) == width &&
              ReadLE(bytes, off + 13, 4) == height,
          "Captured sprite has incorrect type, origin, or extents");
    for (size_t y = 0; y < height; ++y)
      for (size_t x = 0; x < stride; ++x)
        Check(bytes[off + bitmap_header + y * stride + x] ==
                  (x < width ? color : 0xFF),
              "Captured sprite pixels or row padding differ");
  };
  check_bitmap(bitmap_offset, 10);
  check_bitmap(bitmap_offset + bitmap_size, 0xFF);
  size_t off = text_offset;
  const auto check_text = [&](uint8_t type, int64_t x, int64_t y,
                              std::string_view str) {
    Check(bytes.at(off) == type &&
              ReadLE(bytes, off + 1, 4) == uint64_t(x + 4) &&
              ReadLE(bytes, off + 5, 4) == uint64_t(y + 3) &&
              HasBytes(bytes, off + 9, str) &&
              bytes.at(off + 9 + str.size()) == 0,
          "Placed sprite text differs in type, location, or contents");
    off += 9 + str.size() + 1;
  };
  check_text(27, 182, 125, "a%b");
  check_text(28, 236, 142, "box\ntwo");
  check_text(29, 310, 162, "diamond");
  Check(off + 1 == bytes.size() && bytes.back() == 0,
        "Drawn sprite stream has no terminator");
  cmd("Free(sprite_menu_body);");
  std::cout << "Drew sprite shapes, added screen captures, and placed text "
               "through the main menu\n";
}

static bool IsSpriteDrawingMode(std::string_view mode)
{
  return mode == "--sprite-drawing" || mode == "--sprite-drawing-reference" ||
         mode == "--sprite-bitmap" || mode == "--sprite-bitmap-reference" ||
         mode == "--sprite-mesh-editor" || mode == "--sprite-mesh-editor-reference";
}

static int TestSpriteDrawing(int argc, char **argv, bool reference)
{
  const auto mode = std::string_view(argv[1]);
  const bool mesh = mode.starts_with("--sprite-mesh-editor");
  if (argc != 4 && argc != 5 &&
      !(mesh && argc == 6 && std::string_view(argv[5]) == "2"))
    return 1;
  char path[] = "/tmp/unholyos-sprite-drawing-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const auto dir = argc >= 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    fs::create_directories(dir);
    const bool bitmap = mode.starts_with("--sprite-bitmap");
    const auto *fixture = mesh ? "SpriteMeshEditorProbe.HC" :
                          bitmap ? "SpriteBitMapProbe.HC" : "SpriteMenuProbe.HC";
    if (!reference) {
      VerifyHostModuleMedia(argv[3], std::string("Linux/Fixtures/") + fixture,
                            fixture);
      if (bitmap) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/SpriteBitMapOpsProbe.HC",
                              "SpriteBitMapOpsProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/SpriteBitMapCancelProbe.HC",
                              "SpriteBitMapCancelProbe.HC");
      }
    }
    CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false,
                reference, false, {}, argc == 6 ? argv[5] : "1");
    vm.Connect();
    const auto boot = reference ? "" : vm.Boot(dir / "serial.log");
    CCharacterGraphicsTest test{.vm = vm,
                                .dir = dir,
                                .boot = boot,
                                .reference = reference,
                                .tic = false,
                                .breaks = false,
                                .screen_capture = false,
                                .spline = false,
                                .flood_fill = false,
                                .blot = false,
                                .sprite_flood = false,
                                .music_demo = false,
                                .text_probes = {},
                                .module_files = {},
                                .memory_limit = 0x20000000,
                                .startup_output = {},
                                .stock = CStockStartup::None,
                                .desktop = CDesktopTest::SpriteCode};
    test.WaitDesktop("T:/Home>");
    if (mesh)
      test.RunSpriteMesh(argc == 6);
    else if (bitmap)
      test.RunSpriteBitMap();
    else
      test.RunSpriteDrawing();
    vm.Quit();
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << "\nEvidence: " << dir << '\n';
    return 1;
  }
}
