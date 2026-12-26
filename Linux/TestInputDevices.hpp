#pragma once

static void DriveKeyboard(CMonitor &vm, const fs::path &serial)
{
  auto key = [&](const char *name) {
    Check(vm.Hmp(std::string("sendkey ") + name + " 60").find(
              R"("return": "")") != std::string::npos,
          "QEMU rejected a keyboard event");
    std::this_thread::sleep_for(120ms);
  };

  vm.WaitSerial(serial, "kbd wait key\n");
  StopAtIdle(vm);
  Check(ReadPhysical<1>(vm, 0x100318)[0] & 0x200,
        "GetKey did not block Adam on its message queue");
  vm.Command(R"({"execute":"cont"})");
  key("up");
  vm.WaitSerial(serial, "kbd wait char\n");
  key("shift-a");
  vm.WaitSerial(serial, "<ESC> to Exit\n");
  for (const char *name : {"b", "shift-c", "right",
                           "caps_lock", "d", "caps_lock", "d", "esc"})
    key(name);
}

static void DriveMouse(CMonitor &vm, const fs::path &serial)
{
  auto button = [&](const char *name, bool down) {
    MouseButton(vm, name, down);
  };
  vm.WaitSerial(serial, "mouse ready ");
  MouseMove(vm, 20, -12);
  vm.WaitSerial(serial, "mouse msg 4 ");
  button("left", true);
  vm.WaitSerial(serial, "mouse msg 5 ");
  button("left", false);
  vm.WaitSerial(serial, "mouse msg 6 ");
  button("right", true);
  vm.WaitSerial(serial, "mouse msg 9 ");
  button("right", false);

  vm.WaitSerial(serial, "mouse wheel ready");
  button("wheel-up", true);
  button("wheel-up", false);
  vm.WaitSerial(serial, "mouse wheel back");
  button("wheel-down", true);
  button("wheel-down", false);

  vm.WaitSerial(serial, "mouse double ready");
  for (unsigned i = 0; i < 2; ++i) {
    button("left", true);
    std::this_thread::sleep_for(135ms);
    button("left", false);
    std::this_thread::sleep_for(135ms);
  }
}

static void DrivePalette(CMonitor &vm, const fs::path &serial)
{
  const auto screen = serial.parent_path() / "palette.ppm";
  auto count_pixels = [&](uint8_t blue) {
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               screen.string() + R"("}})");
    const auto rgb = ReadVGA(screen);
    unsigned pixels = 0;
    for (size_t i = 0; i < rgb.size(); i += 3)
      pixels += rgb[i] == 255 && rgb[i + 1] == 255 && rgb[i + 2] == blue;
    return pixels;
  };
  vm.WaitSerial(serial, "palette yellow ");
  const auto yellow = count_pixels(0);
  Check(yellow > 50, "The VGA palette did not recolor the boot text");
  vm.Command(
      R"({"execute":"human-monitor-command","arguments":{"command-line":"sendkey p 65"}})");
  vm.WaitSerial(serial, "palette restored ");
  Check(count_pixels(255) == yellow,
        "The VGA palette did not restore the boot text");
}

static void DriveLines(CMonitor &vm, const fs::path &serial)
{
  auto output = vm.WaitSerial(serial, "UnholyOS: executing /Lines.HC\r\n");
  std::smatch address;
  Check(std::regex_search(
            output, address,
            std::regex(R"(UnholyOS: raster context (0x[0-9a-f]+))")),
        "Missing the raster bitmap address");
  auto canvas = std::stoull(address[1].str(), nullptr, 16);
  bool drew = false;
  for (unsigned i = 0; i < 80; i++) {
    if ((ReadPhysical<1>(vm, canvas)[0] & 255) != 255) {
      drew = true;
      break;
    }
    std::this_thread::sleep_for(15ms);
  }
  Check(drew, "The original Lines.HC did not draw into the screen context");
  const auto screen = serial.parent_path() / "lines.ppm";
  bool visible = false;
  for (unsigned i = 0; i < 50 && !visible; i++) {
    std::this_thread::sleep_for(80ms);
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               screen.string() + R"("}})");
    const auto image = ReadVGA(screen);
    for (size_t pixel = 0; pixel < image.size(); pixel += 3)
      if (image[pixel] != image[pixel + 1] || image[pixel + 1] != image[pixel + 2]) {
        visible = true;
        break;
      }
  }
  Check(visible, "Lines.HC did not reach the VGA display");
  vm.Command(
      R"({"execute":"human-monitor-command","arguments":{"command-line":"sendkey x 65"}})");
  auto done = vm.WaitSerial(
      serial, "UnholyOS: finished /Lines.HC, checks 0x0000000000000001");
  CheckProgramOutput(done, "/Lines.HC", "", '1');
  Check(ReadPhysical<1>(vm, canvas)[0] == UINT64_MAX,
        "Lines.HC did not clear its bitmap on exit");
}

struct CCursorPhase
{
  const char *name, *key;
  size_t x, y, zoom;
  std::array<uint8_t, 3> bg, fg;
  size_t box_w, box_h;
};

static void CheckCursorPhase(CMonitor &vm, const fs::path &dir,
                             const CCursorPhase &phase)
{
  const auto path = dir / (std::string("cursor-") + phase.name + ".ppm");
  vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
             path.string() + R"("}})");
  const auto image = ReadVGA(path);
  for (size_t y = 0; y < 10 * phase.zoom; ++y)
    for (size_t x = 0; x < 10 * phase.zoom; ++x) {
      auto px = x / phase.zoom, py = y / phase.zoom;
      const bool cursor =
          phase.box_w
              ? px < phase.box_w && py < phase.box_h
              : (px == py && px <= 8) || (!px && py <= 4) || (!py && px <= 4);
      const auto &color = cursor ? phase.fg : phase.bg;
      auto offset = ((phase.y + y) * 640 + phase.x + x) * 3;
      if (!std::equal(color.begin(), color.end(), image.begin() + offset))
        throw std::runtime_error(std::string("The VGA cursor differs during ") +
                                 phase.name + " at " + std::to_string(x) + "," +
                                 std::to_string(y));
    }
}

static void DriveCursor(CMonitor &vm, const fs::path &serial)
{
  constexpr std::array<uint8_t, 3> blue{0, 0, 168}, yellow{255, 255, 87},
      cyan{0, 168, 168}, purple{168, 0, 168}, black{}, white{255, 255, 255};
  constexpr CCursorPhase phases[]{
      {"normal", "n", 160, 128, 1, blue, yellow, 0, 0},
      {"left", "l", 172, 136, 1, blue, cyan, 0, 0},
      {"right", "r", 184, 142, 1, blue, purple, 0, 0},
      {"hidden", "h", 184, 142, 1, blue, blue, 0, 0},
      {"custom", "c", 160, 128, 1, blue, yellow, 5, 4},
      // WinMgrTask clears the synthetic grab during CursorWait. Ctrl is up.
      {"grab", "g", 160, 128, 1, blue, yellow, 5, 4},
      {"shortcut", "ctrl-alt-z", 0, 0, 0, {}, {}, 0, 0},
      {"zoom", "z", 320, 240, 2, blue, yellow, 0, 0},
      {"recenter", "m", 324, 240, 2, black, white, 0, 0},
  };

  for (const auto &phase : phases) {
    vm.WaitSerial(serial, std::string("cursor ") + phase.name + "\n");
    if (phase.zoom)
      CheckCursorPhase(vm, serial.parent_path(), phase);
    vm.Command(
        R"({"execute":"human-monitor-command","arguments":{"command-line":"sendkey )" +
        std::string(phase.key) + R"( 65"}})");
  }
}

constexpr std::string_view cursor_output =
    "cursor normal\n"
    "cursor left\n"
    "cursor right\n"
    "cursor hidden\n"
    "cursor custom\n"
    "cursor grab\n"
    "cursor shortcut\n"
    "cursor zoom state 2 0 8 3FE0000000000000 3FE0000000000000 "
    "3FE0000000000000 80 64 8\n"
    "cursor zoom\n"
    "cursor zoom state 2 168 150 3FE0000000000000 3FE0000000000000 "
    "3FE0000000000000 80 64 8\n"
    "cursor recenter\n"
    "cursor zoom state 3 224 190 3FD5555555555555 3FD5555555555555 "
    "3FD5555555555555 163 132 10\n"
    "cursor zoom state 1 0 0 3FF0000000000000 3FF0000000000000 "
    "3FF0000000000000 -171 -144 -2\n"
    "cursor done\n";

static void DriveGrid(CMonitor &vm, const fs::path &serial)
{
  vm.WaitSerial(serial, "UnholyOS: executing /Grid.HC\r\n");
  auto wait_square = [&](size_t x0, size_t y0, bool moved) {
    auto path = serial.parent_path() / "grid.ppm";
    for (unsigned i = 0; i < 35; i++) {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 path.string() + R"("}})");
      const auto image = ReadVGA(path);
      bool match = true;
      for (size_t y = 0; y < 9; ++y)
        for (size_t x = 0; x < 9; ++x) {
          auto pixel = ((y0 + y) * 640 + x0 + x) * 3;
          uint8_t color = x < 5 && y < 5 ? 255 : 0;
          match &= image[pixel] == color && image[pixel + 1] == color &&
                   image[pixel + 2] == color;
        }
      if (moved)
        match &= image[(160 * 640 + 160) * 3] == 0;
      if (match)
        return;
      std::this_thread::sleep_for(45ms);
    }
    throw std::runtime_error("The Grid.HC cursor did not snap to its new cell");
  };

  wait_square(160, 160, false);
  vm.Command(
      R"({"execute":"input-send-event","arguments":{"events":[{"type":"rel","data":{"axis":"x","value":24}},{"type":"rel","data":{"axis":"y","value":24}}]}})");
  wait_square(170, 170, true);
  vm.Command(
      R"({"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":true}}]}})");
  auto done = vm.WaitSerial(
      serial, "UnholyOS: Grid restored the cursor and mouse grid");
  vm.Command(
      R"({"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":false}}]}})");
  CheckProgramOutput(done, "/Grid.HC", "", '1');
}

constexpr std::string_view function_ptr_output =
    "function pointers 42 13 35 29 213 7 9\n"
    "function pointer float 7 24\n"
    "function pointer target 27\n"
    "function pointer rebound 207\n";

constexpr std::string_view variadic_output =
    "variadic direct 9 219 114 0 308\n"
    "variadic raw 73 mutate 213 recurse 10\n"
    "variadic order 206 321\n"
    "variadic cleanup 103000\n";

constexpr std::string_view variadic_ptr_output =
    "variadic pointer 3 211 0 108 211\n"
    "variadic pointer cleanup 30600\n";

constexpr std::string_view file_copy_output =
    "Copying B:/CopySrc.BIN to B:/CopyDst.BIN\n"
    "Copying B:/CopySrc.BIN to B:/CopyDst.BIN.Z\n"
    "Copying B:/CopyDst.BIN.Z to B:/CopyDst.BIN\n"
    "Copying B:/CopySrc.BIN to B:/CopyDst.BIN.C\n"
    "Copying ::/StartOS.HC.Z to B:/CopyArchive.HC.Z\n"
    "Copying B:/CopyEmpty.BIN to B:/CopyEmpty2.BIN\n"
    "File copy probe FF\n";

constexpr std::string_view file_operations_output =
    "Make Directory:B:/Ops\n"
    "Make Directory:B:/Ops/Sub\n"
    "Make Directory:B:/Ops/Sub/Deep\n"
    "Make Directory:B:/Ops/Empty\n"
    "Make Directory:B:/Pick\n"
    "Copying B:/Ops/A.TXT to B:/Pick/A.TXT\n"
    "Copying B:/Pick/A.TXT to B:/Pick/R.TXT\n"
    "Del A.TXT\n"
    "Make Directory:B:/Clone/Empty\n"
    "Make Directory:B:/Clone/Sub\n"
    "Make Directory:B:/Clone/Sub/Deep\n"
    "Copying B:/Ops/Sub/Deep/D.TXT to B:/Clone/Sub/Deep/D.TXT\n"
    "Copying B:/Ops/Sub/E.BIN.Z to B:/Clone/Sub/E.BIN.Z\n"
    "Copying B:/Ops/Sub/C.TXT to B:/Clone/Sub/C.TXT\n"
    "Copying B:/Ops/B.BIN to B:/Clone/B.BIN\n"
    "Copying B:/Ops/A.TXT to B:/Clone/A.TXT\n"
    "tree count 9\n"
    "Make Directory:B:/Txt/Empty\n"
    "Make Directory:B:/Txt/Sub\n"
    "Make Directory:B:/Txt/Sub/Deep\n"
    "Copying B:/Ops/Sub/Deep/D.TXT to B:/Txt/Sub/Deep/D.TXT\n"
    "Copying B:/Ops/Sub/C.TXT to B:/Txt/Sub/C.TXT\n"
    "Copying B:/Ops/A.TXT to B:/Txt/A.TXT\n"
    "masked tree count 7\n"
    "Del D.TXT\n"
    "Del C.TXT\n"
    "Del Deep\n"
    "Del E.BIN.Z\n"
    "Del Empty\n"
    "Del Sub\n"
    "Del B.BIN\n"
    "Del Clone\n"
    "Del D.TXT\n"
    "Del Deep\n"
    "Del C.TXT\n"
    "Del Empty\n"
    "Del Sub\n"
    "Del A.TXT\n"
    "Del Txt\n"
    "Del R.TXT\n"
    "Del Pick\n"
    "Del Reclaim.BIN\n"
    "Del Guard.BIN\n"
    "Del D.TXT\n"
    "Del Deep\n"
    "Del C.TXT\n"
    "Del E.BIN.Z\n"
    "Del Sub\n"
    "Del Empty\n"
    "Del A.TXT\n"
    "Del B.BIN\n"
    "Del Ops\n"
    "File operations probe FFF\n";

constexpr std::string_view file_operations_exceptions[]{"BlkDev"};
constexpr CTextProbe file_operations_probes[]{
    {"file-operations","/FileOperationsProbe.HC","","Make Directory:B:/Ops",
     "File operations probe FFF",file_operations_output,file_operations_exceptions}};

constexpr std::string_view class_meta_output =
    "age:44 default:38\n"
    "color: default:4\n"
    "rank:3 default:3 Admiral\n"
    "age:22 default:38 percentile: 54.20\n"
    "rank:2 default:5\n"
    "serial_num: 55555 default:123456\n";

constexpr std::string_view last_class_output =
    "Lastclass names I64i I64i I64i F64\n"
    "Lastclass probe 0F\n";

constexpr std::string_view class_report_output =
    "report static:\n"
    "Class:\"ReportBase\"\n"
    "00000000 marker              :1234 \n"
    "Class:\"ReportRecord\"\n"
    "00000002 ch                  :A\n"
    "41 \n"
    "00000003 name                :                                   Hello\n"
    "48 65 6C 6C 6F 00 \n"
    "00000009 caption             :                                   World\n"
    "\n"
    "00000011 small               :FFFFFFFFFFFFFFFE \n"
    "00000013 number              :00001234 \n"
    "00000017 total               :0123456789ABCDEF \n"
    "0000001F wide                :123456789 \n"
    "00000027 real                :1.500000000000e0 \n"
    "0000002F samples             :0001 0002 0003 \n"
    "00000035 +] inner\n"
    "0000003D missing             :0000000000000000\n"
    "Class report 7FF data 20\n";

static void DriveDocFrame(CMonitor &vm, const fs::path &serial)
{
  constexpr std::array<uint8_t, 3> black{}, blue{0, 0, 168}, red{168, 0, 0},
      green{0, 168, 0}, yellow{255, 255, 87}, white{255, 255, 255};

  auto key = [&](const char *name) {
    vm.Command(
        R"({"execute":"human-monitor-command","arguments":{"command-line":"sendkey )" +
        std::string(name) + R"( 65"}})");
  };
  auto matches = [](const Bytes &image, size_t col, size_t row, uint64_t glyph,
                    const auto &fg, const auto &bg) {
    for (size_t y = 0; y < 8; y++)
      for (size_t x = 0; x < 8; x++) {
        const auto &expected = (glyph >> (y * 8 + x)) & 1 ? fg : bg;
        auto pixel = ((row * 8 + y) * 640 + col * 8 + x) * 3;
        if (!std::equal(expected.begin(), expected.end(), image.begin() + pixel))
          return false;
      }
    return true;
  };
  auto cell = [&](const Bytes &image, size_t col, size_t row, uint64_t glyph,
                  const auto &fg, const auto &bg) {
    if (!matches(image, col, row, glyph, fg, bg))
      throw std::runtime_error("DolDoc VGA cell differs at " +
                               std::to_string(col) + "," + std::to_string(row));
  };
  // The serial marker can arrive before the VGA update. The guest waits for
  // a key at each stage, so use the cell that changes in every frame.
  auto capture = [&](const char *phase, uint64_t glyph, const auto &fg,
                     const auto &bg) {
    vm.WaitSerial(serial, std::string("doc frame ") + phase + "\n");
    auto path = serial.parent_path() / (std::string("doc-") + phase + ".ppm");
    for (unsigned attempt = 0; attempt < 25; ++attempt) {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 path.string() + R"("}})");
      auto image = ReadVGA(path);
      if (matches(image, 36, 27, glyph, fg, bg))
        return image;
      std::this_thread::sleep_for(45ms);
    }
    throw std::runtime_error(std::string("DolDoc VGA cell 36,27 differs at ") +
                             phase);
  };

  constexpr uint64_t six = 0x003C66663E060C38, tee = 0x001818181818187E;
  auto lower = capture("lower", six, white, blue);
  cell(lower, 30, 24, 0x006666667E66663C, white, blue); // A
  cell(lower, 31, 25, 0, white, blue);
  cell(lower, 38, 25, 0x000606063E06067E, white, blue);  // F after the tab
  cell(lower, 30, 26, 0x00C6C6D6D6FEEEC6, white, red);   // M
  cell(lower, 30, 28, 0xFF3C666666666666, white, blue);  // Underlined U
  cell(lower, 30, 29, 0x007E18181818187E, blue, white);  // Inverted I
  cell(lower, 29, 23, 0x181818F800000000, yellow, blue); // Top-left corner
  cell(lower, 31, 23, 0x006666667E666666, yellow, blue); // Border document H
  key("a");

  auto overlap = capture("overlap", tee, yellow, green);
  cell(overlap, 30, 24, 0x006666667E66663C, white, blue);
  key("o");

  capture("uncovered", six, white, blue);
  key("r");

  auto cleared = capture("cleared", 0, white, black);
  cell(cleared, 30, 24, 0, white, black);
  key("c");
}

constexpr std::string_view doc_frame_output = "doc depth 0\n"
                                              "doc frame lower\n"
                                              "doc depth 1\n"
                                              "doc frame overlap\n"
                                              "doc depth 0\n"
                                              "doc frame uncovered\n"
                                              "doc frame cleared\n";

static void DriveDocButton(CMonitor &vm, const fs::path &serial)
{
  auto button = [&](bool down) {
    vm.Command(
        std::string(
            R"({"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":"left","down":)") +
        (down ? "true" : "false") + R"(}}]}})");
  };
  auto check_corner = [&](size_t row, uint64_t glyph, const char *phase) {
    auto path =
        serial.parent_path() / (std::string("button-") + phase + ".ppm");
    for (unsigned attempt = 0; attempt < 25; ++attempt) {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 path.string() + R"("}})");
      auto image = ReadVGA(path);
      bool match = true;
      for (size_t y = 0; y < 8; ++y) {
        for (size_t x = 0; x < 8; ++x) {
          size_t pixel = ((row * 8 + y) * 640 + 19 * 8 + x) * 3;
          bool ink = (glyph >> (y * 8 + x)) & 1;
          match &= image[pixel] == (ink ? 255 : 0) &&
                   image[pixel + 1] == (ink ? 255 : 0) &&
                   image[pixel + 2] == (ink ? 255 : 168);
        }
      }
      if (match)
        return;
      std::this_thread::sleep_for(45ms);
    }
    throw std::runtime_error(
        std::string("DolDoc button corner differs during ") + phase);
  };

  constexpr uint64_t single = 0x181818F800000000, solid = 0x6C6C6CEC0CFC0000;
  vm.WaitSerial(serial, "doc button ready\n");
  check_corner(20, single, "ready");
  button(true);
  check_corner(20, solid, "pressed");
  button(false);
  vm.WaitSerial(serial, "doc button exit ready\n");
  check_corner(20, single, "released");
  check_corner(22, single, "exit");
  button(true);
  check_corner(22, solid, "exit-pressed");
  button(false);
}

constexpr std::string_view doc_button_output = "doc button ready\n"
                                               "doc button key 32\n"
                                               "doc button command 1 73 0\n"
                                               "doc button exit ready\n"
                                               "doc button cancel 2 27 0\n";

static void DriveDocCallback(CMonitor &vm, const fs::path &serial)
{
  auto check_tag = [&](uint64_t glyph, const char *phase) {
    auto path =
        serial.parent_path() / (std::string("callback-") + phase + ".ppm");
    for (unsigned attempt = 0; attempt < 25; ++attempt) {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 path.string() + R"("}})");
      auto image = ReadVGA(path);
      bool match = true;
      for (size_t y = 0; y < 8; ++y) {
        for (size_t x = 0; x < 8; ++x) {
          size_t pixel = ((20 * 8 + y) * 640 + 18 * 8 + x) * 3;
          bool ink = (glyph >> (y * 8 + x)) & 1;
          match &= image[pixel] == (ink ? 255 : 0) &&
                   image[pixel + 1] == (ink ? 255 : 0) &&
                   image[pixel + 2] == (ink ? 255 : 168);
        }
      }
      if (match)
        return;
      std::this_thread::sleep_for(45ms);
    }
    throw std::runtime_error(
        std::string("DolDoc callback tag differs during ") + phase);
  };
  auto click = [&](const char *name) {
    for (const char *down : {"true", "false"}) {
      vm.Command(
          std::string(
              R"({"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":")") +
          name + R"(","down":)" + down + R"(}}]}})");
      std::this_thread::sleep_for(100ms);
    }
  };
  vm.WaitSerial(serial, "doc callback ready 51\n");
  check_tag(0x007E060606060606, "live"); // L
  click("left");
  vm.WaitSerial(serial, "doc callback right ready\n");
  check_tag(0x006666767E6E6666, "next"); // N
  click("right");
}

constexpr std::string_view doc_callback_output = "doc callback ready 51\n"
                                                 "doc callback left 32 101\n"
                                                 "doc callback right ready\n"
                                                 "doc callback right 10 202\n"
                                                 "doc callback checks 63\n";

static void DriveExceptions(CMonitor &vm, const fs::path &serial)
{
  vm.WaitSerial(serial, "D2\nD1\n1 (y or n)? ");
  vm.Hmp("sendkey n 65");
  vm.WaitSerial(serial, "2 (y or n)? ");
  vm.Hmp("sendkey y 65");
  auto done = vm.WaitSerial(
      serial, "UnholyOS: finished /Exceptions.HC, checks 0x0000000000000001");
  auto start = done.find("UnholyOS: executing /Exceptions.HC\r\n");
  auto inner = done.find("D2 hndlr\nCh:Point2:", start);
  auto outer = done.find("Demo hndlr\nCh:Point2:", start);
  if (inner == std::string::npos || outer == std::string::npos ||
      inner >= outer)
    throw std::runtime_error("Exceptions demo did not reach both handlers");
}

constexpr std::string_view try_output = "try 42 41 73 123 123 5 1\n";

static void CheckTry(const std::string &boot)
{
  CheckProgramOutput(boot, "/TryProbe.HC", try_output, '1');
  CheckProgramOutput(boot, "/TryProbe.BIN.Z", try_output, '1');
  if (boot.find("UnholyOS: try rejected missing catch") == std::string::npos)
    throw std::runtime_error("HolyC try parsed without a catch");
}

static constexpr std::array<std::array<uint8_t, 3>, 16> vga_colors{{
      {0, 0, 0},
      {0, 0, 168},
      {0, 168, 0},
      {0, 168, 168},
      {168, 0, 0},
      {168, 0, 168},
      {168, 87, 0},
      {168, 168, 168},
      {87, 87, 87},
      {87, 87, 255},
      {87, 255, 87},
      {87, 255, 255},
      {255, 87, 87},
      {255, 87, 255},
      {255, 255, 87},
      {255, 255, 255},
}};

static void DriveScreen(CMonitor &vm, const fs::path &serial)
{
  auto capture = [&](const char *phase) {
    vm.WaitSerial(serial, std::string("screen ") + phase + "\n");
    auto path =
        serial.parent_path() / (std::string("screen-") + phase + ".ppm");
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               path.string() + R"("}})");
    return ReadVGA(path);
  };
  auto pixel = [&](const Bytes &image, size_t x, size_t y, unsigned color) {
    return std::equal(vga_colors[color].begin(), vga_colors[color].end(),
                      image.begin() + (y * 640 + x) * 3);
  };
  auto key = [&](char ch) {
    vm.Command(
        R"({"execute":"human-monitor-command","arguments":{"command-line":"sendkey )" +
        std::string(1, ch) + R"( 65"}})");
  };

  auto normal = capture("normal");
  for (unsigned i = 0; i < vga_colors.size(); ++i)
    for (size_t x = 321 + i * 11; x < 321 + (i + 1) * 11; ++x)
      Check(pixel(normal, x, 241, i) && pixel(normal, x, 258, i),
            "The VGA color strip differs from TempleOS");
  Check(pixel(normal, 319, 240, 15) && pixel(normal, 497, 259, 15),
        "The VGA first or last bit is wrong");
  constexpr uint64_t boot_glyph = 0x003C666666666666;
  for (size_t y = 0; y < 8; ++y)
    for (size_t x = 0; x < 8; ++x)
      Check(pixel(normal, x, y, (boot_glyph >> (8 * y + x)) & 1 ? 15 : 0),
            "The first boot glyph differs from the TempleOS font");

  key('n');
  auto delta = capture("delta");
  for (size_t x = 376; x < 387; ++x)
    Check(pixel(delta, x, 249, 13) && pixel(delta, x, 250, 5),
          "The changed VGA row did not reach the display");
  Check(pixel(delta, 375, 249, 4) && pixel(delta, 387, 249, 6),
        "A neighboring VGA strip changed");

  key('d');
  auto zoom = capture("zoom");
  for (unsigned i = 0; i < vga_colors.size(); ++i)
    for (size_t x = 2 + i * 22; x < 2 + (i + 1) * 22; ++x)
      Check(pixel(zoom, x, 2, i) && pixel(zoom, x, 3, i),
            "The VGA zoom did not duplicate both axes");
  Check(pixel(zoom, 112, 18, 13) && pixel(zoom, 113, 19, 13) &&
            pixel(zoom, 112, 20, 5),
        "The changed row did not survive VGA zoom");

  key('z');
  DrivePalette(vm, serial);
  auto restored = capture("restored");
  Check(pixel(restored, 467, 250, 0) && pixel(restored, 1, 0, 15),
        "The VGA overlay did not clear back to the text layer");
}

constexpr std::string_view screen_output = "screen normal\n"
                                           "screen delta\n"
                                           "screen zoom\n"
                                           "screen restored\n";

static void DriveFontText(CMonitor &vm,const fs::path &serial)
{
  vm.WaitSerial(serial,"font swap ready\n");
  vm.Hmp("sendkey ctrl-alt-f 65");
  vm.WaitSerial(serial,"font swapped 1 1\n");
  std::this_thread::sleep_for(150ms);
  vm.Hmp("sendkey ctrl-alt-f 65");
  vm.WaitSerial(serial,"font restored 1 1\n");
}

static void DrivePrompts(CMonitor &vm,const fs::path &serial)
{
  vm.ResetDeadline(30s);
  auto retry=[&](std::string_view marker) {
    auto deadline=Clock::now()+5s;
    do {
      auto output=ReadText(serial);
      auto first=output.find(marker);
      if (first!=std::string::npos && output.find(marker,first+marker.size())!=std::string::npos)
        return;
      std::this_thread::sleep_for(50ms);
    } while (Clock::now()<deadline);
    throw std::runtime_error("Prompt did not retry: "+std::string(marker));
  };
  auto type=[&](std::string_view input) {
    auto key=[&](const std::string &name) {
      vm.Hmp("sendkey "+name+" 30");
      std::this_thread::sleep_for(70ms);
    };
    for (char ch:input) {
      switch (ch) {
        case '+': key("shift-equal"); break;
        case '*': key("shift-8"); break;
        case '-': key("minus"); break;
        case '.': key("dot"); break;
        case '/': key("slash"); break;
        default: key(std::string(1,ch)); break;
      }
    }
    key("ret");
  };
  vm.WaitSerial(serial,"probe int(42):");
  type("99");
  retry("probe int(42):");
  type("-3.75");
  vm.WaitSerial(serial,"probe float(");
  type("99");
  retry("probe float(");
  type("-2.5+1");
  vm.WaitSerial(serial,"probe date(");
  type("1/1/25");
  retry("probe date(");
  type("2/29/24");
  vm.WaitSerial(serial,"Enter int expression(123):");
  type("2+3*4");
  vm.WaitSerial(serial,"Enter float expression(");
  type("1.25*4");
  vm.WaitSerial(serial,"Name (John):");
  type("");
  vm.WaitSerial(serial,"Date (");
  type("2/29/24");
  auto output=vm.WaitSerial(serial,"UnholyOS: finished /Demo/Prompt.HC, checks 0x0000000000000001\r\n");
  for (auto expected:{"prompt conversion -3 17 42\n",
                      "prompt dates 02/29/24 02/04/24 02/29/24 01/01/25 12/31/25\n",
                      "probe int result -3\n","probe float result -2\n",
                      "probe date result 02/29/24\n","Int=14\n","Float=5.00000000e0\n","Name:John\n","Date=02/29/24\n"})
    Check(output.find(expected)!=std::string::npos,("Prompt result mismatch: "+std::string(expected)).c_str());
  Check(output.find("UnholyOS: finished /PromptProbe.HC, checks 0x0000000000000001\r\n")!=std::string::npos,
        "Native prompt probe failed");
}

static void DriveStartupInput(CMonitor &vm,const fs::path &serial)
{
  vm.ResetDeadline(60s);
  DriveKeyboard(vm,serial);
  DriveMouse(vm,serial);
  DriveLines(vm,serial);
  DriveCursor(vm,serial);
  DriveGrid(vm,serial);
  // The first group also compiles the startup fixtures. Give the document
  // callbacks, exception demo and screen checks their own interval.
  vm.ResetDeadline(60s);
  DriveDocFrame(vm,serial);
  DriveDocButton(vm,serial);
  DriveDocCallback(vm,serial);
  DriveExceptions(vm,serial);
  DriveScreen(vm,serial);
  DriveFontText(vm,serial);
  DrivePrompts(vm,serial);
  // The remaining tests build a bootable ISO inside the guest. Give them
  // their own interval after the final interactive prompt has completed.
  vm.ResetDeadline(60s);
}

static void CheckFontText(const std::string &output)
{
  CheckProgramOutput(output,"/FontTextProbe.HC",
      "font layout 88 40 48 72 60 80\n"
      "font data 64835F1EE471357B 3A41ADEE39E15EA1 2 D\n"
      "text attr 1 2F42 3043 4144\n"
      "text print 1E42 1E37 4144 0\n"
      "font pixels 64\n"
      "font swap ready\n"
      "font swapped 1 1\n"
      "font restored 1 1\n",'1');
  CheckProgramOutput(output,"/Demo/ExtChars.HC",
                     "Face:\xFF\nf\xFF\xFF=12345\n",'1');
  Check(output.find("UnholyOS: extended character glyph 0x3c42bdc381a5423c")!=
        std::string::npos,"The original ExtChars.HC did not change glyph 255");
}

constexpr std::string_view time_clock_output =
    "Make Directory:~/TimeClock\n"
    "After Loading, type $GREEN$PunchIn;$FG$, $GREEN$PunchOut;$FG$ or $GREEN$TimeRep;$FG$\n"
    "You might want to make PLUGINS for hot keys.\n\n\n"
    "&FileRead &TimeFileRead &TimeClockProbe <top-level> ERROR: File not found: \"~/TimeClock/TimeFile.DATA.Z\".\n"
    "$RED$IN  02/26/24 06:00:00:$FG$\nbegin\nwork\n"
    "$RED$OUT 02/26/24 07:30:00:$FG$\nend\n"
    "$RED$Week Total:01:30:00$FG$\n"
    "$RED$IN  02/26/24 06:00:00:$FG$\nbegin\nwork\n"
    "$RED$OUT 02/26/24 07:30:00:$FG$\nend\n"
    "$RED$Week Total:01:30:00$FG$\n"
    "$BK,1$Already Punched-Out$BK,0$\n"
    "TimeClock probe 1F\n";

static void CheckTimeClockOutput(std::string_view serial)
{
  // The top-level call has no name. FunSegFind selects the nearest symbol
  // below its address, which varies with memory layout.
  static const std::regex caller(
      R"((&FileRead &TimeFileRead &TimeClockProbe )(&?[A-Za-z_][A-Za-z_0-9]*|\.|0x[0-9A-F]+) ERROR:)");
  const auto actual=ProgramTextOutput(serial,"/TimeClockProbe.HC",'1');
  if (std::regex_replace(actual,caller,"$1<top-level> ERROR:")!=time_clock_output)
    throw std::runtime_error("TimeClock probe output differed\n"+actual);
}

constexpr std::string_view matrix_output =
    "matrix pi 400921FB54442D18\n"
    "matrix rotation 6812FEF91D413F68 17 -4 -5\n"
    "matrix product DBCE19D7856E362E DBCE19D7856E362E\n"
    "matrix sweep 9E2CB8A0EE1F90BD\n"
    "matrix symmetry 1 0 2130900514 -3729075900 -2 17 6\n"
    "matrix refresh 1 1 1 1 1\n";

constexpr std::string_view arrow_output =
    "arrow flat 1 1 1 0A93575B785BA51A\n"
    "arrow depth 1 1 700 FDC1D53C433F3886 968F230D7FAD8636\n"
    "arrow sprite 25 7 69A4CCBD98FA89F1 1E1F00CEB29E84E5\n"
    "arrow cursor 1 0 DE0EEB3809B0F38D 937BA7BBBD57D70D\n"
    "arrow text 1 4 1 0 2 95 68 10\n"
    "arrow glyphs 89E961B07EC7F577 0F40B14DF3F0EAC5\n"
    "arrow glyphrop 1 1 1 6 9B053996C61C5E16\n";

constexpr std::string_view curve_flags_output =
    "Curve flags 1BE 1BE 1BE 1BE 1BE 1BE 1BE 1BE 0 FF DONE\n";
constexpr std::string_view spline_output =
    "spline distance 1445 404301AF155173F2 74\n"
    "spline line 1 8 9122E7FDCDF6497D\n"
    "spline polygon 1 29 F0BF680BAC1EE2F4\n"
    "spline polygon full 1 80 BB71644E7B4700D6\n"
    "spline bezier2 1 79 4AE8884E96D20D77\n"
    "spline bezier3 1 57 AA5957A8880A0609\n"
    "spline abort 0 7 17EABD74C9B33E62\n"
    "spline quadratic 1 130 BF1B4281CE53A3A0\n"
    "spline quadratic closed 1 134 A9792FECFA70F792\n"
    "spline cubic 1 149 4BBC33DC307F9A01\n"
    "spline cubic closed 1 162 EF23C90942C514E9\n"
    "spline empty 0 0 1 0\n"
    "spline flat 1 1 1 92A18090E54EE00B 60680B7EF106B7D9\n"
    "spline depth 1 1 1 BA6E79FD3D678B9A 4C9AA40E315F8652\n"
    "spline transform 1 1 1 100 A96BA031861789C2 A12C8086FE5D8F7F\n";
constexpr std::string_view arc_output =
    "arc circle 1 83 8522C8530877871E\n"
    "arc callback 0 5 409AA16A15CF98DD\n"
    "arc ellipse 1 78 A59227EF9C0EA666\n"
    "arc empty 1 1 1 0\n"
    "arc flat 1 1 1 D7FD42D28F7CAFEC 0F40B14DF3F0EAC5\n"
    "arc depth 1 1 1 5A41603FA1357905 0CFDDB2F46FF60E4\n"
    "arc transform 1 1 100 648DEC773C30296A 1535EAD7BE9572E3\n";

constexpr std::string_view task_settings_output =
    "settings layout 392 48 104 388\n"
    "settings push 1 1 1 1 1\n"
    "settings border 1 1\n"
    "settings restore 1 1 1 1 1 1\n"
    "settings children 1 1 1\n"
    "settings nested 1 1 1 1 1\n";

constexpr std::string_view win_scroll_output =
    "scroll saved 48 -24 3\n"
    "scroll cleared 0 0 0\n"
    "scroll restored 48 -24 3\n";

constexpr std::string_view scroll_controls_output =
    "ctrl layout 160 32 136 24\n"
    "ctrl box 1 1 0\n"
    "ctrl shape 0 1\n"
    "ctrl callback 8\n"
    "ctrl hidden 0\n"
    "ctrl update 1 1 1\n";

constexpr std::string_view doc_refresh_output =
    "refresh partial 0 1 0\n"
    "refresh full 3 0 1\n"
    "refresh forced 4 0\n"
    "refresh backwards 5 0 1\n";

constexpr std::string_view view_angles_output =
    "view layout 72 24 48 68\n"
    "view new 1 3 5 91 92\n"
    "view snap 4 47 0 0.523599 6.152286 0.000000\n"
    "view choices 12 36 24\n"
    "view gone 1\n"
    "view math 1 -1 22 16 7 -4 73\n";

constexpr std::string_view menu_output =
    "menu layout 40 80 32 72\n"
    "menu stack 1 1 1\n"
    "menu open Open -2 79 0\n"
    "menu item Item 1 17 123\n"
    "menu base 1 1\n"
    "menu restore 1\n";

constexpr std::string_view pen_output =
    "pen tables 6B9F06DB42815298 29C67144FDAE53A0\n"
    "pen flat 230CA4FC4A9D5ED8 400E0001\n"
    "pen record -2 7 7 16 36\n"
    "pen circles 122 1376 4DD4E698261C23BF\n"
    "pen depth 30D56E30C8ED43BF 93DFD7862B827E46\n"
    "pen collision 129 129 1297A29A79C68C91\n"
    "pen lines 1 1 1 790FA048009D2069 598F028775D2A11A\n"
    "pen steps 4 B689D485B6519259 36DCE5178A4AE735 700\n"
    "pen sprite 77 4 2E999C28B3F2E0F4 2AA8A172D6B8FEB6\n";

constexpr std::string_view depth_spans_output =
    "zs flat 6 6 3FADA006F427EE28\n"
    "zs depth 15 19 0 49125D7AEFFFF671 E85F2E55D1C242AE\n"
    "zs extents 0 -3 -4 22 23 16\n"
    "zs dither 9 8 9 1 2DA8FDEE696B9A4E 9B71953947B40053\n"
    "zs window 15 15 E905D4084BB73416 343107A434F7EF32\n"
    "zs triangle 102 88 40C64284EF01AD55 22E4F7B2E2D793F2\n"
    "zs sweep D385EC40E7041395\n"
    "zs polygon 63 E3124EE47CD8A137 C0C617D516576B08\n"
    "zs mirror 61 D7C1A0C19BF3C47D 68594A1EE5D083E1\n"
    "zs rect 52 0D3B6136E1141B70 C07EE8E956ED11A5\n"
    "zs sprite 0D3B6136E1141B70 C07EE8E956ED11A5\n";

constexpr std::string_view blot3_output =
    "b3 matrix 1 6FB24FB965721A91 9 3 12 9\n"
    "b3 depth EFC05ABCF35F18E6 4 2 12 6\n"
    "b3 mirror 1 13 4 3 220BF8395DA653D5\n"
    "b3 callback 3158DDC09ADC78D5 3 1 12 3 6\n"
    "b3 sprite 8003AC30B2AF186D 123 0 6\n"
    "b3 offscreen 1 1 77 12 6 1\n";

constexpr std::string_view raster_output =
    "raster rect 20 0 0 4 3 4 255\n"
    "raster nearest 5 4 -1\n"
    "raster depth 1 2 4\n"
    "raster collision 19 19\n"
    "raster masks 5 2 14 14\n"
    "raster seed 15582A7B EB16 AC5F36197A54EB16\n"
    "raster random 1 1 1 1 C5A40ABCD97CCB75\n"
    "raster blot 1 12 0 10\n"
    "raster brushmask 4 4 1\n"
    "raster opaque 4 4 0\n"
    "raster clip 1 0 0 12 9 -2 -1 14 10\n"
    "raster line 1 11 255 11 255\n"
    "raster window 4 5 -1\n"
    "raster blank 1 2 1\n"
    "raster file 136\n"
    "raster fat line 5754A19703EAB2E6 BF 347\n";

constexpr std::string_view dc_output =
    "dc layout 408 32 384 392 10507 10480\n"
    "dc screen 640 480 24000 4000 1\n"
    "dc new 13 16 5 53437644 0 1 0000000100000000\n"
    "dc alias 1 1 0 2000\n"
    "dc depth 7FFFFFFF 7FFFFFFF\n"
    "dc copy 1 15 123 1 1\n"
    "dc transform 12 -4 3 7FFFFFFF\n"
    "dc light 8004000C 37837\n"
    "dc reset 10000 0 15 37837 1\n"
    "dc null 1000 1 1\n"
    "dc raw 240 E52FFF102716BD66\n"
    "dc load 240 -7 8 2 123456789ABC 7\n"
    "dc compressed 191 3BEBDB6BD7DF4848\n"
    "dc expanded 191 7 6 79\n"
    "dc file 191 123456789ABC 7\n";
