#pragma once

#include "../Adam/Gr/GrGlbls.UHPP"

inline constexpr std::array<std::array<uint8_t, 3>, 16> vga_colors{{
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

inline Bytes ReadVGA(const fs::path &path)
{
  std::ifstream file(path, std::ios::binary);
  std::string magic;
  int width, height, depth;
  Check(bool(file >> magic >> width >> height >> depth) && magic == "P6" &&
            width == 640 && height == 480 && depth == 255 && file.get() == '\n',
        "QEMU did not enter 640x480 VGA mode");
  Bytes rgb(640 * 480 * 3);
  Check(bool(file.read(reinterpret_cast<char *>(rgb.data()), rgb.size())),
        "The VGA screenshot is incomplete");
  return rgb;
}

inline void VerifyVGA(const fs::path &path)
{
  const auto rgb = ReadVGA(path);
  Check(std::any_of(rgb.begin(), rgb.end(), [](uint8_t byte) { return byte; }),
        "The VGA screenshot is blank");
}

inline void MouseMove(CMonitor &vm, int x, int y)
{
  vm.Command(
      R"({"execute":"input-send-event","arguments":{"events":[{"type":"rel","data":{"axis":"x","value":)" +
      std::to_string(x) + R"(}},{"type":"rel","data":{"axis":"y","value":)" +
      std::to_string(y) + R"(}}]}})");
}

inline void MouseButton(CMonitor &vm, const char *name, bool down)
{
  vm.Command(
      std::string(
          R"({"execute":"input-send-event","arguments":{"events":[{"type":"btn","data":{"button":")") +
      name + R"(","down":)" + (down ? "true" : "false") + R"(}}]}})");
}

inline std::string KeyboardEvent(std::string_view name,bool down)
{
  std::string event=R"({"type":"key","data":{"key":{"type":"qcode","data":")";
  event+=name;
  event+=R"("},"down":)";
  event+=down?"true}}":"false}}";
  return event;
}

inline void KeyboardEvents(CMonitor &vm,const std::string &events)
{
  vm.Command(R"({"execute":"input-send-event","arguments":{"events":[)"+events+"]}}");
}

inline void KeyboardKey(CMonitor &vm,const char *name,bool down)
{
  KeyboardEvents(vm,KeyboardEvent(name,down));
}

struct CWindowInput
{
  CMonitor &vm;
  uint64_t pos,updates,bitmap;

  void Position(uint64_t x,uint64_t y) const
  {
    Wait([&] {
      return ReadPhysical<2>(vm,pos)==std::array<uint64_t,2>{x,y};
    },"expected pointer at "+std::to_string(x)+","+std::to_string(y));
  }

  void Left(uint64_t button,bool down) const
  {
    MouseButton(vm,"left",down);
    const auto seen=[&] { return ReadPhysical<1>(vm,button,'b')[0]==uint64_t(down); };
    Wait(seen,down?"missing mouse press":"missing mouse release");
    // WinMgrTask can be partway through a refresh at the transition.
    // Give it a complete pass to enter or leave the border or menu loop.
    const auto start=ReadPhysical<1>(vm,updates)[0];
    Wait([&] { return seen() && ReadPhysical<1>(vm,updates)[0]-start>=2; },
         down?"no refresh with the mouse down":"no refresh after release");
  }

  void Hold(const char *key,uint8_t scan) const
  {
    const auto word=bitmap+scan/32*sizeof(uint32_t);
    const auto held=[&] {
      return ReadPhysical<1>(vm,word,'w')[0]&(1U<<(scan%32));
    };
    KeyboardKey(vm,key,true);
    Wait(held,std::string("missing key press for ")+key);
    // WinKeyNavMenu sleeps while the key is down, then moves on release.
    const auto start=ReadPhysical<1>(vm,updates)[0];
    Wait([&] {
      return held() && ReadPhysical<1>(vm,updates)[0]-start>=2;
    },std::string("no refresh while holding ")+key);
  }

  void Arrow(const char *key,uint8_t scan,uint64_t x,uint64_t y) const
  {
    Hold(key,scan);
    KeyboardKey(vm,key,false);
    Position(x,y);
  }

private:
  void Wait(auto ready,const std::string &error) const
  {
    for (unsigned i=0;i<120;i++) {
      if (ready())
        return;
      std::this_thread::sleep_for(10ms);
    }
    auto xy=ReadPhysical<2>(vm,pos);
    throw std::runtime_error("Window input "+error+", pointer at "+
                             std::to_string(xy[0])+","+std::to_string(xy[1]));
  }
};

inline void DriveSymmetry(CMonitor &vm, const fs::path &screen,
                          uint64_t task, uint64_t mouse, uint64_t refresh_count)
{
  auto wait_frame = [&](auto ready, const char *error) {
    for (unsigned i = 0; i < 100; i++) {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 screen.string() + R"("}})");
      if (ready(ReadVGA(screen)))
        return;
      std::this_thread::sleep_for(25ms);
    }
    throw std::runtime_error(error);
  };
  auto pixel = [](const Bytes &rgb, int x, int y) {
    auto pos = (y * 640 + x) * 3;
    return uint32_t(rgb[pos]) << 16 | uint32_t(rgb[pos + 1]) << 8 |
           rgb[pos + 2];
  };
  auto wait_mark = [&](int x, int y, bool axis) {
    wait_frame([&](const Bytes &rgb) {
      const auto color=pixel(rgb,x,y);
      return axis ? (color&0xFFFF)==0xFFFF && color<0x800000 : color==0;
    }, axis ? "Symmetry.HC did not mark the axis start" :
              "Symmetry.HC did not mark the stroke start");
  };
  auto wait_input = [&](auto ready, const std::string &error) {
    for (unsigned i = 0; i < 80; ++i) {
      if (ready())
        return;
      std::this_thread::sleep_for(15ms);
    }
    const auto pos = ReadPhysical<2>(vm, mouse + offsetof(CMsStateGlbls, pos));
    throw std::runtime_error(error + " at mouse " +
                             std::to_string(pos[0]) + "," + std::to_string(pos[1]));
  };
  auto wait_position = [&](uint64_t x, uint64_t y) {
    wait_input([&] {
      return ReadPhysical<2>(vm, mouse + offsetof(CMsStateGlbls, pos)) ==
             std::array<uint64_t, 2>{x, y};
    }, "Symmetry.HC expected pointer at " + std::to_string(x) + "," + std::to_string(y));
  };
  int mouse_x = 180, mouse_y = 152;
  auto move = [&](int x, int y) {
    MouseMove(vm, (x - mouse_x) * 2, (y - mouse_y) * 2);
    wait_position(x, y);
    mouse_x = x;
    mouse_y = y;
  };
  auto button = [&](const char *name, bool down) {
    const auto offset = std::string_view(name) == "right" ? offsetof(CMsStateGlbls, rb)
                                                         : offsetof(CMsStateGlbls, lb);
    MouseButton(vm, name, down);
    wait_input([&] { return ReadPhysical<1>(vm, mouse + offset, 'b')[0] == down; },
               "Symmetry.HC did not receive the mouse button transition");
    const auto previous = ReadPhysical<1>(vm, refresh_count)[0];
    // The first completion may belong to a refresh that began before the click.
    wait_input([&] { return ReadPhysical<1>(vm, refresh_count)[0] - previous >= 2; },
               "Symmetry.HC did not finish the next window manager input cycle");
  };
  enum class Stage
  {
    DefaultAxis,
    NewAxis,
    HorizontalPair,
    SingleStroke
  };
  auto strokes = [&](const Bytes &rgb, Stage stage) {
    for (int y = 150; y <= 286; y++)
      for (int x = 174; x <= 466; x++) {
        auto color = pixel(rgb, x, y);
        if (stage >= Stage::NewAxis && y == 224 && 181 <= x && x <= 284) {
          if (color < 0x800000 || (color & 0xFFFF))
            return false;
          continue;
        }
        if ((stage >= Stage::NewAxis && x == 180 && y == 224) ||
            (stage == Stage::SingleStroke && x == 356 && y == 168)) {
          if (color >= 0x800000 || (color & 0xFFFF) != 0xFFFF)
            return false;
          continue;
        }
        bool ink =
            ((x == 180 || x == 460) && y >= 152 && y <= 224) ||
            (stage >= Stage::HorizontalPair && (y == 168 || y == 280) &&
             x >= 284 && x <= 356) ||
            (stage == Stage::SingleStroke && x == 406 && y >= 208 && y <= 252);
        if (color != (ink ? 0 : 0xFFFFFF))
          return false;
      }
    return true;
  };

  wait_position(mouse_x, mouse_y);
  // WinBorder can expose the full width before WinMax and DCFill finish.
  // Wait for the demo's GetMsg loop and a complete mouse update.
  const auto start = ReadPhysical<1>(vm, refresh_count)[0];
  wait_input([&] {
    if (ReadPhysical<1>(vm, refresh_count)[0] - start < 2)
      return false;
    const auto flags = ReadPhysical<1>(vm, task + offsetof(CTask, task_flags), 'w')[0];
    return (flags & (TASKF_IDLE | TASKF_CMD_LINE_PMT)) == TASKF_IDLE;
  }, "Symmetry.HC did not start waiting for input");
  button("left", true);
  wait_mark(mouse_x,mouse_y,false);
  move(180, 224);
  wait_frame([&](const Bytes &rgb) { return strokes(rgb, Stage::DefaultAxis); },
             "Symmetry.HC did not mirror the stroke across the default axis");
  button("left", false);

  button("right", true);
  wait_mark(mouse_x,mouse_y,true);
  move(284, 224);
  wait_frame([&](const Bytes &rgb) { return strokes(rgb, Stage::NewAxis); },
             "Symmetry.HC did not show its red axis");
  button("right", false);
  wait_frame([&](const Bytes &rgb) { return strokes(rgb, Stage::NewAxis); },
             "Symmetry.HC did not retain its red axis");

  move(284, 168);
  button("left", true);
  wait_mark(mouse_x,mouse_y,false);
  move(356, 168);
  wait_frame(
      [&](const Bytes &rgb) { return strokes(rgb, Stage::HorizontalPair); },
      "Symmetry.HC did not mirror the stroke across the new axis");
  button("left", false);

  button("right", true);
  wait_mark(mouse_x,mouse_y,true);
  button("right", false);
  move(406, 208);
  button("left", true);
  wait_mark(mouse_x,mouse_y,false);
  move(406, 252);
  wait_frame(
      [&](const Bytes &rgb) { return strokes(rgb, Stage::SingleStroke); },
      "Symmetry.HC did not disable symmetry after a stationary click");
  button("left", false);

  vm.Hmp("sendkey esc 60");
  wait_frame(
      [&](const Bytes &rgb) {
        for (int y = 150; y <= 286; y++)
          for (int x = 174; x <= 466; x++)
            if (pixel(rgb, x, y) != 0xFFFFFF)
              return false;
        return true;
      },
      "Symmetry.HC left strokes on VGA after Escape");
}

inline void TypeTerminalCommand(CMonitor &vm,std::string_view text);

inline uint64_t BootTextLayer(CMonitor &vm,const std::string &boot)
{
  std::smatch match;
  if (std::regex_search(boot,match,std::regex(R"(text base (0x[0-9a-f]+))")))
    return std::stoull(match[1].str(),nullptr,16);
  // The standard DVD has the same gr export without the test kernel's trace.
  const auto gr=ReadBootExport(vm,"gr");
  const auto base=ReadPhysical<1>(vm,gr+offsetof(CGrGlbls,text_base))[0];
  Check(base && !(base&3),"Invalid gr.text_base");
  return base;
}

// DocRecalc sets DOCET_BLINK and inverts both color nibbles at the cursor.
struct CDigitsColors
{
  bool cursor=false;

  constexpr bool Match(uint32_t cell,uint8_t expected)
  {
    const auto color=uint8_t(cell>>8);
    if (color==expected)
      return true;
    if (cursor || !(cell&ATTRF_BLINK) || color!=uint8_t(expected^0xFF))
      return false;
    cursor=true;
    return true;
  }
};

static_assert([] {
  CDigitsColors colors;
  return colors.Match(0x8E34,0x8E) && !colors.Match(0x7134,0x8E) &&
         !colors.Match(0x10007034,0x8E) && colors.Match(0x10007134,0x8E) &&
         !colors.Match(0x10007134,0x8E);
}());

inline void DriveDigits(CMonitor &vm, const fs::path &dir,
                        const std::string &boot)
{
  vm.ResetDeadline(30s);
  const auto addr=BootTextLayer(vm,boot);
  auto path = dir / "digits-text.bin";
  auto key = [&](std::string name) {
    vm.Hmp("sendkey " + name + " 35");
    std::this_thread::sleep_for(65ms);
  };
  auto type_cmd = [&](std::string_view cmd) {
    TypeTerminalCommand(vm,cmd);
    key("ret");
  };
  Bytes cells;
  CDigitsColors colors;
  auto read = [&] {
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(addr) + R"(,"size":19200,"filename":")" +
               path.string() + R"("}})");
    cells = FileRead(path);
    Check(cells.size() == 80 * 60 * 4, "Incomplete Digits text layer");
    colors={};
  };
  auto line = [&](size_t y) {
    std::string result;
    for (size_t x = 1; x < 79; ++x)
      result += char(cells[(y * 80 + x) * 4]);
    return result;
  };
  auto find = [&](std::string_view wanted) {
    for (size_t y = 2; y < 59; ++y) {
      auto x = line(y).find(wanted);
      if (x != std::string::npos)
        return (y * 80 + x + 1) * 4;
    }
    return size_t{0};
  };
  auto wait = [&](std::string_view wanted, std::string_view also = {}) {
    for (unsigned i = 0; i < 160; ++i) {
      read();
      if (find(wanted) && (also.empty() || find(also)))
        return;
      std::this_thread::sleep_for(25ms);
    }
    std::string visible;
    for (size_t y = 2; y < 30; ++y) {
      for (char ch : line(y))
        visible += ch >= 32 && ch < 127 ? ch : ' ';
      visible += '\n';
    }
    throw std::runtime_error("Digits missing " + std::string(wanted) + "\n" +
                             visible);
  };
  auto snapshot = [&](const char *phase) {
    fs::copy_file(path, dir / (std::string("digits-") + phase + ".bin"),
                  fs::copy_options::overwrite_existing);
  };
  constexpr uint8_t rainbow[]{0, 6, 4, 12, 14, 2, 1, 5, 7, 15};
  auto check_digits = [&](size_t start, std::string_view pattern) {
    for (size_t i = 0; i < pattern.size(); ++i) {
      Check(cells[start + i * 4] == uint8_t(pattern[i]),
            "Digits pattern differs");
      Check(colors.Match(ReadLE(cells,start+i*4,4),0x80|rainbow[pattern[i]-'0']),
            "Digits pattern color differs");
    }
  };
  auto check_pattern = [&](std::string_view pattern) {
    auto label = "Length:" + std::to_string(pattern.size());
    wait(label, "PRESS A KEY");
    auto length = find(label);
    Check(find("Pattern") && colors.Match(ReadLE(cells,length,4),0x8F),
          "Digits pattern heading differs");
    check_digits(length + 2 * 80 * 4, pattern);
  };
  auto check_hidden = [&](size_t count) {
    auto length = find("Length:" + std::to_string(count));
    Check(length && !find("Pattern"), "Digits still displays the pattern");
    for (size_t i = 0; i < count; ++i) {
      auto ch = cells[length + 2 * 80 * 4 + i * 4];
      Check(ch < '0' || ch > '9', "Digits did not hide the answer");
    }
  };
  wait("T:/Home>");
  const auto task = ReadPhysical<1>(vm,ReadBootExport(vm,"sys_focus_task"))[0];
  const auto doc = ReadPhysical<1>(vm, task + 0x30)[0];
  auto wait_prompt = [&] {
    for (unsigned i = 0; i < 160; ++i) {
      if ((ReadPhysical<1>(vm, task + 0x18, 'w')[0] & 0x218) == 0x218)
        return;
      std::this_thread::sleep_for(25ms);
    }
    throw std::runtime_error("Digits terminal did not reach its command prompt");
  };
  wait_prompt();
  Check(ReadPhysical<1>(vm, doc + 104)[0] == doc,
        "Digits terminal cursor is not at the command prompt");
  type_cmd("WinMax;");
  wait_prompt();
  constexpr std::array<uint64_t, 4> maximized{1, 78, 2, 58};
  bool resized = false;
  for (unsigned i = 0; i < 160; ++i) {
    if (ReadPhysical<4>(vm, task + 0x48) == maximized) {
      resized = true;
      break;
    }
    std::this_thread::sleep_for(25ms);
  }
  Check(resized, "Digits terminal did not maximize");
  wait_prompt();
  type_cmd("DocClear(,1);Seed(12345);");
  wait("ans=0x00003039=12345", "T:/Home>");
  wait_prompt();
  const auto before = cells[find("T:/Home>") + 1];
  type_cmd(R"(ExeFile("::/Demo/Games/Digits.HC");)");
  wait("PRESS A KEY", "colored based on electrical engineering color codes.");
  snapshot("intro");
  const auto intro = find("This is a memory game.  Try to remember the digits "
                          "and enter them.  They are");
  Check(intro && find("colored based on electrical engineering color codes.") ==
                      intro + 80 * 4,
        "Digits introduction did not wrap at the reference word boundary");
  constexpr const char *names[]{"BLACK", "BROWN", "RED", "LTRED", "YELLOW",
                                "GREEN", "BLUE", "PURPLE", "LTGRAY", "WHITE"};
  for (size_t i = 0; i < std::size(names); ++i) {
    auto legend = std::to_string(i) + ": " + names[i];
    auto pos = find(legend);
    Check(pos == intro + (i + 2) * 80 * 4, "Digits rainbow legend differs");
    for (size_t j = 0; j < legend.size(); ++j) {
      const auto cell = ReadLE(cells, pos + 4 * j, 4);
      const auto expected = uint8_t(0x80 | rainbow[i]);
      Check(colors.Match(cell,expected),"Digits legend colors differ");
    }
  }
  key("spc");
  check_pattern("4");
  snapshot("pattern1");
  key("spc");
  wait("Guess", "Length:1");
  check_hidden(1);
  snapshot("guess1");
  key("4");
  check_pattern("40");
  snapshot("pattern2");
  key("spc");
  wait("Guess", "Length:2");
  check_hidden(2);
  snapshot("guess2");
  key("4");
  key("1");
  wait("Score:2", "PRESS A KEY");
  const auto score = find("Score:2");
  check_digits(score - 80 * 4, "41");
  check_digits(score + 80 * 4, "40");
  snapshot("score");
  key("spc");
  check_pattern("9");
  snapshot("restart");
  key("spc");
  wait("Guess", "Length:1");
  key("esc");
  wait("T:/Home>");
  wait_prompt();
  Check(!find("Guess") && cells[find("T:/Home>") + 1] == before,
        "Digits did not restore the terminal");
  snapshot("exit");
  type_cmd(R"(ExeFile("::/Demo/Games/Digits.HC");)");
  wait("PRESS A KEY");
  key("shift-esc");
  wait("T:/Home>");
  wait_prompt();
  Check(!find("PRESS A KEY") && cells[find("T:/Home>") + 1] == before,
        "Digits did not restore the terminal after Shift-Escape");
  std::cout << "Digits.HC matched seeded patterns, score, restart and Escape\n";
}
