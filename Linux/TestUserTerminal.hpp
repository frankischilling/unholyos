#pragma once

static void VerifyFormatRefusal(CMonitor &vm, const fs::path &dir,
                                const std::string &boot)
{
  vm.ResetDeadline(45s);
  std::smatch match;
  Check(std::regex_search(boot, match, std::regex(R"(text base (0x[0-9a-f]+))")),
        "Missing format text layer address");
  auto addr=std::stoull(match[1].str(),nullptr,16);
  auto path=dir/"format-text.bin";
  auto wait=[&](std::string_view wanted) {
    std::string visible;
    for (unsigned i=0;i<180;i++) {
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
                 std::to_string(addr)+R"(,"size":19200,"filename":")"+
                 path.string()+R"("}})");
      auto data=FileRead(path);
      Check(data.size()==19200,"Incomplete format text layer");
      visible.clear();
      for (size_t y=0;y<60;y++) {
        for (size_t x=0;x<80;x++) {
          auto c=data[(y*80+x)*4];
          visible+=c>=32 && c<127?char(c):' ';
        }
        visible+='\n';
      }
      if (visible.find(wanted)!=std::string::npos) return;
      std::this_thread::sleep_for(30ms);
    }
    throw std::runtime_error("Format missing "+std::string(wanted)+"\n"+visible);
  };
  auto key=[&](std::string name) {
    vm.Hmp("sendkey "+name+" 35");
    std::this_thread::sleep_for(65ms);
  };
  auto cmd=[&](std::string_view command) {
    for (char c:command) {
      if (c>='A' && c<='Z') key("shift-"+std::string(1,char(c-'A'+'a')));
      else switch (c) {
        case '(': key("shift-9"); break;
        case ')': key("shift-0"); break;
        case '\'': key("apostrophe"); break;
        case '"': key("shift-apostrophe"); break;
        case ';': key("semicolon"); break;
        case ':': key("shift-semicolon"); break;
        case '/': key("slash"); break;
        case '.': key("dot"); break;
        case ',': key("comma"); break;
        case '-': key("minus"); break;
        case '>': key("shift-dot"); break;
        case '&': key("shift-7"); break;
        case '|': key("shift-backslash"); break;
        case '=': key("equal"); break;
        case '~': key("shift-grave_accent"); break;
        case '_': key("shift-minus"); break;
        case ' ': key("spc"); break;
        default: key(std::string(1,c)); break;
      }
    }
    key("ret");
  };
  wait("T:/Home>");
  cmd("WinMax;DocClear(,1);");
  cmd("Let2Drv('C',0)->bd->flags|=BDF_READ_ONLY;");
  cmd("Fmt('C',1,0);");
  wait("Drive Read Only");
  cmd("Let2Drv('C',0)->bd->flags&=~BDF_READ_ONLY;");
  cmd("Fmt('C',1);");
  wait("ARE YOU SURE (y or n)?");
  key("n");
  wait("NO");
  cmd("FileFind(\"C:/FormatDone.BIN\");");
  wait("=1");
}

static void DriveDataBase(CMonitor &vm, const fs::path &dir,
                          const std::string &boot, bool reference = false,
                          bool form_only = false, bool persistent = false,
                          bool reboot = false)
{
  vm.ResetDeadline(150s);
  uint64_t addr = 0;
  auto path = dir / "database-text.bin";
  auto key = [&](std::string name) {
    vm.Hmp("sendkey " + name + " 35");
    std::this_thread::sleep_for(65ms);
  };
  auto type = [&](std::string_view text) {
    for (char ch : text) {
      if (ch >= 'A' && ch <= 'Z')
        key("shift-" + std::string(1, char(ch + 'a' - 'A')));
      else {
        switch (ch) {
        case '(': key("shift-9"); break;
        case ')': key("shift-0"); break;
        case ':': key("shift-semicolon"); break;
        case ';': key("semicolon"); break;
        case '"': key("shift-apostrophe"); break;
        case '\'': key("apostrophe"); break;
        case '\\': key("backslash"); break;
        case '%': key("shift-5"); break;
        case '<': key("shift-comma"); break;
        case '[': key("bracket_left"); break;
        case ']': key("bracket_right"); break;
        case '/': key("slash"); break;
        case '.': key("dot"); break;
        case ',': key("comma"); break;
        case '=': key("equal"); break;
        case '+': key("shift-equal"); break;
        case '&': key("shift-7"); break;
        case '|': key("shift-backslash"); break;
        case '*': key("shift-8"); break;
        case ' ': key("spc"); break;
        case '-': key("minus"); break;
        case '>': key("shift-dot"); break;
        case '_': key("shift-minus"); break;
        case '~': key("shift-grave_accent"); break;
        default: key(std::string(1, ch)); break;
        }
      }
    }
  };
  auto cmd = [&](std::string_view text) { type(text); key("ret"); };
  if (reference) {
    std::this_thread::sleep_for(12s);
    key("n");
    std::this_thread::sleep_for(2s);
    key("n");
    std::this_thread::sleep_for(2s);
    cmd("I64 dbtext=gr.text_base;");
    cmd("I64 dbi;for(dbi=0;dbi<8;dbi++)OutU8(0xE9,dbtext.u8[dbi]);");
    auto debug = dir / "debugcon.bin";
    for (unsigned i = 0; i < 100; i++) {
      if (fs::exists(debug) && fs::file_size(debug) >= 8) {
        auto bytes = FileRead(debug);
        addr = ReadLE(bytes, bytes.size() - 8, 8);
        break;
      }
      std::this_thread::sleep_for(50ms);
    }
    if (!addr || addr > 0x20000000) {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 (dir / "reference-screen.ppm").string() + R"("}})");
      throw std::runtime_error("Pinned guest did not report the text layer address");
    }
  } else {
    std::smatch match;
    Check(std::regex_search(boot, match, std::regex(R"(text base (0x[0-9a-f]+))")),
          "Missing database text layer address");
    addr = std::stoull(match[1].str(), nullptr, 16);
  }
  auto capture = [&] {
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(addr) + R"(,"size":19200,"filename":")" +
               path.string() + R"("}})");
    auto cells = FileRead(path);
    Check(cells.size() == 80 * 60 * 4, "Incomplete database text layer");
    std::string visible;
    for (size_t y = 0; y < 60; y++) {
      for (size_t x = 0; x < 80; x++) {
        auto ch = cells[(y * 80 + x) * 4];
        visible += ch >= 32 && ch < 127 ? char(ch) : ' ';
      }
      visible += '\n';
    }
    return visible;
  };
  auto wait = [&](std::string_view wanted, std::string_view also = {}) {
    std::string visible;
    for (unsigned i = 0; i < 180; i++) {
      visible = capture();
      if (visible.find(wanted) != std::string::npos &&
          (also.empty() || visible.find(also) != std::string::npos))
        return;
      std::this_thread::sleep_for(30ms);
    }
    throw std::runtime_error("Database missing " + std::string(wanted) +
                             "\n" + visible);
  };
  auto snap = [&](const char *phase) {
    fs::copy_file(path, dir / (std::string("database-") + phase + ".bin"),
                  fs::copy_options::overwrite_existing);
  };
  wait("T:/Home>");
  cmd("WinMax;DocClear(,1);");
  std::this_thread::sleep_for(250ms);
  if (!form_only) {
  if (persistent) {
    if (reference)
      cmd("ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);");
    cmd("Let2Drv('C',0)->drv_let;");
    wait("=67");
    if (!reboot)
      cmd("Let2Drv('C',0)->bd->flags&=~BDF_READ_ONLY;");
    else
      cmd("Let2Drv('C',0)->bd->flags|=BDF_READ_ONLY;");
    cmd(R"(HomeSet("C:/");)");
  } else {
  cmd("CBlkDev *dbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  cmd("dbd->max_blk=2047;");
  cmd("BlkDevAdd(dbd,,0,1);HomeSet(\"B:/\");");
  cmd("Let2Drv('B',0)->drv_let;");
  wait("=66");
  }
  wait("T:/Home>");
  if (persistent)
    cmd("DocClear(,1);");
  cmd(R"(ExeFile("::/Demo/Dsk/DataBase.HC");)");
  wait("Read acct, Write acct");
  auto write = [&](const char *account, const char *name, const char *address,
                   bool accept) {
    key("w");
    wait("Acct #");
    type(account);
    key("ret");
    wait("Name:_", "Addr:_");
    type(name);
    key("x");
    key("backspace");
    key("tab");
    type(address);
    wait(std::string("Name:") + name, std::string("Addr:") + address);
    snap(accept ? "accept" : "cancel");
    key(accept ? "esc" : "shift-esc");
    wait("Read acct, Write acct");
    std::this_thread::sleep_for(200ms);
  };
  if (!reboot) {
    write("7", "Ada", "12 Pine", true);
    write("7", "Ada", "13 Pine", true);
    write("7", "Eve", "99 Oak", false);
    write("8", "Bob", "45 Elm", true);
  }
  key("r");
  wait("Acct #");
  key("7");
  key("ret");
  wait("Ada", "13 Pine");
  snap("read");
  if (persistent) {
    key("r");
    wait("Acct #");
    key("8");
    key("ret");
    wait("Bob", "45 Elm");
    snap("read-second");
  }
  key("shift-esc");
  wait("T:/Home>");
  // Verify complete file size and the two saved records through the native API.
  cmd(persistent ? R"(CFile *dbf=FOpen("C:/DataBaseDemo.BIN","r");)" :
                   R"(CFile *dbf=FOpen("B:/DataBaseDemo.BIN","r");)");
  cmd("FSize(dbf);");
  wait("51200");
  cmd("U8 dbbuf[512];FBlkRead(dbf,dbbuf,7);");
  cmd(R"("DB7 %s %s\n",dbbuf,dbbuf+32;)");
  wait("DB7 Ada 13 Pine");
  cmd("FBlkRead(dbf,dbbuf,8);");
  cmd(R"("DB8 %s %s\n",dbbuf,dbbuf+32;)");
  wait("DB8 Bob 45 Elm");
  cmd(R"(FClose(dbf);HomeSet("T:/Home");)");
  wait("T:/Home>");
  snap("saved");
  if (reboot)
    std::cout << "DataBase.HC reopened both records after a cold reboot\n";
  else
    std::cout << "DataBase.HC saved two records, edited one, cancelled an overwrite and read both records\n";
  }

  if (persistent) return;

  cmd("DocClear(,1);");
  cmd(R"(ExeFile("::/Demo/DolDoc/Form.HC");)");
  wait("Float 1:", "[Teen]");
  wait("Name   :John", "Address:1234 Pine St.");
  for (unsigned i = 0; i < 4; i++)
    key("tab");
  key("spc");
  wait("Child", "Adult");
  key("down");
  key("down");
  key("esc");
  wait("[Adult]");
  key("tab");
  type("Jane");
  key("tab");
  key("tab");
  type("Unit 2");
  key("tab");
  key("tab");
  key("spc");
  wait("Name   :Jane", "Address:Unit 2");
  wait("[ ] Check");
  snap("form");
  key("esc");
  wait("Address2=Unit 2", "ClassRep Example");
  wait("Address1=1234 Pine St.", "Adult");
  wait("Type    =Adult", "Name    =Jane");
  wait("Check   =0", "#4      =-567");
  wait("#1      =1.2300000e-3", "#2      =4.50000000e3");
  wait("#3      =4660");
  snap("form-saved");
  std::cout << "Form.HC edited the list, string fields and checkbox\n";
}

static void DriveUserTask(CMonitor &vm, const fs::path &dir,
                          const std::string &boot, bool extended = false,
                          bool supplemental = true)
{
  vm.ResetDeadline(15s);
  std::smatch match;
  Check(std::regex_search(boot, match, std::regex(R"(text base (0x[0-9a-f]+))")),
        "Missing boot text layer address");
  auto addr = std::stoull(match[1].str(), nullptr, 16);
  auto path = dir / "terminal-text.bin";
  auto wait_text = [&](std::string_view wanted, bool right_pane = false,
                       size_t count = 1, size_t row = 60,
                       size_t column = std::string_view::npos,
                       unsigned attempts = 60) {
    Bytes data;
    for (unsigned attempt = 0; attempt < attempts; ++attempt) {
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(addr) + R"(,"size":19200,"filename":")" +
                 path.string() + R"("}})");
      data = FileRead(path);
      Check(data.size() == 80 * 60 * 4, "Incomplete terminal text layer");
      size_t seen = 0;
      for (size_t y = 0; y < 60; ++y) {
        if (row != 60 && y != row)
          continue;
        std::string line;
        for (size_t x = right_pane ? 40 : 0; x < (right_pane ? 80 : 40); ++x)
          line += char(data[(y * 80 + x) * 4]);
        auto position = line.find(wanted);
        if (position != std::string::npos &&
            (column == std::string::npos || position == column) &&
            ++seen == count)
          return;
      }
      std::this_thread::sleep_for(20ms);
    }
    std::string pane;
    for (size_t y = 0; y < 60 && !data.empty(); ++y) {
      for (size_t x = right_pane ? 40 : 0; x < (right_pane ? 80 : 40); ++x) {
        const auto ch = data[(y * 80 + x) * 4];
        pane += ch >= 32 && ch < 127 ? char(ch) : ' ';
      }
      pane += '\n';
    }
    throw std::runtime_error(std::string(right_pane ? "Right" : "Left") +
                             " terminal missing " + std::string(wanted) + "\n" + pane);
  };
  auto key = [&](const char *name) {
    vm.Hmp("sendkey " + std::string(name) + " 25");
    std::this_thread::sleep_for(48ms);
  };
  auto keys = [&](std::initializer_list<const char *> line) {
    for (auto *name : line)
      key(name);
  };
  auto type_cmd = [&](std::string_view cmd) {
    TypeTerminalCommand(vm,cmd);
    key("ret");
  };
  auto wait_mem = [&](uint64_t field, uint64_t value, const char *error) {
    for (unsigned i = 0; i < 80; ++i) {
      if (ReadPhysical<1>(vm, field)[0] == value)
        return;
      std::this_thread::sleep_for(20ms);
    }
    throw std::runtime_error(error);
  };
  // QMP acknowledges injection, not delivery through the guest PS/2 driver.
  // Resolve exported state to observe input delivery and completed refreshes.
  auto guest_state = [&]<size_t N>(const char (&name)[N], uint64_t task) {
    uint64_t hash = 0;
    std::array<uint64_t, N> expected{};
    for (size_t i = 0; i < N - 1; ++i) {
      expected[i] = static_cast<uint8_t>(name[i]);
      hash = (hash << 1) + (hash >> 63) + expected[i];
    }
    hash += (hash >> 16) + ((hash >> 15) & 1);
    auto table = ReadPhysical<1>(vm, task + 0x3D0)[0];
    for (unsigned t = 0; table && t < 32; ++t) {
      const auto fields = ReadPhysical<4>(vm, table);
      auto entry = ReadPhysical<1>(vm, fields[3] + (hash & fields[1]) * 8)[0];
      for (unsigned i = 0; entry && i < 1024; ++i) {
        auto header = ReadPhysical<3>(vm, entry);
        auto type = static_cast<uint32_t>(header[2]);
        if ((type==(HTT_EXPORT_SYS_SYM|HTF_IMM) || (type&HTG_TYPE_MASK)==HTT_GLBL_VAR) &&
            ReadPhysical<N>(vm, header[1], 'b') == expected)
          return ReadPhysical<1>(vm,entry+((type&HTT_EXPORT_SYS_SYM) ?
              offsetof(CHashExport,val) : offsetof(CHashGlblVar,data_addr)))[0];
        entry = header[0];
      }
      table = fields[0];
    }
    throw std::runtime_error(std::string("Missing guest state: ") + name);
  };

  constexpr auto start_body = "Public Domain Operating System";
  for (bool right_pane : {false, true}) {
    wait_text("TempleOS V5.03", right_pane, 1, 2, 13);
    wait_text(start_body, right_pane, 1, 4, 5);
    wait_text("Help & Index, Quick Start: Cmd line", right_pane, 1, 6, 1);
    wait_text("Directory of T:/Home", right_pane, 1, 8, 1);
    wait_text("DATE_ TIME_ SIZE", right_pane, 1, 9, 1);
    wait_text(supplemental ? "0400 ." : "0200 .", right_pane, 1, 10);
    wait_text("0000 ..", right_pane, 1, 11);
    if (supplemental) {
      wait_text("Snippets", right_pane, 1, 12);
      wait_text("Sup1", right_pane, 1, 13);
      wait_text("Sup2", right_pane, 1, 14);
      wait_text("Sup3", right_pane, 1, 15);
      wait_text("Supplemental", right_pane, 1, 16);
      wait_text("MacDrives.HC", right_pane, 1, 17);
      wait_text("WebCam.HC", right_pane, 1, 18);
      wait_text("WebCamMeter.HC", right_pane, 1, 19);
      wait_text("WebCamSnap.HC", right_pane, 1, 20);
    }
    wait_text("T:/Home>", right_pane, 1, supplemental ? 21 : 12, 1);
  }
  keys({"3", "5", "shift-equal", "8", "backspace", "7", "semicolon", "ret"});
  wait_text("ans=0x0000002A=42");
  keys({"6", "shift-8", "ret", "8", "semicolon", "ret"});
  wait_text("ans=0x00000030=48");
  keys({"3", "8", "semicolon", "left", "left", "delete", "2", "right", "ret"});
  wait_text("ans=0x00000020=32");
  keys({"x", "semicolon", "ret"});
  wait_text("&LexExcept PrsStmt &LexStmt2Bin");
  wait_text("&ExeCmdLine ERROR: Undefined identifier");
  wait_text(R"(at ";" ~/Tmp.DD.Z)");
  // Wait for CmdLinePmt after the compiler error, then for GetStr in
  // the command itself. Both calls take input from the same keyboard.
  const auto focus=ReadPhysical<1>(vm,ReadBootExport(vm,"sys_focus_task"))[0];
  const auto counter=ReadBootExport(vm,"kbd")+offsetof(CKbdStateGlbls,cnt);
  auto input_wait=[&](bool prompt) {
    const uint64_t ready=TASKF_IDLE|(prompt ? TASKF_CMD_LINE_PMT : 0);
    for (unsigned i=0;i<80;i++) {
      const auto flags=ReadPhysical<1>(vm,focus+offsetof(CTask,task_flags),'w')[0];
      if ((flags&(TASKF_IDLE|TASKF_CMD_LINE_PMT))==ready)
        return;
      std::this_thread::sleep_for(10ms);
    }
    throw std::runtime_error(prompt ? "Compiler error did not return to CmdLinePmt" :
                                      "GetStr did not start reading input");
  };
  auto type_input=[&](std::initializer_list<const char *> line) {
    auto count=ReadPhysical<1>(vm,counter)[0];
    for (auto *name:line) {
      vm.Hmp("sendkey "+std::string(name)+" 5");
      // KbdHndlr counts both edges of each key, including Shift.
      count+=std::string_view(name).starts_with("shift-") ? 4 : 2;
      wait_mem(counter,count,"Incomplete key sequence in GetStr test");
    }
  };
  input_wait(true);
  type_input({"shift-apostrophe", "shift-2", "equal", "shift-5", "s", "backslash",
              "n", "shift-apostrophe", "comma", "shift-g", "e", "t", "shift-s",
              "t", "r", "shift-9", "shift-0", "semicolon", "ret"});
  input_wait(false);
  type_input({"a", "b", "backspace", "c", "ret"});
  wait_text("@=ac");

  constexpr uint64_t adam = 0x100300, win_left = 0x48, last_task = 0x88;
  auto winmgr = ReadPhysical<1>(vm, adam + last_task)[0];
  auto pane = ReadPhysical<1>(vm, winmgr + last_task)[0];
  Check(pane == ReadPhysical<1>(vm, ReadBootExport(vm,"ac") +
                                   offsetof(CAutoCompleteGlbls,task))[0],
        "AutoComplete did not stay above the terminals");
  auto left = ReadPhysical<1>(vm, pane + last_task)[0];
  auto right = ReadPhysical<1>(vm, left + last_task)[0];
  auto wait_windows = [&](const std::array<uint64_t, 4> &left_geometry,
                          const std::array<uint64_t, 4> &right_geometry) {
    std::array<uint64_t, 4> actual_left{}, actual_right{};
    for (unsigned i = 0; i < 80; ++i) {
      actual_left = ReadPhysical<4>(vm, left + win_left);
      actual_right = ReadPhysical<4>(vm, right + win_left);
      if (actual_left == left_geometry && actual_right == right_geometry)
        return;
      std::this_thread::sleep_for(20ms);
    }
    auto bounds = [](const std::array<uint64_t, 4> &box) {
      return std::to_string(int64_t(box[0])) + "," +
             std::to_string(int64_t(box[1])) + "," +
             std::to_string(int64_t(box[2])) + "," +
             std::to_string(int64_t(box[3]));
    };
    throw std::runtime_error(
        "Terminal bounds expected " + bounds(left_geometry) + " / " +
        bounds(right_geometry) + ", got " + bounds(actual_left) + " / " +
        bounds(actual_right));
  };
  wait_windows({1, 39, 2, 58}, {41, 78, 2, 58});
  type_cmd("WinMax;");
  wait_mem(left + win_left + 8, 78, "WinMax did not resize the focused task");
  type_cmd("WinTileHorz;");
  wait_windows({1, 78, 2, 29}, {1, 78, 31, 58});
  type_cmd("WinTileVert;");
  wait_windows({1, 39, 2, 58}, {41, 78, 2, 58});

  vm.ResetDeadline(35s);
  constexpr std::array<uint64_t, 4> right_pane_geometry{41, 78, 2, 58};
  type_cmd("WinHorz(4,32);WinVert(5,32);");
  wait_windows({4, 32, 5, 32}, right_pane_geometry);
  wait_text("MENU", false, 1, 4, 4);
  wait_text("[X]", false, 1, 4, 30);
  auto set_pointer = [&](int x, int y, bool right_pane = false) {
    auto marker = x * 1000 + y;
    type_cmd("MsSet(" + std::to_string(x) + "," + std::to_string(y) + ");" +
             std::to_string(marker) + ";");
    std::ostringstream reply;
    reply << "ans=0x" << std::uppercase << std::hex << std::setw(8)
          << std::setfill('0') << marker;
    wait_text(reply.str(), right_pane);
  };
  auto move_pointer = [&](int64_t &mouse_x, int64_t &mouse_y, int64_t x,
                          int64_t y) {
    while (mouse_x != x || mouse_y != y) {
      auto dx = std::clamp(x - mouse_x, int64_t(-80), int64_t(80));
      auto dy = std::clamp(y - mouse_y, int64_t(-80), int64_t(80));
      MouseMove(vm, dx * 2, dy * 2);
      std::this_thread::sleep_for(125ms);
      mouse_x += dx;
      mouse_y += dy;
    }
  };
  auto drag = [&](int dx, int dy, const std::array<uint64_t, 4> &expected) {
    MouseButton(vm, "left", true);
    std::this_thread::sleep_for(125ms);
    MouseMove(vm, dx, dy);
    wait_windows(expected, right_pane_geometry);
    MouseButton(vm, "left", false);
    std::this_thread::sleep_for(125ms);
  };
  set_pointer(163, 35);
  type_cmd("WinFocus(Fs->last_task);");
  wait_mem(pane + last_task, right,
           "WinFocus did not raise the right terminal");
  drag(48, 32, {7, 35, 7, 34});
  wait_mem(pane + last_task, left,
           "Title drag did not raise the left terminal");
  MouseMove(vm, 16, 16);
  std::this_thread::sleep_for(125ms);
  wait_windows({7, 35, 7, 34}, right_pane_geometry);
  set_pointer(51, 99);
  drag(32, 32, {9, 37, 9, 36});
  // The outer pixels of the corner are clear of the reference scroll thumb.
  set_pointer(311, 303);
  drag(48, 64, {9, 40, 9, 40});
  set_pointer(331, 115);
  drag(-32, 32, {9, 38, 9, 40});
  set_pointer(163, 331);
  drag(16, -48, {9, 38, 9, 37});
  std::cout << "Window borders moved and resized the terminal\n";
  type_cmd("WinTileVert;");
  wait_windows({1, 39, 2, 58}, right_pane_geometry);

  vm.ResetDeadline(15s);
  // The idle pane at (51,13) covers the right terminal's next answer.
  type_cmd("AutoComplete(0);");
  wait_mem(winmgr + last_task, left, "AutoComplete did not release the top window");
  type_cmd("WinFocus(Fs->last_task);");
  wait_mem(winmgr + last_task, right,
           "WinFocus did not raise the right terminal");
  keys({"7", "shift-8", "8", "semicolon", "ret"});
  wait_text("ans=0x00000038=56", true);
  set_pointer(620, 12, true);
  wait_text("[X]", true, 1, 1, 36);
  MouseButton(vm, "left", true);
  std::this_thread::sleep_for(125ms);
  MouseButton(vm, "left", false);
  wait_mem(winmgr + last_task, left, "Title-bar close did not close the right terminal");
  std::cout << "Title-bar close dismissed the right terminal\n";
  // The window manager restores focus on its next refresh.
  std::this_thread::sleep_for(150ms);
  keys({"7", "shift-8", "9", "semicolon", "ret"});
  wait_text("ans=0x0000003F=63");
  type_cmd("DocClear(,1);Type(\"::/Doc/Start.DD\");");
  wait_text(start_body);
  wait_text("ans=0x00000001=1");
  type_cmd("DocClear(,1);Dir;");
  wait_text(supplemental ? "ans=0x0000000B=11" : "ans=0x00000002=2");
  wait_text("Directory of T:/Home");
  type_cmd("Dir(\"::/Doc/St?rt.DD*\",1);");
  wait_text("Directory of T:/Doc");
  wait_text("__DATE__ __TIME__ SIZE");
  wait_text("00C8");
  wait_text("Start.DD.Z");

  if (extended) {
    vm.ResetDeadline(30s);
    type_cmd("DocClear(,1);");
    type_cmd(R"(ExeFile("::/LastClassRun.HC");)");
    wait_text("is a \"CTask\".");
    wait_text("is a \"Student\".");
    wait_text("is a \"School\".");
    wait_text("is a \"I64i\".");
    wait_text("PRESS A KEY");
    key("a");
    wait_text("Class:\"CCPU\"", false, 1, 60, std::string_view::npos, 180);
    wait_text("PRESS A KEY", false, 2, 60, std::string_view::npos, 180);
    key("a");
    wait_text("LastClass reports 7", false, 1, 60, std::string_view::npos, 180);
    std::cout << "LastClass.HC rendered both reports and returned to the prompt\n";
  }

  vm.ResetDeadline(14s);
  type_cmd("WinMax;");
  wait_mem(left + win_left + 8, 78,
           "WinMax did not prepare the graphics demos");
  auto screen = dir / "graphics-demo.ppm";
  auto shape_pixels = [&](Bytes &shape) {
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               screen.string() + R"("}})");
    const auto rgb = ReadVGA(screen);
    size_t count = 0;
    for (size_t i = 120 * 640; i < shape.size(); i++) {
      auto red = rgb[3 * i], green = rgb[3 * i + 1], blue = rgb[3 * i + 2];
      bool primary = (red == 0 && green == 0 && blue >= 128) ||
                     (red == 0 && blue == 0 && green >= 128) ||
                     (green == 0 && blue == 0 && red >= 128);
      shape[i] = primary ? red | green | blue : 0;
      count += primary;
    }
    return count;
  };
  constexpr struct
  {
    const char *name;
    size_t min_pixels, prompts;
  } demos[]{{"3DPoly.HC", 1200, 2}, {"Box.HC", 350, 1}};
  for (const auto &[demo, min_pixels, prompts] : demos) {
    vm.ResetDeadline(14s);
    type_cmd("DocClear(,1);");
    type_cmd(std::string("ExeFile(\"::/Demo/Graphics/") + demo + "\");");
    Bytes shape(640 * 480), first_shape;
    bool moved = false;
    for (unsigned i = 0; i < 100; i++) {
      if (shape_pixels(shape) > min_pixels) {
        if (first_shape.empty())
          first_shape = shape;
        else if (shape != first_shape) {
          moved = true;
          break;
        }
      }
      std::this_thread::sleep_for(26ms);
    }
    if (!moved)
      throw std::runtime_error(std::string(demo) + " did not animate on VGA");
    key("q");
    wait_text("T:/Home>", false, prompts);
    bool cleared = false;
    for (unsigned i = 0; i < 60; i++) {
      if (!shape_pixels(shape)) {
        cleared = true;
        break;
      }
      std::this_thread::sleep_for(26ms);
    }
    if (!cleared)
      throw std::runtime_error(std::string(demo) + " left pixels on VGA");
    std::cout << demo << " animated and returned to the prompt\n";
  }

  vm.ResetDeadline(27s);
  constexpr uint64_t win_inhibit = 0xC;
  const auto mouse = guest_state("ms", left);
  const auto refresh_count = guest_state("winmgr", left) +
                             offsetof(CWinMgrGlbls, updates);
  const auto old_inhibit = ReadPhysical<1>(vm, left + win_inhibit, 'w');
  type_cmd("DocClear(,1);");
  type_cmd("MsSet(180,152);ms.show=FALSE;");
  type_cmd(R"(ExeFile("::/Demo/Graphics/Symmetry.HC");)");
  wait_mem(left + win_left, 0, "Symmetry.HC did not remove its border");
  wait_mem(left + win_left + 8, 79, "Symmetry.HC did not maximize the window");
  DriveSymmetry(vm, screen, mouse, refresh_count);
  wait_text("T:/Home>");
  wait_mem(left + win_left, 1, "Symmetry.HC did not restore the window");
  Check(ReadPhysical<1>(vm, left + win_inhibit, 'w') == old_inhibit,
        "Symmetry.HC did not restore the task's input masks");
  type_cmd("ms.show=TRUE;");
  std::cout
      << "Symmetry.HC drew both reflections, disabled symmetry, and exited\n";

  vm.ResetDeadline(24s);
  type_cmd("DocClear(,1);");
  type_cmd("MsSet(8,0);ms.show=FALSE;");
  type_cmd(R"(ExeFile("::/Demo/PullDownMenu.HC");)");
  wait_text("A pull-down menu will appear", false, 1, 60,
            std::string_view::npos, 200);
  auto wait_menu = [&](int x, int y, std::array<uint8_t, 3> color) {
    for (unsigned i = 0; i < 60; i++) {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 screen.string() + R"("}})");
      const auto rgb = ReadVGA(screen);
      if (std::equal(color.begin(), color.end(),
                     rgb.begin() + (y * 640 + x) * 3))
        return;
      std::this_thread::sleep_for(25ms);
    }
    throw std::runtime_error("PullDownMenu.HC menu highlight differs");
  };
  constexpr std::array<uint8_t, 3> yellow{255, 255, 87};
  wait_menu(38, 3, yellow);
  MouseButton(vm, "left", true);
  std::this_thread::sleep_for(125ms);
  MouseMove(vm, 176, 36);
  wait_menu(126, 18, yellow);
  MouseButton(vm, "left", false);
  wait_text("Option # 1");

  auto nav_key = [&](const char *name, bool down) {
    KeyboardKey(vm, name, down);
    std::this_thread::sleep_for(125ms);
  };
  auto navigate = [&](const char *name) {
    nav_key(name, true);
    nav_key(name, false);
  };
  nav_key("meta_l", true);
  navigate("right");
  navigate("right");
  navigate("down");
  navigate("down");
  navigate("down");
  wait_menu(126, 26, yellow);
  nav_key("meta_l", false);
  wait_text("Option # 2");

  nav_key("meta_l", true);
  navigate("down");
  navigate("down");
  navigate("down");
  wait_menu(38, 26, yellow);
  nav_key("meta_l", false);
  wait_text("Cmd:2 ARG1:1C ARG2:201");
  std::cout
      << "PullDownMenu.HC selected commands by mouse and keyboard and exited\n";

  vm.ResetDeadline(30s);
  // GrUpdateTaskWin marks the task while DrawCtrls changes its geometry.
  // Other windows and the VGA copy can keep the global refresh flag set.
  const auto drawing_task=guest_state("sys_task_being_scrn_updated",left);
  auto sample_window = [&](const auto &read, const char *name) {
    const auto previous = ReadPhysical<1>(vm, refresh_count)[0];
    for (unsigned i = 0; i < 80; ++i) {
      // Vary the pause interval so retries cover different phases of refresh.
      vm.Command(R"({"execute":"stop"})");
      if (ReadPhysical<1>(vm,drawing_task)[0]!=left) {
        const auto sample = read();
        vm.Command(R"({"execute":"cont"})");
        return sample;
      }
      vm.Command(R"({"execute":"cont"})");
      std::this_thread::sleep_for(std::chrono::milliseconds(6 + (i * 7) % 25));
    }
    const auto completed = ReadPhysical<1>(vm, refresh_count)[0] - previous;
    throw std::runtime_error(std::string("Could not sample ") + name +
                             " outside its redraw after " + std::to_string(completed) +
                             " completed window updates");
  };
  // DrawCtrls temporarily expands the window to paint its border controls.
  auto window_bounds = [&] { return ReadPhysical<4>(vm, left + win_left); };
  type_cmd("DocClear(,1);");
  type_cmd("MsSet(320,240);ms.show=FALSE;");
  type_cmd("Seed(12345);0xCA11;");
  wait_text("ans=0x0000CA11");
  const auto tree_window = sample_window(window_bounds, "the tree's starting window");
  const auto tree_draw = ReadPhysical<1>(vm, left + offsetof(CTask,draw_it))[0];
  type_cmd(R"(ExeFile("::/Demo/Graphics/CommonAncestor.HC");)");
  wait_text("PRESS A KEY", false, 1, 60, std::string_view::npos, 500);
  Bytes tree(640 * 480), panned(tree.size());
  Check(shape_pixels(tree) > 800, "CommonAncestor.HC did not draw the tree");

  constexpr uint64_t scroll_x = 0x100, scroll_y = 0x108, scroll_z = 0x110;
  constexpr uint64_t mouse_lb = 160;
  auto wait_button = [&](bool down) {
    for (unsigned i = 0; i < 100; ++i) {
      if (ReadPhysical<1>(vm, mouse + mouse_lb, 'b')[0] == uint64_t(down))
        return;
      std::this_thread::sleep_for(20ms);
    }
    throw std::runtime_error("Guest did not consume the left button transition");
  };
  vm.ResetDeadline(10s);
  KeyboardKey(vm, "ctrl", true);
  std::this_thread::sleep_for(125ms);
  MouseButton(vm, "left", true);
  wait_button(true);
  MouseMove(vm, 98, 70);
  wait_mem(left + scroll_x, 48, "Ctrl-left drag did not pan horizontally");
  wait_mem(left + scroll_y, 32, "Ctrl-left drag did not pan vertically");
  auto wait_tree = [&](int dx, int dy) {
    for (unsigned i = 0; i < 60; i++) {
      shape_pixels(panned);
      bool same = true;
      for (int y = 132; y < 320 && same; y++)
        for (int x = 24; x < 300 && same; x++)
          same = tree[y * 640 + x] == panned[(y + dy) * 640 + x + dx];
      if (same)
        return true;
      std::this_thread::sleep_for(20ms);
    }
    return false;
  };
  Check(wait_tree(48, 32), "The tree did not move with the window pan");
  MouseButton(vm, "left", false);
  wait_button(false);
  const auto before_move = ReadPhysical<2>(vm, mouse);
  MouseMove(vm, 20, 16);
  wait_mem(mouse, before_move[0] + 10, "Released mouse did not move horizontally");
  wait_mem(mouse + 8, before_move[1] + 8, "Released mouse did not move vertically");
  Check(wait_tree(48, 32), "The released mouse moved the tree");
  // DrawCtrls temporarily clears the pan while painting the controls.
  const auto released_pan = sample_window(
      [&] { return ReadPhysical<2>(vm, left + scroll_x); }, "the released pan");
  Check(released_pan == std::array<uint64_t, 2>{48, 32},
        "The pan changed after releasing the left button");

  MouseButton(vm, "left", true);
  wait_button(true);
  MouseMove(vm, -114, -80);
  wait_mem(left + scroll_x, uint64_t(-16),
           "Negative horizontal pan was not snapped");
  wait_mem(left + scroll_y, uint64_t(-8),
           "Negative vertical pan was not snapped");
  Check(wait_tree(-16, -8), "The tree did not move to the negative pan");
  MouseButton(vm, "left", false);
  wait_button(false);
  MouseButton(vm, "right", true);
  wait_mem(left + scroll_x, 0, "Ctrl-right did not reset the horizontal pan");
  wait_mem(left + scroll_y, 0, "Ctrl-right did not reset the vertical pan");
  wait_mem(left + scroll_z, 0, "Ctrl-right did not reset the depth pan");
  Check(wait_tree(0, 0), "Ctrl-right did not restore the tree");
  MouseButton(vm, "right", false);
  KeyboardKey(vm, "ctrl", false);
  key("q");
  wait_text("T:/Home>");
  for (unsigned i = 0; i < 60; i++) {
    if (!shape_pixels(tree))
      break;
    std::this_thread::sleep_for(26ms);
  }
  Check(!shape_pixels(tree), "CommonAncestor.HC left the tree on VGA");
  // SettingsPop clears draw_it before its refresh and second restoration.
  // A blank frame or a previously printed prompt alone is not completion.
  type_cmd("54321;");
  wait_text("ans=0x0000D431=54321");
  const auto restored_window = sample_window(window_bounds, "the tree's restored window");
  if (restored_window != tree_window) {
    std::ostringstream message;
    message << "CommonAncestor.HC window bounds (expected, restored)";
    for (size_t i=0;i<tree_window.size();i++)
      message << " (" << int64_t(tree_window[i]) << ',' << int64_t(restored_window[i]) << ')';
    throw std::runtime_error(message.str());
  }
  Check(ReadPhysical<1>(vm, left + offsetof(CTask,draw_it))[0] == tree_draw,
        "CommonAncestor.HC did not restore the drawing callback");
  std::cout << "CommonAncestor.HC panned, reset the tree, and returned to the prompt\n";

  vm.ResetDeadline(40s);
  const auto shading_window = sample_window(window_bounds, "the sphere's starting window");
  type_cmd("DocClear(,1);");
  int64_t view_x = 320, view_y = 240;
  set_pointer(view_x, view_y);
  type_cmd(R"(ExeFile("::/Demo/Graphics/Shading.HC");)");
  wait_text("Move mouse to change light source.", false, 1, 60,
            std::string_view::npos, 250);
  constexpr uint64_t ctrl_head = 0x398, scrn_bounds = 0x48;
  const auto head = left + ctrl_head;
  auto find_view = [&]() -> uint64_t {
    for (auto c = ReadPhysical<1>(vm, head)[0]; c && c != head;
         c = ReadPhysical<1>(vm, c)[0])
      if (ReadPhysical<1>(vm, c + 24)[0] == 3)
        return c;
    return 0;
  };
  const auto view = find_view();
  Check(view, "Shading.HC did not create the view-angle control");
  const auto state = ReadPhysical<1>(vm, view + 104)[0];
  wait_mem(state, 4, "Shading.HC changed the initial X angle");
  Check(ReadPhysical<2>(vm, state + 8) == std::array<uint64_t, 2>{14, 12},
        "Shading.HC changed the initial Y or Z angle");
  const auto angles_box = ReadPhysical<4>(vm, view + scrn_bounds);
  Check(angles_box == std::array<uint64_t, 4>{549, 640, 388, 480},
        "Shading.HC placed the control outside its reference bounds");

  bool sphere = false, ticks = false;
  for (unsigned i = 0; i < 100 && !(sphere && ticks); ++i) {
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               screen.string() + R"("}})");
    const auto rgb = ReadVGA(screen);
    size_t red = 0, blue = 0;
    for (int y = 140; y < 340; ++y)
      for (int x = 170; x < 470; ++x) {
        auto p = 3 * (y * 640 + x);
        const auto r = rgb[p], g = rgb[p + 1], b = rgb[p + 2];
        red += r >= 128 && r > g + 64 && r > b + 64;
        blue += b >= 128 && b > r + 64 && b > g + 64;
      }
    sphere = red > 1000 && blue > 1000;
    constexpr auto tick = 3 * (421 * 640 + 569);
    ticks = rgb[tick] == 0 && rgb[tick + 1] == 0 && rgb[tick + 2] == 0;
    if (!(sphere && ticks))
      std::this_thread::sleep_for(25ms);
  }
  Check(sphere, "Shading.HC did not draw both shaded hemispheres");
  Check(ticks, "Shading.HC did not draw the reference scale ticks");

  // The window manager reads the mouse once per frame. One frame may
  // already be drawing when QMP queues the input. Keep the scene deadline.
  auto wait_shading=[&](auto ready,const char *error) {
    const auto start=ReadPhysical<1>(vm,refresh_count)[0];
    while (!ready()) {
      if (ReadPhysical<1>(vm,refresh_count)[0]-start>=4) {
        Check(ready(),error);
        return;
      }
      std::this_thread::sleep_for(15ms);
    }
  };
  move_pointer(view_x, view_y, angles_box[0] + 22, angles_box[2] + 33);
  wait_shading([&] {
    return ReadPhysical<2>(vm,mouse)==
           std::array<uint64_t,2>{uint64_t(view_x),uint64_t(view_y)};
  }, "Shading.HC did not receive the pointer position");
  MouseButton(vm, "left", true);
  wait_shading([&] { return ReadPhysical<1>(vm,state)[0]==12; },
               "The X angle did not snap on click");
  MouseMove(vm, 0, 48);
  wait_shading([&] { return ReadPhysical<1>(vm,state)[0]==36; },
               "The X angle did not track the drag");
  MouseButton(vm, "left", false);
  wait_shading([&] { return !ReadPhysical<1>(vm,mouse+mouse_lb,'b')[0]; },
               "Shading.HC did not receive the button release");
  key("q");
  wait_shading([&] { return !find_view(); },
               "Shading.HC left its control in the queue");
  wait_text("T:/Home>");
  type_cmd("54322;");
  wait_text("ans=0x0000D432=54322");
  Check(sample_window(window_bounds, "the sphere's restored window") == shading_window,
        "Shading.HC did not restore the terminal geometry");
  std::cout << "Shading.HC drew the sphere and accepted a view-angle drag\n";

  // The scrollbar exercise deliberately moves the document's edit cursor.
  DriveDigits(vm, dir, boot);

  if (extended) {
    vm.ResetDeadline(30s);
    type_cmd(R"(ExeFile("::/TimeClockInputProbe.HC");)");
    wait_text("TimeClock input in", false, 1, 60, std::string_view::npos, 300);
    wait_text("Press <ESC> when done.");
    keys({"s", "t", "a", "r", "t", "ret", "w", "o", "r", "k", "esc"});
    wait_text("TimeClock input out", false, 1, 60, std::string_view::npos, 300);
    wait_text("Press <ESC> when done.", false, 2);
    keys({"d", "o", "n", "e", "esc"});
    wait_text("TimeClock input 07", false, 1, 60, std::string_view::npos, 300);
    wait_text("T:/Home>");
    bool ready = false;
    for (unsigned i = 0; i < 160; ++i) {
      if ((ReadPhysical<1>(vm, left + 0x18, 'w')[0] & 0x218) == 0x218) {
        ready = true;
        break;
      }
      std::this_thread::sleep_for(25ms);
    }
    Check(ready, "TimeClock did not return to the command prompt");
    std::cout << "TimeClock saved both typed descriptions and ordered timestamps\n";
  }

  vm.ResetDeadline(30s);
  type_cmd("WinHorz(4,27);WinVert(5,18);");
  constexpr std::array<uint64_t, 4> scroll_window{4, 27, 5, 18};
  set_pointer(160, 104);
  type_cmd(R"HC(U0 Sl(){I64 i;for(i=0;i<60;i++)"%02d ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789\n",i;PressAKey;})HC");
  type_cmd("DocClear(,1);Sl;");
  try {
    wait_text("PRESS A KEY", false, 1, 60, std::string_view::npos, 300);
  } catch (const std::exception &error) {
    auto cells = FileRead(path);
    std::string visible;
    for (size_t row = 4; row < 20; ++row) {
      for (size_t col = 4; col <= 27; ++col) {
        auto ch = cells[(row * 80 + col) * 4];
        visible += ch >= 32 && ch < 127 ? char(ch) : ' ';
      }
      visible += '\n';
    }
    throw std::runtime_error(std::string(error.what()) + "\n" + visible);
  }

  constexpr uint64_t next_ctrl = 0x398, put_doc = 0x30;
  constexpr uint64_t ctrl_box = 0x48, ctrl_flags = 0x20;
  constexpr uint64_t line_start = 0x80, top_line = 0x84;
  auto horz = ReadPhysical<1>(vm, left + next_ctrl)[0];
  auto vert = ReadPhysical<1>(vm, horz)[0];
  const auto doc = ReadPhysical<1>(vm, left + put_doc)[0];
  const auto vert_state = ReadPhysical<1>(vm, vert + 0x68)[0];
  auto wait_scroll = [&](auto ready, const char *error) {
    for (unsigned i = 0; i < 80; ++i) {
      if (ready())
        return;
      std::this_thread::sleep_for(20ms);
    }
    const auto xy = ReadPhysical<2>(vm, mouse);
    const auto box = ReadPhysical<4>(vm, vert + ctrl_box);
    const auto state = ReadPhysical<3>(vm, vert_state);
    const auto geometry = ReadPhysical<4>(vm, left + win_left);
    std::ostringstream detail;
    detail << error << "; mouse=" << xy[0] << ',' << xy[1]
           << " left=" << ReadPhysical<1>(vm, mouse + mouse_lb, 'b')[0]
           << " top=" << ReadPhysical<1>(vm, doc + top_line, 'w')[0]
           << " column=" << ReadPhysical<1>(vm, doc + line_start, 'w')[0]
           << " vertical min/pos/max=" << state[0] << ',' << state[1] << ',' << state[2]
           << " box=" << box[0] << ',' << box[1] << ',' << box[2] << ',' << box[3]
           << " flags=" << ReadPhysical<1>(vm, vert + ctrl_flags)[0]
           << " window=" << geometry[0] << ',' << geometry[1] << ','
           << geometry[2] << ',' << geometry[3]
           << " refresh=" << ReadPhysical<1>(vm, refresh_count)[0];
    throw std::runtime_error(detail.str());
  };
  auto wait_view = [&](uint64_t offset, uint64_t expected, const char *error) {
    wait_scroll([&] { return ReadPhysical<1>(vm, doc + offset, 'w')[0] == expected; },
                error);
  };
  auto wait_refresh = [&] {
    const auto previous = ReadPhysical<1>(vm, refresh_count)[0];
    wait_scroll([&] { return ReadPhysical<1>(vm, refresh_count)[0] != previous; },
                "The window manager did not finish a refresh");
  };
  auto wait_pointer = [&](int64_t x, int64_t y) {
    wait_scroll([&] {
      return ReadPhysical<2>(vm, mouse) ==
             std::array<uint64_t, 2>{uint64_t(x), uint64_t(y)};
    }, "Guest mouse did not reach the scrollbar target");
  };
  auto check_scroll_window = [&](const char *error) {
    // DrawCtrls temporarily expands the task bounds to draw on its border.
    const auto geometry = sample_window(
        [&] { return ReadPhysical<4>(vm, left + win_left); }, "the scrollbar window");
    if (geometry != scroll_window) {
      std::ostringstream detail;
      detail << error << "; expected 4,27,5,18, got " << geometry[0]
             << ',' << geometry[1] << ',' << geometry[2] << ',' << geometry[3];
      throw std::runtime_error(detail.str());
    }
  };
  check_scroll_window("The scrollbar window did not start at the requested size");
  wait_view(top_line, 48, "The scrollbar document did not start at its end");
  MouseButton(vm, "wheel-up", true);
  MouseButton(vm, "wheel-up", false);
  wait_view(top_line, 47, "A wheel notch did not scroll one line");
  // The document changes before CtrlsUpdate publishes the screen rectangle.
  // Grab the thumb only after a completed refresh at its new position.
  wait_refresh();
  wait_scroll([&] {
    return ReadPhysical<3>(vm, vert_state) == std::array<uint64_t, 3>{0, 47, 48} &&
           ReadPhysical<4>(vm, vert + ctrl_box) ==
               std::array<uint64_t, 4>{224, 231, 145, 152};
  }, "The vertical thumb rectangle did not reflect the wheel scroll");

  int64_t mouse_x = 160, mouse_y = 104;
  wait_pointer(mouse_x, mouse_y);
  auto grab_thumb = [&](uint64_t ctrl) {
    auto box = ReadPhysical<4>(vm, ctrl + ctrl_box);
    int64_t x = box[0] + 3, y = box[2] + 3;
    move_pointer(mouse_x, mouse_y, x, y);
    wait_pointer(x, y);
    wait_scroll([&] { return ReadPhysical<4>(vm, ctrl + ctrl_box) == box; },
                "The scrollbar thumb moved before capture");
    MouseButton(vm, "left", true);
    wait_button(true);
    wait_scroll([&] { return ReadPhysical<1>(vm, ctrl + ctrl_flags)[0] == 23; },
                "The scrollbar thumb did not capture the mouse");
  };
  grab_thumb(vert);
  MouseMove(vm, 0, -100);
  mouse_y -= 50;
  wait_pointer(mouse_x, mouse_y);
  wait_view(top_line, 27, "The vertical thumb did not scroll the document");
  MouseButton(vm, "left", false);
  wait_button(false);
  wait_mem(vert + ctrl_flags, 7, "The vertical thumb did not release");
  check_scroll_window("The vertical thumb resized the window");

  wait_refresh();
  grab_thumb(horz);
  MouseMove(vm, 96, 0);
  wait_pointer(mouse_x + 48, mouse_y);
  wait_mem(horz + 40, 64, "The horizontal thumb did not move");
  wait_text("CDEFGH", false, 1, 5, 4, 120);
  MouseButton(vm, "left", false);
  wait_button(false);
  wait_mem(horz + ctrl_flags, 7, "The horizontal thumb did not release");
  wait_text("27 ABC", false, 1, 5, 4, 120);
  wait_view(line_start, 0, "The cursor did not restore the viewport");
  check_scroll_window("The horizontal thumb resized the window");
  key("q");
  std::cout << "Scrollbar thumbs and wheel scrolled the terminal document\n";
}

static int TestUserTask(int argc, char **argv, std::string_view mode)
{
  char path[] = "/tmp/unholyos-user-task-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    fs::create_directories(dir);
    CMonitor vm(argv[2], argv[3], dir, "pc", "512", false);
    vm.Connect();
    const auto output = vm.Boot(dir / "serial.log");
    if (mode == "--digits")
      DriveDigits(vm, dir, output);
    else if (mode == "--user-task")
      DriveUserTask(vm, dir, output);
    else {
      const std::string_view expected =
          mode == "--home-startup-override" ? "MakeHome override T:/Home / 0\n" :
          mode == "--home-startup-root" ?
              "HomeSys T:/ 1 1 42 1 0\nHome hooks T:/ 123 42 / /Adam/Opt\n" :
              "HomeSys T:/Home 1 1 42 1 0\nHome hooks T:/Home 123 42 / /Adam/Opt\n";
      if (output.find(expected) == std::string::npos ||
          output.find("Home native fallbacks 0 0\n") == std::string::npos) {
        std::this_thread::sleep_for(150ms);
        std::smatch match;
        if (std::regex_search(output, match, std::regex(R"(text base (0x[0-9a-f]+))"))) {
          const auto capture = dir / "home-startup-text.bin";
          vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                     std::to_string(std::stoull(match[1].str(), nullptr, 16)) +
                     R"(,"size":19200,"filename":")" + capture.string() + R"("}})");
          const auto cells = FileRead(capture);
          std::ofstream terminal(dir / "home-startup-text.txt");
          for (size_t i = 0; i + 4 <= cells.size(); i += 4) {
            terminal << (cells[i] ? static_cast<char>(cells[i]) : ' ');
            if ((i + 4) % (80 * 4) == 0)
              terminal << '\n';
          }
        }
        throw std::runtime_error("Unexpected HomeSys startup output\n" + output);
      }
      std::smatch match;
      Check(std::regex_search(output, match, std::regex(R"(, focus (0x[0-9a-f]+),)")),
            "Missing Adam's early boot task");
      const auto adam = std::stoull(match[1].str(), nullptr, 16);
      const auto cwd = ReadPhysical<1>(vm, adam + offsetof(CTask, cur_dir))[0];
      Check(cwd && (ReadPhysical<1>(vm, cwd)[0] & 0xFFFF) == '/',
            "Adam did not return to the root directory after HomeSys");
      std::cout << expected;
    }
    vm.Command(R"({"execute":"quit"})");
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
