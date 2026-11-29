#pragma once

constexpr std::string_view flood_fill_output =
    "fill region 48 A1B582AFB5972DE5\n"
    "fill boundary 48 8421AE126C7CED25\n"
    "fill dither 128 B16124DE9090DEA5\n"
    "fill xor 6 BC485F29989517E5\n"
    "fill depth 4 041C8166341270CB 18B09C2E6758C549\n"
    "fill symmetry 6 101D6F5E76191AC5 1CA312FDBF5F72ED\n"
    "fill transform 12 DA390E6207FC8CB5 796135481584641D\n"
    "flood fill 1FF\n";

constexpr std::string_view music_precision_output =
    "MP initial 3FF0000000000000 4004000000000000 3FECCCCCCCCCCCCD\n"
    "MP reset 3FF0000000000000 4004000000000000 3FECCCCCCCCCCCCD\n"
    "MP literal 3FD0000000000001 4004000000000000 3FECCCCCCCCCCCCD\n"
    "MP w 4010000000000000\n"
    "MP h 4000000000000000\n"
    "MP q 3FF0000000000000\n"
    "MP e 3FE0000000000000\n"
    "MP s 3FD0000000000001\n"
    "MP wt 4005555555555555\n"
    "MP ht 3FF5555555555555\n"
    "MP qt 3FE5555555555555\n"
    "MP et 3FD5555555555555\n"
    "MP st 3FC5555555555557\n"
    "MP w. 4018000000000000\n"
    "MP h. 4008000000000000\n"
    "MP q. 3FF8000000000000\n"
    "MP e. 3FE8000000000000\n"
    "MP s. 3FD8000000000002\n"
    "MP wt. 4010000000000000\n"
    "MP ht. 4000000000000000\n"
    "MP qt. 3FF0000000000000\n"
    "MP et. 3FE0000000000000\n"
    "MP st. 3FD0000000000001\n"
    "MP w.t 4010000000000000\n"
    "MP h.t 4000000000000000\n"
    "MP q.t 3FF0000000000000\n"
    "MP e.t 3FE0000000000000\n"
    "MP s.t 3FD0000000000001\n"
    "MP qtt 3FDC71C71C71C71C\n"
    "MP stt 3FBC71C71C71C71F\n"
    "MP q.. 4002000000000000\n"
    "MP s.. 3FE2000000000002\n"
    "MP DONE\n";

constexpr std::string_view math_helpers_output =
    "round -21 -20 -30 -20\n"
    "round -20 -20 -20 -20\n"
    "round -19 -10 -20 -20\n"
    "round -10 -10 -10 -10\n"
    "round -9 0 -10 -10\n"
    "round -1 0 -10 -10\n"
    "round 0 0 0 0\n"
    "round 1 0 0 10\n"
    "round 9 0 0 10\n"
    "round 10 10 10 10\n"
    "round 11 10 10 20\n"
    "round 19 10 10 20\n"
    "round 20 20 20 20\n"
    "math integer 903D605CF130C49A 65978B3FBB23DE21\n"
    "math floating 023263F76EC7DF9A\n"
    "math clamp C000000000000000 4008000000000000 3FF4000000000001\n"
    "math reversed 4020000000000000 4008000000000000 4020000000000000\n"
    "math zero 8000000000000000 8000000000000000 8000000000000000\n"
    "math finite C016000000000000 4002000000000001 C008000000000000\n"
    "math nan1 3FF0000000000000 7FF8000000001234 7FF8000000001234\n"
    "math nan2 3FF0000000000000 4008000000000000 3FF0000000000000\n"
    "math infinity 4008000000000000 C008000000000000 4008000000000000\n"
    "math powers 0000000000000000 4058FFFFFFFFFFFE 7FF0000000000000\n"
    "math indirect -10 20\n"
    "Math helpers done\n";

constexpr std::string_view sprite_flood_output =
    "sprite flood stream 95BB364C84E33F56\n"
    "sprite flood single 026661834AEEFF05 66901F20C6B79EE1\n"
    "sprite flood F\n";

constexpr CTextProbe math_probes[]{{"math-helpers", "/MathHelpersProbe.HC",
                                    "/MathHelpersProbe.BIN.Z", "round -21 ",
                                    "Math helpers done", math_helpers_output}};
constexpr CTextProbe music_precision_probes[]{
    {"music-precision", "/MusicPrecision.HC", "/MusicPrecision.BIN.Z",
     "MP initial ", "MP DONE", music_precision_output}};
constexpr std::string_view waveform_output =
    "WSaw F6CA3FD7003C2305 B051024DD6A03093 16B9595DFE3B3F05 242941C922C21D8E\n"
    "ESaw 694225FA29725D4F D7E4FCFA299D713D E90225FA29725D4F 694225FA29725D4F\n"
    "WFullSaw 1F923FD7003C2305 3DF44450134EF049 A203941113C63005 D598BE45B782038D\n"
    "EFullSaw C7B225FA29725D4F D7E4FCFA299D713D E90225FA29725D4F C7B225FA29725D4F\n"
    "WCaw CC8A3FD7003C2305 807ABC3FC562C5CB 0E3E0BA7E4785E63 9138104E791CD438\n"
    "ECaw 134225FA29725D4F C8A4FCFA299D713D 690225FA29725D4F 134225FA29725D4F\n"
    "WFullCaw 1F923FD7003C2305 3DF44450134EF049 2203941113C63005 5598BE45B782038D\n"
    "EFullCaw C7B225FA29725D4F C8A4FCFA299D713D E90225FA29725D4F C7B225FA29725D4F\n"
    "WTri 3FB23FD7003C2305 BBC74D9C8E65B52D F1F1317325270A8C D11F7326D7B667CF\n"
    "ETri 9DB225FA29725D4F D7E4FCFA299D713D 690225FA29725D4F 9DB225FA29725D4F\n"
    "WFullTri 5E723FD7003C2305 425D13C679C6CD3D 7C2A4BCA0BEDAD33 826C54C130AC19E7\n"
    "EFullTri 9DB225FA29725D4F D7E4FCFA299D713D E90225FA29725D4F 9DB225FA29725D4F\n"
    "Wave direct 3FD0000000000000\n"
    "Waveforms done\n";
constexpr CTextProbe doc_song_probes[]{
    {"doc-song", "/DocSongProbe.HC", "", "Doc songs ", "Doc songs ",
     "Doc songs FF\n", {}, true}};

constexpr CTextProbe sound_effects_probes[]{
    {"sound-effects", "/SoundEffectsProbe.HC", "/SoundEffectsProbe.BIN.Z",
     "Sound effects ", "Sound effects 3F", "Sound effects 3F\n"}};

constexpr CTextProbe waveform_probes[]{
    {"waveform", "/WaveformProbe.HC", "/WaveformProbe.BIN.Z", "WSaw ",
     "Waveforms done", waveform_output}};
constexpr CTextProbe training_input_probes[]{
    {"training-input", "/InputTrainingProbe.HC", "",
     "Training result ", "Training result FF", "Training result FF\n", {}, true}};
constexpr CTextProbe file_editor_probes[]{
    {"file-editor", "/FileEditorProbe.HC", "",
     "File editor ", "File editor 1FF", "File editor 1FF\n", {}, true}};
constexpr CTextProbe key_map_probes[]{
    {"key-map", "/KeyMapProbe.HC", "", "Key map probe ", "Key map probe FF",
     "Key map probe FF\n", {}, true}};
constexpr CTextProbe god_input_probes[]{
    {"god-input", "/GodInputProbe.HC", "", "God input ", "God input ",
     "God input 7F\n", {}, true}};
constexpr CTextProbe god_vocabulary_probes[]{
    {"god-vocabulary", "/GodVocabularyProbe.HC", "", "God vocabulary ",
     "God vocabulary checks ",
     "God vocabulary 7569 8FAEDDDD52AF79FD\nGod vocabulary checks FF\n",
     {}, true}};
constexpr CTextProbe god_song_probes[]{
    {"god-song", "/GodSongProbe.HC", "", "God song checks ",
     "God song checks ", "God song checks FF\n", {}, true}};
constexpr CTextProbe god_bible_probes[]{
    {"god-bible", "/GodBibleProbe.HC", "", "Bible probe ", "Bible probe ",
     "Bible probe FFF 1252\n", {}, true}};
constexpr CTextProbe god_doodle_probes[]{
    {"god-doodle", "/GodDoodleProbe.HC", "", "Doodle bitmap ", "Doodle checks ",
     "Doodle bitmap 640 472 302098 C702EBD576E52EC0\nDoodle checks F 646\n", {}, true}};
constexpr CTextProbe help_idx_probes[]{
    {"help-idx", "/HelpIdxProbe.HC", "", "Help index checks ", "Help index editor ",
     "Help index checks 3FF\nHelp index editor 1\n", {}, true}};
constexpr CTextProbe source_map_probes[]{
    {"source-map", "/SourceMapProbe.HC", "", "Source map checks ",
     "Address map editor ", "Source map checks 7FF\nAddress map editor 1\n", {}, true},
    {"expression-map", "/ExprMapProbe.HC", "", "Expression JIT ",
     "Expression AOT ", "Expression JIT 7\nExpression AOT 7\n", {}, true},
    {"funseg-cache", "/FunSegCacheProbe.HC", "", "Function segment cache ",
     "Function segment cache ", "Function segment cache 3F\n", {}, true},
    {"stack-probe", "/StackProbe.HC", "", "Stack report checks ",
     "Stack report checks ", "Stack report checks 7F\n", {}, true}};
constexpr CTextProbe raw_vga_probes[]{
    {"raw-vga", "/RawVGAProbe.HC", "", "Raw VGA checks ",
     "Raw VGA checks ", "Raw VGA checks FF\n", {}, true}};
constexpr CTextProbe raw_report_probes[]{
    {"raw-report", "/RawReportProbe.HC", "", "Raw report checks ",
     "Raw report checks ", "Raw report checks 3F\n", {}, true}};
constexpr CTextProbe dictionary_probes[]{
    {"dictionary", "/DictionaryProbe.HC", "", "Dictionary probe ",
     "Dictionary probe 3F", "Dictionary probe 3F\n", {}, true}};

struct CModuleFile
{
  fs::path source;
  const char *guest_name, *evidence_name;
};

enum class CStockStartup { None, Decline, Tour };
enum class CDesktopTest {
  None, Progress, Debugger, UnhandledException, KeyboardShortcuts, KeyboardCallbacks,
  ExtendedASCII, MouseGrid,
  TaskShortcuts, UserTerminal,
  RebootCall, RebootKey, RebootPrompt, DictionaryInstall, DictionaryWriteFailure,
  ScreenCastVideo, MultiProc, SpriteMesh, SpriteCurves, SpriteText, SpriteGeometry,
  SpriteInterpolation, DocSpriteHit, DocSpriteMesh, GrabMouse, SpriteCode,
  DictionaryGenerator, DictionaryGeneratorHolyC,
  MenuDiagnostic, CompilerDiagnostic, CompilerCmpDiagnostic, CompilerWarning,
  CompilerForwardWarning, CompilerHeaderWarning,
  ExternImportOption, ExternImportOptionJIT,
  AOTDataHeap, AOTDataHeapInvalid, NativeSourceMap
};

static void CheckAOTDataHeapImage(const Bytes &bin)
{
  Check(bin.size() > BIN_HEADER_SIZE && bin.size() < 8192 &&
            ReadLE(bin, offsetof(CBinFile, bin_signature), 4) == BIN_SIGNATURE_VAL &&
            ReadLE(bin, offsetof(CBinFile, file_size), 8) == bin.size(),
        "Invalid TOSB image for data-heap globals");
  const size_t patch = ReadLE(bin, offsetof(CBinFile, patch_table_offset), 8);
  Check(patch >= BIN_HEADER_SIZE && patch < bin.size(), "Invalid TOSB patch table");
  std::map<std::string, uint64_t> heap_sizes;
  size_t pos = patch;
  while (pos < bin.size() && bin[pos] != IET_END) {
    const auto type = bin[pos++];
    const uint64_t count = ReadLE(bin, pos, 4);
    pos += 4;
    const auto end = std::find(bin.begin() + pos, bin.end(), 0);
    Check(end != bin.end(), "Unterminated TOSB record name");
    const std::string name(bin.begin() + pos, end);
    pos = end - bin.begin() + 1;
    if (IET_REL32_EXPORT <= type && type <= IET_IMM64_EXPORT)
      continue;
    if (type == IET_MAIN)
      continue;
    if (type == IET_ABS_ADDR) {
      Check(count <= (bin.size() - pos) / 4, "Truncated TOSB absolute offsets");
      pos += 4 * count;
      continue;
    }
    Check(type == IET_DATA_HEAP && count >= 2, "Unexpected TOSB heap record");
    const auto size = ReadLE(bin, pos, 8);
    pos += 8;
    Check(heap_sizes.emplace(name, size).second && count <= (bin.size() - pos) / 4,
          "Duplicate or truncated TOSB heap record");
    for (uint64_t i = 0; i < count; i++, pos += 4) {
      const auto rip = ReadLE(bin, pos, 4);
      Check(rip >= 2 && BIN_HEADER_SIZE + rip + 8 <= patch &&
                ReadLE(bin, BIN_HEADER_SIZE + rip - 2, 2) == 0xB848 &&
                ReadLE(bin, BIN_HEADER_SIZE + rip, 8) == 0,
            "Invalid TOSB heap address placeholder");
    }
  }
  Check(pos < bin.size() && heap_sizes == std::map<std::string, uint64_t>{
            {"HeapCounter", 8}, {"HeapSlots", 65536}},
        "TOSB heap records have the wrong names or allocation sizes");
}

static void CheckSpriteFrames(const Bytes &bytes, size_t frame_size,
                              std::span<const uint32_t> expected)
{
  Check(bytes.size() == expected.size() * frame_size,
        "Incomplete sprite canvas bytes");
  for (size_t frame = 0; frame < expected.size(); frame++) {
    uint32_t hash = 0;
    for (size_t i = 0; i < frame_size; i++)
      hash = 31 * hash + bytes[frame * frame_size + i];
    Check(hash == expected[frame], "Sprite canvas differs from TempleOS");
  }
}

// Uses the same QMP input and physical-memory readers as the boot tests.
static void DriveCharacterGraphics(
    CMonitor &vm, const fs::path &dir, const std::string &boot, bool reference,
    bool tic = false, bool breaks = false, bool screen_capture = false,
    bool spline = false, bool flood_fill = false, bool blot = false,
    bool sprite_flood = false, bool music_demo = false,
    std::span<const CTextProbe> text_probes = {},
    std::span<const CModuleFile> module_files = {},
    uint64_t memory_limit = 0x20000000,
    std::string_view startup_output = {},
    CStockStartup stock = CStockStartup::None,
    CDesktopTest desktop = CDesktopTest::None)
{
  const bool reference_dictionary = reference && !text_probes.empty() &&
      std::string_view(text_probes.front().name) == "dictionary";
  const std::string prompt = reference_dictionary ? "A:/Home>" : "T:/Home>";
  auto in_memory = [memory_limit](uint64_t addr, uint64_t size) {
    return addr && size <= memory_limit && addr <= memory_limit - size;
  };
  vm.ResetDeadline(150s);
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
        case '>': key("shift-dot"); break;
        case '[': key("bracket_left"); break;
        case ']': key("bracket_right"); break;
        case '{': key("shift-bracket_left"); break;
        case '}': key("shift-bracket_right"); break;
        case '/': key("slash"); break;
        case '.': key("dot"); break;
        case ',': key("comma"); break;
        case '=': key("equal"); break;
        case '+': key("shift-equal"); break;
        case '*': key("shift-8"); break;
        case '&': key("shift-7"); break;
        case ' ': key("spc"); break;
        case '-': key("minus"); break;
        case '_': key("shift-minus"); break;
        case '~': key("shift-grave_accent"); break;
        default: key(std::string(1, ch)); break;
        }
      }
    }
  };
  auto cmd = [&](std::string_view text) { type(text); key("ret"); };
  uint64_t base = 0;
  if (reference) {
    auto debug = dir / "debugcon.bin";
    const auto old_size = fs::exists(debug) ? fs::file_size(debug) : 0;
    std::this_thread::sleep_for(desktop == CDesktopTest::SpriteCode ? 25s : 12s);
    if (desktop == CDesktopTest::SpriteCode) {
      // The install prompt can open behind the other terminal.
      vm.Hmp("mouse_move -220 0");
      std::this_thread::sleep_for(150ms);
      vm.Hmp("mouse_button 1");
      std::this_thread::sleep_for(80ms);
      vm.Hmp("mouse_button 0");
    }
    key("n");
    std::this_thread::sleep_for(2s);
    key("n");
    std::this_thread::sleep_for(2s);
    cmd("I64 cgtext=gr.text_base;");
    cmd("I64 cgi;for(cgi=0;cgi<8;cgi++)OutU8(0xE9,cgtext.u8[cgi]);");
    for (unsigned i = 0; i < 100; i++) {
      if (fs::exists(debug) && fs::file_size(debug) >= old_size + 8) {
        const auto bytes = FileRead(debug);
        base = ReadLE(bytes, bytes.size() - 8, 8);
        break;
      }
      std::this_thread::sleep_for(50ms);
    }
    if (!in_memory(base, 19200))
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                 (dir / "reference-startup.ppm").string() + R"("}})");
  } else {
    std::smatch match;
    Check(std::regex_search(boot, match, std::regex(R"(text base (0x[0-9a-f]+))")),
          "Missing text base address");
    base = std::stoull(match[1].str(), nullptr, 16);
  }
  Check(in_memory(base, 19200), "Invalid character graphics text buffer");
  auto path = dir / "character-text.bin";
  using Cells = std::array<uint32_t, 80 * 60>;
  auto capture = [&] {
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(base) + R"(,"size":19200,"filename":")" +
               path.string() + R"("}})");
    const auto bytes = FileRead(path);
    Check(bytes.size() == 19200, "Incomplete character graphics text layer");
    Cells cells{};
    for (size_t i = 0; i < cells.size(); i++)
      cells[i] = ReadLE(bytes, i * 4, 4);
    return cells;
  };
  auto visible = [](const Cells &cells) {
    std::string result;
    for (size_t i = 0; i < cells.size(); i++) {
      unsigned char c = cells[i];
      result += c >= 32 && c < 127 ? char(c) : ' ';
      if (i % 80 == 79)
        result += '\n';
    }
    return result;
  };
  auto wait = [&](auto predicate, const char *message, unsigned attempts = 180) {
    Cells cells{};
    for (unsigned i = 0; i < attempts; i++) {
      cells = capture();
      if (predicate(cells))
        return cells;
      std::this_thread::sleep_for(30ms);
    }
    throw std::runtime_error(std::string(message) + "\n" + visible(cells));
  };
  auto wait_text = [&](std::string_view wanted) {
    return wait([&](const Cells &cells) {
      return visible(cells).find(wanted) != std::string::npos;
    }, "Missing character graphics terminal output");
  };
  auto enter_setup = [&](std::string_view line) {
    type(line);
    wait_text(line);
    key("ret");
  };
  auto snapshot = [&](const char *name) {
    fs::copy_file(path, dir / (std::string(name) + ".bin"),
                  fs::copy_options::overwrite_existing);
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               (dir / (std::string(name) + ".ppm")).string() + R"("}})");
  };
  auto training_input = [&] {
    const auto training = visible(wait_text("Training string"));
    Check(training.find("Training output 27") != std::string::npos,
          "InPrint did not format the training message");
    key("x");
    wait_text("Press the <f> key.");
    key("spc");
    key("f");
    key("g");
    Check(visible(wait_text("Training key")).find("fg") != std::string::npos,
          "InGetStr did not echo the requested characters");
    key("x");
    wait_text("Press the <F1> key");
    key("spc");
    key("f1");
    wait_text("Training choice");
    key("x");
    wait_text("Press <a>, <b> or <c>.");
    key("spc");
    key("b");
    wait_text("Training until key");
    key("right");
    wait_text("Training until char");
    key("d");
    wait_text("Training view");
    key("esc");
    wait_text("Training result FF");
  };
  auto file_editor = [&] {
    wait_text("EditorSave");
    key("end");
    key("q");
    wait_text("EditorSaveq");
    key("esc");
    wait_text("Editor canceled write test");
    wait_text("EditorSaveq");
    key("end");
    key("w");
    wait_text("EditorSaveqw");
    key("shift-esc");
    wait_text("Open editor help");
    key("spc");
    wait_text("Keyboard Ctrls");
    key("shift-esc");
    wait_text("Open editor help");
    key("shift-esc");
    wait_text("Not Text File");
    key("shift-esc");
    wait_text("File editor 1FF");
  };
  auto dictionary_keys = [&] {
    type("Albatros");
    wait_text("'0' Albatross");
    key("ctrl-shift-0");
    wait_text("A web-footed bird");
    snapshot("dictionary-definition");
    key("shift-esc");
    wait_text("'0' Albatross");
    key("ctrl-0");
    wait_text(prompt + "Albatross");
    snapshot("dictionary-completion");
    for (size_t i = 0; i < std::string_view("Albatross").size(); ++i)
      key("backspace");
    wait_text("AutoComplete is in StandBy");
    cmd(R"(Ed("DN:Albatross,1");0;)");
    wait_text("A web-footed bird");
    snapshot("dictionary-link");
    key("shift-esc");
  };
  auto addresses = [&](std::string_view marker,
                       std::array<uint64_t, 3> sizes = {8, 8, 8},
                       unsigned attempts = 180) {
    const std::regex pattern(std::string(marker) +
                             "([0-9A-Fa-f]+) ([0-9A-Fa-f]+) ([0-9A-Fa-f]+)");
    std::smatch match;
    std::string screen;
    wait([&](const Cells &cells) {
      screen = visible(cells);
      return std::regex_search(screen, match, pattern);
    }, "Missing graphics runtime addresses", attempts);
    std::array<uint64_t, 3> result{};
    for (size_t i = 0; i < result.size(); i++) {
      result[i] = std::stoull(match[i + 1].str(), nullptr, 16);
      Check(in_memory(result[i], sizes[i]), "Invalid graphics runtime address");
    }
    return result;
  };
  auto click_cell = [&](size_t index, const std::array<uint64_t, 3> &mouse) {
    const int64_t x = (index % 81) * 8 + 4, y = (index / 81) * 8 + 4;
    bool reached = false;
    for (unsigned i = 0; i < 90; i++) {
      const auto coords = ReadPhysical<2>(vm, mouse[0]);
      auto dx = x - int64_t(coords[0]), dy = y - int64_t(coords[1]);
      if (std::abs(dx) <= 1 && std::abs(dy) <= 1) {
        reached = true;
        break;
      }
      MouseMove(vm, std::clamp(dx, int64_t(-40), int64_t(40)) * 2,
                std::clamp(dy, int64_t(-40), int64_t(40)) * 2);
      std::this_thread::sleep_for(55ms);
    }
    Check(reached, "Mouse did not reach the DolDoc entry");
    std::this_thread::sleep_for(100ms);
    for (bool down : {true, false}) {
      MouseButton(vm, "left", down);
      unsigned i = 0;
      while (bool(ReadPhysical<1>(vm, mouse[1], 'b')[0]) != down && ++i < 100)
        std::this_thread::sleep_for(25ms);
      Check(i < 100, "Mouse button state did not change");
      std::this_thread::sleep_for(down ? 180ms : 400ms);
    }
  };
  auto pane_links = [&] {
    cmd(R"("ACM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
    const auto mouse = addresses("ACM ", {16, 1, 1});
    auto click = [&](std::string_view label) {
      click_cell(visible(wait_text(label)).find(label), mouse);
    };
    wait_text("AutoComplete is in StandBy");
    click("System Keys Quick Guide");
    wait_text("Keyboard Ctrls");
    snapshot("pane-help");
    vm.ResetDeadline(120s);
    click("Key Map");
    wait(
        [&](const Cells &cells) {
          return visible(cells).find("KeyMap Completed.") != std::string::npos;
        },
        "The Key Map macro did not finish", 2900);
    snapshot("pane-key-map");
    key("shift-esc");
    wait(
        [&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find("Keyboard Ctrls") != std::string::npos &&
                 screen.find("KeyMap Completed.") == std::string::npos;
        },
        "Closing Key Map did not return to HelpIndex");
    key("shift-esc");
    wait(
        [&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find("AutoComplete is in StandBy") !=
                     std::string::npos &&
                 screen.find("Keyboard Ctrls") == std::string::npos;
        },
        "Closing HelpIndex did not return to StandBy");
    std::cout
        << "The StandBy link opened HelpIndex and its Key Map macro ran\n";
  };
  wait_text("T:/Home>");
  if (stock != CStockStartup::None) {
    const auto prompt = visible(wait_text("Install onto hard drive (y or n)?"));
    Check(prompt.find("the live CD without installing.") != std::string::npos,
          "The live DVD option is missing");
    snapshot("install-prompt");
    key("n");
    wait_text("Take Tour(y or n)?");
    snapshot("take-tour");
    if (stock == CStockStartup::Decline) {
      key("n");
      const auto screen = visible(wait_text("Take Tour(y or n)? NO"));
      Check(screen.find("Install onto hard drive (y or n)? NO") != std::string::npos,
            "The install prompt did not accept No");
      wait_text("T:/Home>");
      snapshot("live-prompt");
      std::cout << "Declined installation and tour on the stock Once script\n";
      key("f1");
      wait_text("Keyboard Ctrls");
      snapshot("help-index");
      key("shift-f1");
      wait_text("Owner/President:");
      snapshot("about");
      key("shift-esc");
      wait_text("Keyboard Ctrls");
      key("shift-esc");
      wait_text("T:/Home>");
      cmd("WinMax;DocClear(,1);Seed(12345);TipOfDay;");
      wait_text("* Use <CTRL-ALT-f> to toggle between Std Font and Cyrillic Font.");
      snapshot("tip-of-day");
      std::cout << "Displayed the seeded tip from the original Tips.DD\n";
      cmd(R"(ExeFile2("::/InputTrainingProbe.HC");0;)");
      training_input();
      snapshot("training-input");
      std::cout << "Training result FF\n";
      cmd(R"(ExeFile2("::/FileEditorProbe.HC");0;)");
      file_editor();
      snapshot("file-editor");
      std::cout << "File editor 1FF\n";
    } else {
      key("y");
      const auto menu = visible(wait_text("Part 12: Test Suite"));
      Check(menu.find("TempleOS Tours") != std::string::npos &&
                menu.find("Part  1: The help system") != std::string::npos &&
                menu.find("Done") != std::string::npos,
            "The original tour menu is incomplete");
      snapshot("tour-menu");
      key("spc");
      wait_text("for the main help index.");
      key("x");
      wait_text("Press the <F1> key");
      key("spc");
      key("f1");
      wait_text("Keyboard Ctrls");
      wait_text("to abort and exit.");
      snapshot("tour-help-index");
      key("shift-esc");
      constexpr const char *mods[]{"ctrl", "ctrl-shift", "alt", "alt-shift",
                                    "ctrl-alt", "ctrl-alt-shift"};
      constexpr const char *names[]{"CTRL", "CTRL SHIFT", "ALT", "ALT SHIFT",
                                     "CTRL ALT", "CTRL ALT SHIFT"};
      for (size_t i = 0; i < std::size(mods); i++) {
        wait_text(std::string("hold the <") + names[i] + ">");
        if (i < 4) {
          vm.Hmp(std::string("sendkey ") + mods[i] + " 1400");
          std::this_thread::sleep_for(1575ms);
          continue;
        }
        KeyboardKey(vm, "ctrl", true);
        KeyboardKey(vm, "alt", true);
        if (i == 5)
          KeyboardKey(vm, "shift", true);
        const auto held_since = std::chrono::steady_clock::now();
        const auto description = i == 4 ? "CTRL ALT z         Cmd /Zoom In"
                                        : "CTRL ALT SHIFT z         Cmd /Zoom Out";
        wait([&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find(description) != std::string::npos &&
                 (i == 5 || screen.find("Cmd /Toggle Aux Font") != std::string::npos);
        }, "Missing held Ctrl-Alt command descriptions");
        snapshot(i == 4 ? "autocomplete-ctrl-alt" : "autocomplete-ctrl-alt-shift");
        std::this_thread::sleep_until(held_since + 2s);
        if (i == 5)
          KeyboardKey(vm, "shift", false);
        KeyboardKey(vm, "alt", false);
        KeyboardKey(vm, "ctrl", false);
        if (i == 4)
          wait_text("AutoComplete is in StandBy");
      }
      wait_text("TempleOS Tours");
      snapshot("first-tour-complete");
      key("shift-esc");
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        return screen.find("TempleOS Tours") == std::string::npos &&
               screen.find("Directory of T:/Home") != std::string::npos &&
               screen.find("T:/Home>") != std::string::npos;
      }, "The stock tour did not return to the home prompt");
      snapshot("tour-exit");
      cmd("AutoComplete(0);0;");
      wait([&](const Cells &cells) {
        return visible(cells).find("AutoComplete is in StandBy") == std::string::npos;
      }, "AutoComplete task stayed visible after shutdown");
      cmd("AutoComplete(1);0;");
      wait_text("AutoComplete is in StandBy");
      snapshot("autocomplete-restarted");
      std::cout << "AutoComplete displayed Ctrl-Alt descriptions and restarted\n";
      std::cout << "Completed the first tour chapter and returned to the prompt\n";
      cmd(R"(ACInit("::/ACIndex.TXT*");)");
      wait_text("ACIndex.TXT.Z");
      type("AcIndex");
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        return screen.find("Word:AcIndex") != std::string::npos &&
               screen.find("F01 AcIndexGamma") != std::string::npos &&
               screen.find("F02 AcIndexBeta") != std::string::npos &&
               screen.find("F03 AcIndexAlpha") != std::string::npos &&
               screen.find("acIndexWrong") == std::string::npos;
      }, "Missing frequency-ordered completion for the active prefix");
      snapshot("autocomplete-words");
      key("ctrl-f1");
      wait_text("T:/Home>AcIndexGamma");
      key("shift-esc");
      wait_text("AutoComplete is in StandBy");
      std::cout << "AutoComplete ranked and inserted a completion from compressed text\n";
      cmd("WinMax;");
      cmd(R"(ExeFile2("::/DictionaryProbe.HC");0;)");
      wait_text("Dictionary probe 3F");
      dictionary_keys();
      std::cout << "Dictionary probe 3F and keyboard actions passed\n";
      pane_links();
    }
    return;
  }
  if (!startup_output.empty()) {
    auto screen = visible(wait_text(startup_output));
    Check(screen.find(startup_output) == screen.rfind(startup_output),
          "Startup command ran in multiple terminals");
    snapshot("once-startup");
    std::cout << startup_output << '\n';
  }
  cmd("WinMax;AutoComplete(0);DocClear(,1);");
  if (desktop == CDesktopTest::RebootCall) {
    enter_setup("Reboot;");
    return;
  }
  if (desktop == CDesktopTest::RebootKey) {
    key("ctrl-alt-shift-delete");
    enter_setup(R"("Shifted Delete returned\n";)");
    wait_text("Shifted Delete returned ");
    key("ctrl-alt-delete");
    return;
  }
  if (desktop == CDesktopTest::RebootPrompt) {
    enter_setup(R"("Terminal returned\n";)");
    wait_text("Terminal returned ");
    snapshot("reboot-terminal");
    return;
  }
  if (desktop == CDesktopTest::UserTerminal) {
    enter_setup("CTask *ut;");
    enter_setup(R"("UTADDR %X %X %X\n",&sys_focus_task,&ut,Fs;)");
    const auto addr = addresses("UTADDR ");
    auto focus = [&] { return ReadPhysical<1>(vm, addr[0])[0]; };
    auto new_terminal = [&](uint64_t old) {
      uint64_t task = 0;
      constexpr uint32_t ready = TASKF_IDLE | TASKF_CMD_LINE_PMT;
      wait([&](const Cells &) {
        task = focus();
        return task != old && in_memory(task, sizeof(CTask)) &&
            (ReadPhysical<1>(vm, task + offsetof(CTask, task_flags), 'w')[0] &
             ready) == ready;
      }, "The new user task did not reach its command prompt");
      return task;
    };
    auto check_input = [&](uint64_t task) {
      std::ostringstream label;
      label << "UTFS " << std::uppercase << std::hex << task << ' ';
      enter_setup(R"("UTFS %X\n",Fs;)");
      wait_text(label.str());
    };

    enter_setup(R"hc(ut=User("\"Initial %%%%d %d\\n\",41;\n",7);)hc");
    const auto initial = new_terminal(addr[2]);
    wait([&](const Cells &) { return ReadPhysical<1>(vm, addr[1])[0] == initial; },
         "User did not return the new task pointer");
    wait_text("Initial 41 7 ");
    check_input(initial);

    enter_setup("User;");
    const auto plain = new_terminal(initial);
    check_input(plain);

    key("ctrl-alt-t");
    const auto hotkey = new_terminal(plain);
    check_input(hotkey);

    key("ctrl-alt-esc");
    const auto alias = new_terminal(hotkey);
    check_input(alias);

    enter_setup(R"hc(Adam("U0 UTShow(){LBts(&Fs->display_flags,0);WinToTop;}");)hc");
    enter_setup(R"hc(Adam("U0 UserStartUp(){DocTermNew;UTShow;\"UTHOOK\\n\";}");)hc");
    enter_setup("User;");
    const auto custom = new_terminal(alias);
    wait_text("UTHOOK ");
    check_input(custom);
    snapshot("user-terminal");
    std::cout << "User opened terminals with initial text, keyboard shortcuts, and the startup hook\n";
    return;
  }
  if (desktop == CDesktopTest::MouseGrid) {
    enter_setup("GridInit;ms_grid.x=11.5;ms_grid.y=13.5;");
    enter_setup("ms_grid.x_offset=3.25;ms_grid.y_offset=4.75;");
    enter_setup(R"("MGADDR %X %X %X\n",&ms.pos.x,&ms.lb,&ms_grid;)");
    const auto mouse = addresses("MGADDR ", {16, 1, 80});
    enter_setup(R"("MGHARD %X %X %X\n",&ms_hard.prescale.x,text.font,&ms.pos.x;)");
    const auto metrics = addresses("MGHARD ", {24, 2048, 16});
    const auto hard = metrics[0];
    auto grid = [&] { return ReadPhysical<10>(vm, mouse[2]); };
    const auto initial = grid();
    constexpr std::string_view coordinates = "Show Coordinates";
    auto open_grid = [&] {
      key("ctrl-alt-g");
      const auto menu = visible(wait_text(coordinates));
      Check(menu.find("Snap Grid") != std::string::npos &&
                menu.find("X Spacing:11.500") != std::string::npos &&
                menu.find("Z Speed") != std::string::npos,
            "The mouse grid form is missing fields");
    };
    auto check_box = [&](std::string_view label) {
      key("spc");
      wait_text("[X] " + std::string(label));
    };
    auto close_grid = [&](const char *chord) {
      key(chord);
      wait([&](const Cells &cells) {
        return visible(cells).find(coordinates) == std::string::npos;
      }, "The mouse grid form did not close");
    };
    open_grid();
    snapshot("mouse-grid-form");
    key("tab");
    check_box("Show Grid");
    close_grid("shift-esc");
    wait([&](const Cells &) { return grid() == initial; },
         "Cancel did not restore the mouse grid");

    open_grid();
    check_box("Snap Grid");
    key("tab");
    check_box("Show Grid");
    key("tab");
    check_box(coordinates);
    for (unsigned field = 0; field < 7; ++field)
      key("tab");
    key("right");
    key("2");
    wait_text("X Speed  : 2.000");
    const auto before = ReadPhysical<3>(vm, hard);
    close_grid("esc");
    wait([&](const Cells &) {
      const auto current = grid();
      return (current[0] & 0xFFFFFF) == 0x010101 &&
             current[7] == std::bit_cast<uint64_t>(2.0);
    }, "The mouse grid form did not retain its accepted settings");
    const auto scaled_x = uint64_t(int64_t(before[0]) / 2);
    wait([&](const Cells &) {
      return ReadPhysical<3>(vm, hard) ==
          std::array<uint64_t, 3>{scaled_x, before[1], before[2]};
    }, "Applying the new grid speed did not rescale the mouse");
    enter_setup("MsSet(119,121,0,0,0);");
    wait([&](const Cells &) {
      return ReadPhysical<2>(vm, mouse[0]) == std::array<uint64_t, 2>{118, 112};
    }, "The mouse did not snap to the fractional grid");
    constexpr std::string_view position = "(118,112)";
    std::array<uint64_t, position.size()> glyphs{};
    for (size_t i = 0; i < glyphs.size(); ++i)
      glyphs[i] = ReadPhysical<1>(vm, metrics[1] + uint8_t(position[i]) * 8)[0];
    wait([&](const Cells &) {
      snapshot("mouse-grid-overlay");
      const auto rgb = ReadVGA(dir / "mouse-grid-overlay.ppm");
      auto black = [&](size_t x, size_t y) {
        const auto *p = &rgb[(y * 640 + x) * 3];
        return !(p[0] || p[1] || p[2]);
      };
      if (!black(578, 440) || black(579, 440) ||
          !black(614, 274) || black(614, 275))
        return false;
      // Omit the grid lines that cross the coordinate text.
      constexpr std::array<size_t, 6> vertical{566, 578, 589, 601, 612, 624};
      for (size_t i = 0; i < glyphs.size(); ++i)
        for (size_t row = 0; row < 7; ++row)
          for (size_t col = 0; col < 8; ++col) {
            const auto x = 560 + i * 8 + col;
            if (std::find(vertical.begin(), vertical.end(), x) == vertical.end() &&
                black(x, 24 + row) != bool(glyphs[i] & (1ULL << (row * 8 + col))))
              return false;
          }
      return true;
    }, "The grid and coordinate text did not reach the expected VGA pixels");

    enter_setup("ms_grid.x_speed=2.0;ms_grid.y_speed=3.0;ms_grid.z_speed=4.0;");
    wait([&](const Cells &) {
      const auto current = grid();
      return current[7] == std::bit_cast<uint64_t>(2.0) &&
             current[8] == std::bit_cast<uint64_t>(3.0) &&
             current[9] == std::bit_cast<uint64_t>(4.0);
    }, "The mouse grid speed setup did not run");
    const auto old_motion = ReadPhysical<3>(vm, hard);
    key("ctrl-alt-shift-g");
    const auto eight = std::bit_cast<uint64_t>(8.0);
    const auto one = std::bit_cast<uint64_t>(1.0);
    const std::array<uint64_t, 9> defaults{eight, eight, eight, 0, 0, 0,
                                          one, one, one};
    wait([&](const Cells &) {
      const auto current = grid();
      return !(current[0] & 0xFFFFFF) &&
          std::equal(current.begin() + 1, current.end(), defaults.begin());
    }, "Ctrl-Alt-Shift-G did not restore the default grid");
    const std::array<uint64_t, 3> expected{
        old_motion[0] * 2, old_motion[1] * 3, old_motion[2] * 4};
    wait([&](const Cells &) { return ReadPhysical<3>(vm, hard) == expected; },
         "Reset did not preserve the mouse position across speed changes");
    snapshot("mouse-grid-reset");
    std::cout << "The mouse grid form applied and cancelled settings, rendered the grid and reset the mouse\n";
    return;
  }
  if (desktop == CDesktopTest::ExtendedASCII) {
    enter_setup("I64 ae[3];ae[0]=0;");
    enter_setup("U0 ExPick(I64 a,I64 m){if(a==0x9A){ae[0]=ae[0]+1;ae[ae[0]]=m;}}");
    enter_setup("U0 ExWait(){I64 a,b,m;while(ae[0]<2){m=GetMsg(&a,&b,12);ExPick(a,m);}}");
    enter_setup(R"("AEADDR %X %X %X\n",&ms.pos.x,&ms.lb,ae;)");
    const auto mouse = addresses("AEADDR ", {16, 1, 24});
    enter_setup(R"(ExWait;"ASCII events %d %d\n",ae[1],ae[2];)");
    key("ctrl-alt-a");
    wait_text("Sel Char and Press <ESC>");
    constexpr std::string_view anchor = "PQRSTUVWXYZ";
    const auto cells = wait_text(anchor);
    const auto offset = visible(cells).find(anchor);
    const auto x = offset % 81, y = offset / 81;
    Check(x + 16 <= 80 && y >= 5 && y + 10 < 60,
          "The character chooser grid is outside the screen");
    const auto top = y - 5;
    for (unsigned i = 0; i < 256; ++i) {
      const auto expected = i < CH_SHIFT_SPACE || i == 0x7F ? ' ' : i;
      Check(uint8_t(cells[(top + i / 16) * 80 + x + i % 16]) == expected,
            "The character chooser grid has the wrong character");
    }
    constexpr unsigned selected = 0x9A;
    const auto column = x + selected % 16, line = top + selected / 16;
    wait([&](const Cells &) {
      snapshot("extended-ascii-menu");
      const auto rgb = ReadVGA(dir / "extended-ascii-menu.ppm");
      for (unsigned dy = 0; dy < 8; ++dy)
        for (unsigned dx = 0; dx < 8; ++dx) {
          const auto *p = &rgb[((line * 8 + dy) * 640 + column * 8 + dx) * 3];
          if (p[0] == 0x57 && p[1] == 0x57 && p[2] == 0xFF)
            return true;
        }
      return false;
    }, "The extended ASCII glyphs did not reach the VGA frame");
    click_cell(line * 81 + column, mouse);
    if (visible(capture()).find("Sel Char and Press <ESC>") != std::string::npos)
      key("esc");
    wait_text("ASCII events 2 3 ");
    Check(ReadPhysical<3>(vm, mouse[2]) == std::array<uint64_t, 3>{2, 2, 3},
          "The character chooser did not post key down and up to the original task");
    snapshot("extended-ascii-delivery");
    std::cout << "Ctrl-Alt-A displayed all 256 cells and posted the selected 0x9A key\n";
    return;
  }
  if (desktop == CDesktopTest::KeyboardCallbacks) {
    enter_setup("I64 kc[4];CTask *kt[2];");
    enter_setup("kt[0]=0;kt[1]=0;");
    enter_setup("U0 KB(){kt[0]=Fs;kc[0]=GetRFlags;kc[1]=cnts.jiffies;}");
    enter_setup("U0 KE(){kc[2]=cnts.jiffies;kt[1]=Fs;}");
    enter_setup("U0 KQ(I64 s){kc[3]=s;KB;Sleep(220);KE;}");
    enter_setup(R"(CtrlAltCBSet('Q',&KQ,"Cmd /Q");)");
    enter_setup(R"("KCADDR %X %X %X\n",kc,kt,&sys_winmgr_task;)");
    const auto addr = addresses("KCADDR ", {32, 16, 8});
    const auto manager = ReadPhysical<1>(vm, addr[2])[0];
    Check(in_memory(manager, 1), "Invalid window manager task");
    key("ctrl-alt-q");
    std::array<uint64_t, 2> tasks{};
    for (unsigned attempt = 0; attempt < 180; ++attempt) {
      tasks = ReadPhysical<2>(vm, addr[1]);
      if (tasks[1])
        break;
      std::this_thread::sleep_for(30ms);
    }
    Check(tasks[0] == manager && tasks[1] == manager,
          "Keyboard callback did not run and resume in the window manager");
    const auto state = ReadPhysical<4>(vm, addr[0]);
    Check(state[0] & 0x200, "Keyboard callback ran with interrupts masked");
    Check(state[2] >= state[1] + 220, "Keyboard callback resumed before its sleep expired");
    Check(state[3], "Keyboard callback received no scan code");
    enter_setup(R"("Callback complete %d\n",kt[1]==sys_winmgr_task;)");
    wait_text("Callback complete 1 ");
    snapshot("keyboard-callback");
    std::cout << "Ctrl-Alt callback slept and resumed in the window manager\n";
    return;
  }
  if (desktop == CDesktopTest::TaskShortcuts) {
    enter_setup("CTask *kt[3];");
    enter_setup("U0 KSHold(U8*d){while(1) Sleep(90+(d==0));}");
    enter_setup(R"(kt[0]=Spawn(&KSHold,0,"Key A");)");
    enter_setup(R"(kt[1]=Spawn(&KSHold,0,"Key B");)");
    enter_setup(R"(kt[2]=Spawn(&KSHold,0,"Key C");)");
    enter_setup("kt[0]->win_inhibit=0;kt[1]->win_inhibit=1;");
    enter_setup("kt[2]->win_inhibit=0;");
    enter_setup(R"("KSADDR %X %X %X\n",&sys_focus_task,kt,&sys_winmgr_task;)");
    const auto addr = addresses("KSADDR ", {8, 24, 8});
    const auto tasks = ReadPhysical<3>(vm, addr[1]);
    const auto manager = ReadPhysical<1>(vm, addr[2])[0];
    auto field = [&](uint64_t task, size_t offset, char width = 'g') {
      Check(in_memory(task, sizeof(CTask)), "Invalid task address in scheduler");
      return ReadPhysical<1>(vm, task + offset, width)[0];
    };
    auto focus = [&] { return ReadPhysical<1>(vm, addr[0])[0]; };
    auto next_focus = [&](uint64_t start) {
      auto task = start;
      for (unsigned i = 0; i < 100; ++i) {
        task = field(task, offsetof(CTask, next_task));
        if (!(field(task, offsetof(CTask, win_inhibit), 'w') & WIF_SELF_FOCUS))
          return task;
        if (task == start)
          break;
      }
      throw std::runtime_error("No eligible task in scheduler list");
    };
    auto wait_task = [&](auto check, const char *error) {
      for (unsigned i = 0; i < 180; ++i) {
        if (check())
          return;
        std::this_thread::sleep_for(30ms);
      }
      capture();
      snapshot("task-shortcuts-timeout");
      throw std::runtime_error(error);
    };

    Check(field(tasks[0], offsetof(CTask, next_task)) == tasks[1] &&
          field(tasks[1], offsetof(CTask, next_task)) == tasks[2] &&
          (field(tasks[1], offsetof(CTask, win_inhibit), 'w') & WIF_SELF_FOCUS),
          "The probe tasks are in the wrong order");
    enter_setup("sys_focus_task=kt[0];");
    wait_task([&] { return focus() == tasks[0]; }, "Could not focus the first probe task");
    key("ctrl-alt-n");
    wait_task([&] { return focus() == tasks[2]; }, "Ctrl-Alt-N did not skip the self-focus task");
    Check(field(manager, offsetof(CTask, last_task)) == tasks[2],
          "Ctrl-Alt-N did not raise the selected task");
    capture();
    snapshot("task-shortcuts-focus");

    const auto after_kill = next_focus(tasks[2]);
    Check(after_kill != tasks[2], "The focused task has no eligible successor");
    key("ctrl-alt-x");
    wait_task([&] {
      return focus() == after_kill &&
          field(tasks[2], offsetof(CTask, task_signature), 'w') != TASK_SIGNATURE_VAL;
    }, "Ctrl-Alt-X did not refocus and end the selected task");
    Check(field(tasks[0], offsetof(CTask, task_signature), 'w') == TASK_SIGNATURE_VAL &&
          field(tasks[1], offsetof(CTask, task_signature), 'w') == TASK_SIGNATURE_VAL,
          "Ctrl-Alt-X ended another task");

    const auto after_tab = next_focus(after_kill);
    Check(after_tab != after_kill, "The test has no task to select with Ctrl-Alt-Tab");
    key("ctrl-alt-tab");
    wait_task([&] { return focus() == after_tab; }, "Ctrl-Alt-Tab did not advance focus");
    capture();
    snapshot("task-shortcuts-tab");
    std::cout << "Ctrl-Alt-N and Tab changed focus; Ctrl-Alt-X ended the focused task\n";
    return;
  }
  const bool unhandled = desktop == CDesktopTest::UnhandledException;
  const bool keyboard_shortcuts = desktop == CDesktopTest::KeyboardShortcuts;
  if (desktop == CDesktopTest::Debugger || unhandled || keyboard_shortcuts) {
    constexpr size_t cols = 80, rows = 60, font_size = 256 * 8;
    constexpr size_t raw_size = cols * rows * 8;
    auto debugger_setup = [&](std::string_view line) {
      if (unhandled || keyboard_shortcuts)
        enter_setup(line);
      else
        cmd(line);
    };
    debugger_setup("U8 dr;");
    debugger_setup(R"("DBGADDR %X %X %X\n",text.raw_scrn_image,text.font,&Fs->fault_num;)");
    const auto state = addresses("DBGADDR ", {raw_size, font_size, 8});
    auto fault_address = state[2];
    debugger_setup(R"("DBGSTATE %X %X %X\n",&text.raw_col,&Fs->rip,&dr;)");
    const auto saved = addresses("DBGSTATE ", {8, 8, 1});
    auto save_memory = [&](uint64_t addr, size_t size, const char *name) {
      auto dest = dir / name;
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(addr) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + dest.string() + R"("}})");
      auto bytes = FileRead(dest);
      Check(bytes.size() == size, "Incomplete raw debugger capture");
      return bytes;
    };
    auto font = save_memory(state[1], font_size, "debugger-font.bin");
    // RawPutChar reverses the bits of each font row before writing VRAM.
    for (auto &row : font) {
      auto bits = ((row & 0x55) << 1) | ((row & 0xAA) >> 1);
      bits = ((bits & 0x33) << 2) | ((bits & 0xCC) >> 2);
      row = uint8_t((bits << 4) | (bits >> 4));
    }
    auto match_text = [&](const Bytes &screen, std::string_view wanted,
                          size_t x, size_t y) {
      for (size_t i = 0; i < wanted.size(); ++i)
        for (size_t j = 0; j < 8; ++j)
          if (screen[(y * 8 + j) * cols + x + i] !=
              font[uint8_t(wanted[i]) * 8 + j])
            return false;
      return true;
    };
    auto has_text = [&](const Bytes &screen, std::string_view wanted) {
      for (size_t y = 0; y < rows; ++y)
        for (size_t x = 0; x + wanted.size() <= cols; ++x)
          if (match_text(screen, wanted, x, y))
            return true;
      return false;
    };
    auto wait_raw = [&](std::string_view text, int64_t fault) {
      for (unsigned attempt = 0; attempt < 260; ++attempt) {
        if (ReadPhysical<1>(vm, fault_address)[0] == uint64_t(fault)) {
          const auto cursor = ReadPhysical<1>(vm, saved[0])[0];
          const auto col = cursor % cols;
          if (col == prompt.size() || col == prompt.size() + 1) {
            const auto raw = save_memory(state[0], raw_size, "debugger-raw.bin");
            if (match_text(raw, prompt, 0, cursor / cols % rows) &&
                has_text(raw, text))
              return;
          }
        }
        std::this_thread::sleep_for(35ms);
      }
      snapshot("debugger-timeout");
      throw std::runtime_error("Missing debugger output: " + std::string(text));
    };
    auto wait_state = [&](uint8_t value, const char *error) {
      for (unsigned attempt = 0; attempt < 180; ++attempt) {
        if (ReadPhysical<1>(vm, saved[2], 'b')[0] == value)
          return;
        std::this_thread::sleep_for(30ms);
      }
      snapshot("debugger-state-timeout");
      throw std::runtime_error(error);
    };
    if (keyboard_shortcuts) {
      enter_setup("I64 kc=0;");
      enter_setup("U0 KQ(I64 s){kc=kc+1+(s==0);}");
      enter_setup(R"(CtrlAltCBSet('Q',&KQ,"Cmd /Q","Cmd /SQ",1);)");
      key("ctrl-alt-q");
      enter_setup(R"("IRQ chord %d\n",kc;)");
      wait_text("IRQ chord 1 ");
      key("ctrl-alt-shift-q");
      enter_setup(R"("Shift chord %d\n",kc;)");
      wait_text("Shift chord 3 ");

      enter_setup("Mute(0);");
      key("ctrl-alt-m");
      enter_setup(R"("Muted %d\n",IsMute;)");
      wait_text("Muted 1 ");
      key("ctrl-alt-m");
      enter_setup(R"("Unmuted %d\n",IsMute;)");
      wait_text("Unmuted 0 ");

      enter_setup("U8 *kv=&sys_semas[SEMA_FLUSH_VGA_IMAGE].val;");
      enter_setup("U0 KCV(){LBtr(kv,0);dr=1;while(Bt(kv,0)==0){}dr=2;}");
      enter_setup("KCV;");
      wait_state(1, "The VGA test did not enter its busy loop");
      key("ctrl-alt-v");
      wait_state(2, "Ctrl-Alt-V did not request a VGA flush from the IRQ");

      enter_setup("U0 KCD(){dr=3;while(dr==3){}dr=5;}");
      enter_setup(R"("KBDFUN %X %X %X\n",&KCD,&Fs->rip,&dr;)");
      const auto code = addresses("KBDFUN ");
      enter_setup("KCD;");
      wait_state(3, "The debugger test did not enter its busy loop");
      key("ctrl-alt-d");
      wait_raw("Fault:0x03", 3);
      const auto rip = ReadPhysical<1>(vm, saved[1])[0];
      Check(rip >= code[0] && rip - code[0] < 256,
            "The debugger did not stop inside the interrupted HolyC function");
      snapshot("keyboard-debugger");
      cmd("dr=4;G2;");
      wait_state(5, "The interrupted HolyC function did not resume");
      std::cout << "Ctrl-Alt-M toggled mute, V requested a VGA flush, and D interrupted HolyC\n";
      return;
    }
    if (unhandled) {
      enter_setup("CTask *dt;");
      enter_setup(R"(Bool ExRaw(Bool r){return IsRaw==r&&IsDbgMode==0;})");
      enter_setup(R"(U0 Ex2(){Bool r=IsRaw;throw('Uncaught',1);dr=2*ExRaw(r);})");
      enter_setup(R"(U0 Ex(U8*d){dt=Fs;if(d) Yield;Ex2;})");
      enter_setup(R"("DBGTASK %X %X %X\n",Fs,&dt,&Fs->fault_num;)");
      const auto task = addresses("DBGTASK ");
      const auto fault_offset = task[2] - task[0];
      Check(fault_offset < 4096, "Invalid offset to the task fault number");
      enter_setup("Spawn(&Ex);");
      uint64_t child = 0;
      for (unsigned attempt = 0; attempt < 180; ++attempt) {
        child = ReadPhysical<1>(vm, task[1])[0];
        if (child)
          break;
        std::this_thread::sleep_for(30ms);
      }
      if (!in_memory(child, fault_offset + 8)) {
        const auto screen = visible(capture());
        snapshot("exception-task-timeout");
        save_memory(state[0], raw_size, "exception-task-raw.bin");
        throw std::runtime_error("The exception task did not start\n" +
                                 vm.Hmp("info registers") + "\n" + screen);
      }
      fault_address = child + fault_offset;
      wait_raw("Except:Uncaught:", 0x32);
      wait_raw("!!! Unhandled Exception !!!", 0x32);
      snapshot("exception-debugger");
      cmd("G;");
      wait_state(2, "The HolyC task did not continue after throw");
      snapshot("exception-resumed");
      std::cout << "Unhandled HolyC exception entered the debugger and resumed\n";
      return;
    }
    cmd(R"(U0 DbgProbe() {Silent;Dbg("Debugger context",7);)"
        R"(dr=IsSilent && IsDbgMode==0 && IsRaw==0;Silent(0);})");
    cmd("DbgProbe;");
    wait_raw("TempleOS Debugger", 0x32);
    wait_raw("!!! Debugger context0000000000000007 !!!", 0x32);
    snapshot("debugger-entry");
    cmd("Help;");
    wait_raw("//Resume execution.", 0x32);
    snapshot("debugger-help");
    cmd("G;");
    wait_state(1, "Debugger did not restore the console state");

    cmd("U0 DbgProbeLeaf() {dr=dr+2;}");
    cmd("B(&DbgProbeLeaf);DbgProbeLeaf;dr=dr+4*(B2==0);");
    wait_raw("Fault:0x03", 3);
    const auto break_rip = ReadPhysical<1>(vm, saved[1])[0];
    Check(in_memory(break_rip, 15), "Invalid saved breakpoint address");
    snapshot("debugger-breakpoint");
    cmd(R"(_RAX=0x12345678;"DBGREG %d\n",_RAX==0x12345678 && _RIP==&DbgProbeLeaf;)");
    wait_raw("DBGREG 1", 3);
    cmd("G;");
    wait_raw("Do one of the following, first:", 3);
    cmd("S;");
    wait_raw("Fault:0x01", 1);
    const auto step_rip = ReadPhysical<1>(vm, saved[1])[0];
    Check(step_rip > break_rip && step_rip - break_rip <= 15,
          "Single step did not advance the saved instruction pointer");

    std::this_thread::sleep_for(650ms);
    wait_raw("Fault:0x01", 1);
    snapshot("debugger-step");
    cmd("G2;");
    wait_state(7, "Debugger did not resume the function and clear its breakpoints");
    snapshot("debugger-resumed");
    std::cout << "Debugger entry, breakpoint, single-step and resume passed\n";
    return;
  }
  const bool forward_warning = desktop == CDesktopTest::CompilerForwardWarning;
  const bool header_warning = desktop == CDesktopTest::CompilerHeaderWarning;
  const bool compiler_warning = desktop == CDesktopTest::CompilerWarning ||
                                forward_warning || header_warning;
  const bool compiler_probe = desktop == CDesktopTest::CompilerDiagnostic ||
                              desktop == CDesktopTest::CompilerCmpDiagnostic ||
                              compiler_warning;
  const bool extern_import = desktop == CDesktopTest::ExternImportOption ||
                             desktop == CDesktopTest::ExternImportOptionJIT;
  if (desktop == CDesktopTest::MenuDiagnostic || compiler_probe ||
      desktop == CDesktopTest::AOTDataHeapInvalid ||
      desktop == CDesktopTest::ExternImportOptionJIT)
    cmd("I64 dsz;U8 *dout;");
  auto wait_compiler_exception = [&](std::string_view dir_prompt) {
    return wait([&](const Cells &cells) {
      const auto screen = visible(cells);
      const auto exception = screen.find("Except:Compiler");
      return exception != std::string::npos &&
             screen.find(dir_prompt, exception) != std::string::npos;
    }, "The terminal did not return after its Compiler exception");
  };
  auto save_diagnostic = [&](const char *filename) {
    cmd("dout=DocSave(DocPut,&dsz);");
    cmd(R"("DGP %X %X %X\n",dout,&dsz,&dout;)");
    const auto fields = addresses("DGP ", {1, 8, 8});
    const auto size = ReadPhysical<1>(vm, fields[1])[0];
    Check(size && in_memory(fields[0], size), "Invalid diagnostic document size");
    const auto output = dir / filename;
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(size) +
               R"(,"filename":")" + output.string() + R"("}})");
    cmd("Free(dout);");
    return ReadText(output);
  };
  if (compiler_probe ||
      (!reference && (extern_import || desktop == CDesktopTest::AOTDataHeap ||
                      desktop == CDesktopTest::AOTDataHeapInvalid))) {
    cmd("CBlkDev *db=BlkDevNextFreeSlot('A',BDT_RAM);");
    cmd("db->max_blk=131071;");
    cmd(R"("DB %X\n",BlkDevAdd(db,I64_MIN,FALSE,TRUE);)");
    wait_text("DB 1");
    cmd(R"(Cd("A:/");)");
    wait_text("A:/>");
  }
  if (desktop == CDesktopTest::CompilerCmpDiagnostic) {
    cmd(R"(U8 *ci="public I64i CmpStaleExport;\nCmpStaleExport=UnboundCmpName;\n";)");
    cmd(R"(FileWrite("Partial.HC",ci,StrLen(ci));)");
    cmd(R"("DI %X\n",Cmp("Partial.HC",,"Bad.BIN");)");
    wait_text("DI 2");
    const auto rejected = save_diagnostic("compiler-partial.bin");
    Check(rejected.find(R"(Invalid lval at "UnboundCmpName")") != std::string::npos &&
              rejected.find("FL:A:/Partial.HC,2") != std::string::npos &&
              rejected.find("Errs:2 Warns:0 Code:0 Size:0") != std::string::npos,
          "Failed partial Cmp reported the wrong error, source, or output size");
    std::cout << "HolyC Cmp reported the late error without publishing output\n";
    return;
  }
  if (desktop == CDesktopTest::CompilerDiagnostic) {
    cmd("NoSuchParserName; // undefined statement");
    wait_compiler_exception("A:/>");
    const auto prompt_doc = save_diagnostic("compiler-prompt.bin");
    Check(prompt_doc.find(R"(Undefined identifier at ";")") != std::string::npos,
          "Missing undefined identifier diagnostic or lookahead token");
    cmd("DocClear(,1);");
    cmd(R"(U8 *bad="I64 Broke(){return 4+; } // bad expression\n";)");
    cmd(R"("DW %X\n",FileWrite("Bad.HC",bad,StrLen(bad));)");
    wait_text("DW ");
    cmd(R"("DF %X\n",ExeFile("Bad.HC");)");
    wait_text("DF 0");
    cmd(R"(ExeFile2("Bad.HC");)");
    wait_compiler_exception("A:/>");
    cmd(R"(U8 *bo="4+; // bad AOT expression\n";)");
    cmd(R"(FileWrite("BadAot.PRJ",bo,StrLen(bo));)");
    cmd(R"("DA %X\n",Cmp("BadAot.PRJ",,"Bad.BIN");)");
    wait_text("DA 2");
    cmd(R"("DR %X %X\n",FileFind("Bad.BIN")==0,6*7;)");
    wait_text("DR 1 2A");
    const auto doc = save_diagnostic("compiler-file.bin");
    size_t next = 0;
    auto report = [&](std::string_view diagnostic, std::string_view link,
                      std::string_view line) {
      const auto message = doc.find(diagnostic, next);
      const auto file = doc.find(link, message);
      const auto source = doc.find(line, file);
      Check(message != std::string::npos && file != std::string::npos &&
                source != std::string::npos && file < doc.find('\n', message) &&
                source < doc.find('\n', file),
            "Missing compiler diagnostic token, link, or source line");
      next = source + 1;
    };
    constexpr std::string_view missing = R"(Missing expression at ";")";
    constexpr std::string_view parse = R"(Compiler Parse Error at ";")";
    constexpr std::string_view jit = "FL:A:/Bad.HC,1",
                               jit_line = "I64 Broke(){return 4+; } // bad expression";
    for (unsigned i = 0; i < 2; i++) {
      report(missing, jit, jit_line);
      report(parse, jit, jit_line);
    }
    constexpr std::string_view aot = "FL:A:/BadAot.PRJ,1",
                               aot_line = "4+; // bad AOT expression";
    report(missing, aot, aot_line);
    report(parse, aot, aot_line);
    report(R"(";" $LK,)", aot, aot_line);
    std::cout << "HolyC diagnostics matched the prompt, ExeFile, ExeFile2 and Cmp paths\n";
    return;
  }
  if (desktop == CDesktopTest::MenuDiagnostic) {
    cmd("CBlkDev *mdb=BlkDevNextFreeSlot('A',BDT_RAM);");
    cmd("mdb->max_blk=131071;");
    cmd(R"("MB %X\n",BlkDevAdd(mdb,I64_MIN,FALSE,TRUE);)");
    wait_text("MB 1");
    cmd(R"(Cd("A:/");)");
    wait_text("A:/>");
    cmd(R"(U8 *bad="Root {\nLeaf(1)\n} // End of menu\n";)");
    cmd(R"("MW %X\n",FileWrite("BadMenu.HC",bad,StrLen(bad));)");
    wait_text("MW ");
    cmd(R"(CMenu *oldm=MenuPush("Root {Leaf(1);}");)");
    cmd(R"hc(if(oldm)"MS %X\n",1;)hc");
    wait_text("MS 1");
    cmd(R"(MenuFilePush("BadMenu.HC");)");
    wait_compiler_exception("A:/>");
    cmd(R"("Menu intact %X\n",Fs->cur_menu==oldm;)");
    const auto terminal = visible(wait_text("Menu intact 1"));
    std::ofstream(dir / "menu-diagnostic-terminal.txt") << terminal;
    snapshot("menu-diagnostic");
    Check(terminal.find(R"(Missing ';' at"}")") != std::string::npos &&
              terminal.find("Except:Compiler") != std::string::npos,
          "Missing menu parser token or exception");
    const auto doc = save_diagnostic("menu-diagnostic-document.bin");
    const auto link = doc.find("FL:A:/BadMenu.HC,3");
    Check(link != std::string::npos &&
              doc.find("} // End of menu", link) != std::string::npos,
          "Missing menu parser source link or source line");
    cmd("MenuPop;");
    std::cout << "Malformed menu reported its source and preserved the menu stack\n";
    return;
  }
  if (desktop == CDesktopTest::DictionaryGenerator ||
      desktop == CDesktopTest::DictionaryGeneratorHolyC) {
    vm.ResetDeadline(1200s);
    const bool holyc = reference || desktop == CDesktopTest::DictionaryGeneratorHolyC;
    cmd("CBlkDev *genbd=BlkDevNextFreeSlot('A',BDT_RAM);");
    auto wait_number = [&](std::string_view prefix, unsigned attempts) {
      const std::regex number("(^|\n) {0,4}" + std::string(prefix) +
                              " [1-9A-Fa-f][0-9A-Fa-f]*\\b");
      return wait([&](const Cells &cells) {
        return std::regex_search(visible(cells), number);
      }, "Missing dictionary generator transfer result", attempts);
    };
    cmd("genbd->max_blk=262143;");
    cmd(R"("GB %X\n",BlkDevAdd(genbd,I64_MIN,FALSE,TRUE);)");
    try {
      wait_number("GB", 1200);
      cmd(R"(Cd("A:/");)");
      wait_text("A:/>");
    } catch (...) {
      snapshot("ram-disk-terminal");
      throw;
    }
    if (reference) {
      cmd(R"("GM %X\n",ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);)");
      wait_number("GM", 1200);
    }
    cmd(R"(DirMk("Adam");DirMk("Adam/AutoComplete");)");
    cmd(R"(Cd("Adam/AutoComplete");)");
    wait_text("A:/Adam/AutoComplete>");
    cmd("I64 gn;U8 *gp;");
    cmd(R"(gp=FileRead("C:/DICTIONARY.DD",&gn);"GR %X\n",gn;)");
    wait_number("GR", 6000);
    cmd(R"("GW %X\n",FileWrite("DICTIONARY.DD",gp,gn);)");
    wait_number("GW", 6000);
    cmd("Free(gp);");
    if (holyc)
      cmd(R"(Copy("C:/ACDictGen.HC","ACDictGen.HC");)");
    cmd(holyc ? R"(ExeFile2("ACDictGen.HC");"DGG return %X\n",1;)"
              : R"(ACDictGen;"DGG return %X\n",1;)");
    const auto done = wait([&](const Cells &cells) {
      const auto screen = visible(cells);
      return screen.find("DGG return 1") != std::string::npos ||
             screen.find("Except:Compiler") != std::string::npos;
    }, "The dictionary generator did not finish", 28000);
    const auto terminal = visible(done);
    std::ofstream(dir / "generator-terminal.txt") << terminal;
    if (terminal.find("Word File Size:") == std::string::npos ||
        terminal.find("Word Count") == std::string::npos)
      throw std::runtime_error(
          "The dictionary generator returned without writing the files\n" + terminal);
    snapshot("dictionary-generator");
    struct CGeneratedFile {
      const char *name, *evidence, *marker;
    };
    constexpr CGeneratedFile files[]{
        {"DICTIONARY2.DD", "DICTIONARY2.DD", "GPP "},
        {"ACDefs.DATA", "ACDefs.DATA", "GDF "},
        {"ACWords.DATA.Z", "ACWords.DATA", "GWD "}};
    for (const auto &file : files) {
      cmd(std::string(R"(gp=FileRead(")") + file.name + R"(",&gn);")" +
          file.marker + R"(read %X\n",gn;)");
      wait_number(std::string(file.marker) + "read", 6000);
      cmd(std::string("\"") + file.marker + R"(%X %X %X\n",gp,&gn,&gp;)");
      const auto fields = addresses(file.marker, {1, 8, 8}, 6000);
      const auto size = ReadPhysical<1>(vm, fields[1])[0];
      Check(size && in_memory(fields[0], size), "Invalid generated dictionary file size");
      const auto output = dir / file.evidence;
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(fields[0]) + R"(,"size":)" +
                 std::to_string(size) + R"(,"filename":")" + output.string() + R"("}})");
      Check(fs::file_size(output) == size, "Incomplete generated dictionary file capture");
      cmd("Free(gp);");
      std::cout << file.evidence << " has " << size << " bytes\n";
    }
    return;
  }
  if (desktop == CDesktopTest::DictionaryInstall ||
      desktop == CDesktopTest::DictionaryWriteFailure) {
    const auto expected = FileRead("Adam/AutoComplete/ACDefs.DATA");
    const auto blocks = (expected.size() + 511) / 512;
    vm.ResetDeadline(420s);
    if (reference)
      cmd("ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);");
    cmd("Let2Drv('C',0)->drv_let;");
    wait_text("=67");
    cmd("Let2Drv('C',0)->bd->flags&=~BDF_READ_ONLY;");
    cmd(R"(Cd("C:/");)");
    wait_text("C:/>");
    if (reference)
      cmd(R"(blkdev.home_dir=AStrNew("C:/");)");
    cmd(R"(U8 *dcz="/Adam/AutoComplete/ACDefs.DATA.Z";)");
    cmd(R"hc(if(FileFind(dcz))"DIC staged %X\n",1;)hc");
    wait_text("DIC staged 1");
    cmd(R"("ACP %X %X %X\n",&progress1,&progress1_max,progress1_desc;)");
    const auto progress = addresses("ACP ", {8, 8, 48});
    Check(progress[1] == progress[0] + 8,
          "The dictionary progress fields are not adjacent");
    constexpr char desc[] = "Uncompressing Dictionary";
    bool named = false, rendered = false;
    uint64_t written = 0, observed_max = 0;
    type(R"(ACInit;"DIC ready %X\n",acd.num_words;)");
    vm.Hmp("sendkey ret 35");
    const std::regex ready_count(R"((^|\n) {0,4}DIC ready [0-9a-fA-F]+\b)");
    const auto ready = wait(
        [&](const Cells &cells) {
          const auto counters = ReadPhysical<2>(vm, progress[0]);
          const auto val = counters[0], max = counters[1];
          observed_max = std::max(observed_max, max);
          if (max == blocks) {
            written = std::max(written, val);
            if (!named) {
              const auto label =
                  ReadPhysical<sizeof(desc)>(vm, progress[2], 'b');
              named = std::equal(label.begin(), label.end(), desc);
            }
            if (named && val >= blocks / 10 && !rendered) {
              snapshot("dictionary-install-progress");
              const auto rgb = ReadVGA(dir / "dictionary-install-progress.ppm");
              const auto *pixel = &rgb[(172 * 640 + 105) * 3];
              rendered = pixel[1] > 200 && pixel[0] < 150 && pixel[2] < 150;
            }
          }
          return std::regex_search(visible(cells), ready_count);
        },
        "The writable dictionary did not finish initialization", 10000);
    const bool write_failure = desktop == CDesktopTest::DictionaryWriteFailure;
    if (!write_failure &&
        visible(ready).find("DIC ready 1743D") == std::string::npos)
      throw std::runtime_error(
          "The installed dictionary did not load 95,293 words\n" +
          visible(ready));
    if (!named || !written || !rendered)
      throw std::runtime_error(
          "Did not observe the dictionary write progress (maximum " +
          std::to_string(observed_max) + ", value " + std::to_string(written) +
          ")");
    wait(
        [&](const Cells &) {
          return !ReadPhysical<1>(vm, progress[0])[0] &&
                 !ReadPhysical<1>(vm, progress[1])[0] &&
                 !ReadPhysical<1>(vm, progress[2], 'b')[0];
        },
        "The dictionary progress bar did not clear");
    if (write_failure) {
      cmd("AutoComplete(0);WinMax;");
      cmd(R"hc(U8 *du="/Adam/AutoComplete/ACDefs.DATA";)hc");
      cmd(R"hc("DIC kept %X %X\n",FileFind(dcz)>0,FileFind(du)==0;)hc");
      wait_text("DIC kept 1 1");
      return;
    }
    cmd("AutoComplete(0);WinMax;");
    cmd(R"hc(if(FileFind(dcz)==0)"DIC removed %X\n",1;)hc");
    wait_text("DIC removed 1");
    cmd(R"(I64 dsz;U8 *dict=FileRead("/Adam/AutoComplete/ACDefs.DATA",&dsz);"DIB %X %X %X\n",dict,&dsz,&progress1;)");
    const auto data = addresses("DIB ", {expected.size(), 8, 8}, 2200);
    Check(ReadPhysical<1>(vm, data[1])[0] == expected.size(),
          "The expanded definitions size differs");
    auto installed = dir / "installed-definitions.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(data[0]) + R"(,"size":)" +
               std::to_string(expected.size()) + R"(,"filename":")" +
               installed.string() + R"("}})");
    Check(FileRead(installed) == expected,
          "The expanded definitions bytes differ");
    std::cout
        << "Dictionary progress reached " << written << " of " << blocks
        << " blocks and cleared. Expanded definitions and word count matched\n";
    return;
  }
  if (desktop == CDesktopTest::Progress) {
    cmd(R"("PGM %X %X %X\n",&progress1,&sys_progresses[0].val,&progress1_max;)");
    const auto progress = addresses("PGM ");
    Check(progress[0] == progress[1] && progress[2] - progress[0] == 8,
          "Progress fields do not alias the CProgress record");
    cmd(R"(ExeFile2("::/Demo/Progress.HC");)");
    const char *phases[]{
        "With description.", "With description and elapsed time.",
        "With description, elapsed time and registry total time.",
        "No description."};
    const auto render = dir / "progress-current.ppm";
    for (size_t i = 0; i < std::size(phases); i++) {
      wait_text(phases[i]);
      Check(ReadPhysical<2>(vm, progress[0]) == std::array<uint64_t, 2>{},
            "The earlier progress bar did not reset");
      key("spc");
      bool filled = false;
      for (unsigned attempt = 0; attempt < 60; attempt++) {
        vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                   render.string() + R"("}})");
        const auto rgb = ReadVGA(render);
        auto green = [&](int x) {
          const auto *pixel = &rgb[(172 * 640 + x) * 3];
          return pixel[1] > 200 && pixel[0] < 150 && pixel[2] < 150;
        };
        if (green(105) && !green(520)) {
          filled = true;
          break;
        }
        std::this_thread::sleep_for(45ms);
      }
      Check(filled, "The Progress demo bar did not partially fill");
      fs::copy_file(render,
                    dir / ("progress-" + std::to_string(i + 1) + ".ppm"),
                    fs::copy_options::overwrite_existing);
      wait(
          [&](const Cells &) {
            return ReadPhysical<2>(vm, progress[0]) ==
                   std::array<uint64_t, 2>{};
          },
          "The Progress demo did not clear the bar", 330);
    }
    wait_text("Watch the progress on the wallpaper.");
    vm.ResetDeadline(300s);
    key("spc");
    uint64_t val = 0;
    wait(
        [&](const Cells &) {
          val = ReadPhysical<1>(vm, progress[0])[0];
          return val > 0 && val < 12000000;
        },
        "The Progress demo assembly loop did not update the shared counter");
    const auto first = val;
    for (unsigned i = 0; val && i < 1800; i++) {
      std::this_thread::sleep_for(150ms);
      val = ReadPhysical<1>(vm, progress[0])[0];
    }
    if (val)
      throw std::runtime_error(
          "The Progress demo assembly loop did not clear the counter (" +
          std::to_string(first) + " to " + std::to_string(val) + ")");
    std::cout << "Progress.HC drew and reset its four display phases and ran its assembly loop\n";
    return;
  }
  if (reference_dictionary) {
    cmd("CBlkDev *dictbd=BlkDevNextFreeSlot('A',BDT_RAM);");
    cmd("dictbd->max_blk=131071;BlkDevAdd(dictbd,I64_MIN,FALSE,TRUE);");
    cmd(R"(Cd("A:/");DirMk("Adam");DirMk("Adam/AutoComplete");DirMk("Home");)");
    cmd(R"(Copy("::/Adam/AutoComplete/ACDefs.DATA.Z","/Adam/AutoComplete/ACDefs.DATA");)");
    cmd(R"(Cd("/Home");)");
    wait([&](const Cells &cells) {
      return visible(cells).find(prompt) != std::string::npos;
    }, "The reference dictionary did not finish copying to the RAM drive", 2500);
    cmd(R"(blkdev.home_dir=AStrNew("A:/Home");)");
  }
  if (music_demo) {
    vm.ResetDeadline(180s);
    cmd("I64 mu1=&scrncast.snd_head,mu2=&scrncast.ona;");
    cmd("I64 mu3=&music.play_note_num;");
    cmd(R"("Sound MU %X %X %X\n",mu1,mu2,mu3;)");
    auto [head, ona, note_num] = addresses("MU ", {24, 1, 8});
    cmd("ScrnCast(1,1);DocClear(,1);");
    cmd(R"(ExeFile("::/Demo/Snd/OhGreat.HC");)");
    wait([&](const Cells &cells) {
      return visible(cells).find("is a god of love.") != std::string::npos;
    }, "OhGreat did not play its first line", 600);
    snapshot("music-playing");
    // The original checks ScanChar between complete verses, not each note.
    key("x");
    wait([&](const Cells &cells) {
      auto screen = visible(cells);
      return std::regex_search(screen, std::regex(":/Home> *\\n")) &&
             screen.find("world isn't always nice.") != std::string::npos;
    }, "OhGreat did not finish the song after a real key", 2400);
    Check(ReadPhysical<1>(vm, ona, 'b')[0] == 0,
          "OhGreat left the speaker playing");
    Check(ReadPhysical<1>(vm, note_num)[0] == 4,
          "OhGreat did not finish its last phrase");
    auto node = ReadPhysical<1>(vm, head)[0];
    auto previous = head;
    auto last_time = ReadPhysical<1>(vm, head + 16)[0];
    Bytes notes;
    std::set<uint64_t> visited;
    while (node != head) {
      Check(in_memory(node, 25) && visited.insert(node).second &&
                notes.size() < 512, "Invalid recorded song queue");
      auto entry = ReadPhysical<3>(vm, node);
      Check(entry[1] == previous && entry[2] >= last_time,
            "Broken song queue or timestamps");
      notes.push_back(ReadPhysical<1>(vm, node + 24, 'b')[0]);
      previous = node;
      last_time = entry[2];
      node = entry[0];
    }
    Check(ReadPhysical<1>(vm, head + 8)[0] == previous && !notes.empty(),
          "OhGreat did not record a complete sound queue");
    // One complete verse captured from the pinned TempleOS guest.
    constexpr uint8_t tones[]{
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      74, 75, 77, 75, 77, 75, 74, 70, 68, 67, 68, 70,
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      74, 75, 77, 75, 77, 75, 74, 70, 68, 67, 68, 70,
    };
    Bytes expected{0, 0};
    for (auto tone : tones) {
      expected.push_back(tone);
      expected.push_back(0);
    }
    expected.push_back(0);
    Check(notes == expected, "OhGreat note events differ from the reference");
    std::cout << "OhGreat events " << notes.size() << ':';
    for (auto note : notes) std::cout << ' ' << unsigned(note);
    std::cout << '\n';
    std::ofstream out(dir / "music-notes.bin", std::ios::binary);
    out.write(reinterpret_cast<const char *>(notes.data()), notes.size());
    out.close();
    snapshot("music-exit");
    cmd("ScrnCast(0,1);");
    cmd(R"("Done Music exit %d\n",7*9;)");
    wait_text("Music exit 63");
    return;
  }
  if (blot) {
    cmd(R"("BL %X %X %X\n",gr.dc->body,&Fs->pix_left,&Fs->pix_top;)");
    auto [pixels, left, top] = addresses("BL ", {640 * 480, 8, 8});
    cmd("DocClear(,1);DCFill;MsSet(620,460);");
    cmd(R"(ExeFile("::/Demo/Graphics/Blot.HC");)");
    wait_text("PRESS A KEY");
    auto bitmap = [&](std::string name) {
      auto file = dir / (name + ".raw");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(pixels) + R"(,"size":307200,"filename":")" +
                 file.string() + R"("}})");
      auto bytes = FileRead(file);
      Check(bytes.size() == 640 * 480, "Incomplete blot drawing");
      return bytes;
    };
    auto drawn = bitmap("blot-drawn");
    std::array<uint64_t, 256> colors{};
    uint64_t hash = 0xcbf29ce484222325ULL;
    for (auto pixel : drawn) {
      colors[pixel]++;
      hash = (hash ^ pixel) * 0x100000001b3ULL;
    }
    std::cout << "Blot " << std::hex << hash << std::dec << " origin "
              << ReadPhysical<1>(vm, left)[0] << ' ' << ReadPhysical<1>(vm, top)[0]
              << " colors " << colors[4] << ' ' << colors[1] << ' ' << colors[14]
              << ' ' << colors[255] << '\n';
    Check(colors[4] && colors[1] && colors[14], "Blot did not draw all three colors");
    Check(hash == 0xed339cb81a835d9dULL && colors[4] == 17188 &&
              colors[1] == 3556 && colors[14] == 1600 && colors[255] == 284856,
          "Blot drawing differs from the pinned reference");
    snapshot("blot-drawn");
    key("spc");
    wait([&](const Cells &) {
      auto data = bitmap("blot-cleared");
      return std::all_of(data.begin(), data.end(), [](uint8_t c) { return c == 255; });
    }, "Blot did not clear graphics on exit");
    wait_text("T:/Home>");
    cmd("3*21;");
    wait_text("=63");
    snapshot("blot-exit");
    return;
  }
  if (screen_capture) {
    cmd("CBlkDev *scbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    cmd("scbd->max_blk=4095;BlkDevAdd(scbd,,0,1);HomeSet(\"B:/\");");
    cmd("Let2Drv('B',0)->drv_let;");
    wait_text("=66");
    cmd("CTask *sct=gr.dc->win_task;");
    cmd(R"("SC %X %X %X\n",gr.dc->body,&sct->pix_left,&sct->pix_top;)");
    auto [pixels, left, top] = addresses("SC ", {640 * 480, 8, 8});
    cmd("DocClear(,1);DCFill;MsSet(480,360);");
    cmd("U8 *scbody=gr.dc->body;");
    cmd("I64 sci;for(sci=0;sci<8;sci++)MemSet(scbody+156484+sci*640,4,16);");
    auto bitmap = [&] {
      auto file = dir / "capture-bitmap.bin";
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(pixels) + R"(,"size":307200,"filename":")" +
                 file.string() + R"("}})");
      auto data = FileRead(file);
      Check(data.size() == 640 * 480, "Incomplete capture overlay");
      return data;
    };
    cmd(R"(ExeFile("::/Demo/Graphics/ScrnCapture.HC");)");
    wait_text("Capture scrn...");
    wait_text("PRESS A KEY");
    snapshot("capture-prompt");
    key("spc");
    wait_text("View captured scrn...");
    snapshot("capture-view-prompt");
    key("spc");
    const int x = 324 + int(ReadPhysical<1>(vm, left)[0]);
    const int y = 244 + int(ReadPhysical<1>(vm, top)[0]);
    Check(x >= 0 && x + 16 <= 640 && y >= 0 && y + 8 <= 480,
          "Screen capture rectangle outside window");
    wait([&](const Cells &) {
      const auto data = bitmap();
      if (std::count_if(data.begin(), data.end(), [](uint8_t c) {return c < 16;}) < 10000)
        return false;
      for (int j = 0; j < 8; j++)
        for (int i = 0; i < 16; i++)
          if (data[(y+j)*640+x+i] != 4)
            return false;
      return true;
    }, "Original capture did not restore the image and test rectangle");
    snapshot("capture-replay");
    key("spc");
    wait([&](const Cells &) {
      const auto data = bitmap();
      return std::all_of(data.begin(), data.end(), [](uint8_t c) {return c == 255;});
    }, "Screen capture did not clear the overlay");
    wait_text("T:/Home>");
    cmd(R"(CDC *sd=GRRead("B:/DemoScrnShot");)");
    cmd(R"("SAVED %d %d %d\n",sd->width,sd->height,sd->body[156484];)");
    wait_text("SAVED 640 480 4");
    cmd("DCDel(sd);");
    snapshot("capture-cleanup");
    std::cout << "Original ScrnCapture.HC saved, replayed and cleared a GR image\n";
  }
  bool probe_declared = false;
  auto upload = [&](const fs::path &source, bool clear = false,
                    bool execute = true) {
    auto expected = FileRead(source);
    Check(!expected.empty() && expected.size() <= 64 * 1024,
          "Reference transfer must contain at most 64 KiB");
    const size_t allocation = (expected.size() + 1 + 4095) & ~size_t(4095);
    cmd(std::string(probe_declared ? "cgprobe" : "U8 *cgprobe") + "=CAlloc(" +
        std::to_string(allocation) + ");");
    probe_declared = true;
    cmd(R"("CGPROBE:%X:END\n",cgprobe;)");
    const std::regex pattern("CGPROBE:([0-9A-Fa-f]+):END");
    std::smatch match;
    std::string screen;
    wait([&](const Cells &cells) {
      screen = visible(cells);
      return std::regex_search(screen, match, pattern);
    }, "Missing reference probe buffer address");
    auto addr = std::stoull(match[1].str(), nullptr, 16);
    Check(in_memory(addr, allocation), "Invalid reference probe buffer");
    char payload[] = "/tmp/unholyos-character-probe-XXXXXX";
    int fd = mkstemp(payload);
    Check(fd >= 0, "Cannot create reference probe transfer file");
    close(fd);
    fs::copy_file(source, payload, fs::copy_options::overwrite_existing);
    std::ostringstream restore;
    restore << "restore " << payload << " binary 0x" << std::hex << addr;
    auto child = fork();
    Check(child >= 0, "Cannot start GDB");
    if (child == 0) {
      execlp("gdb", "gdb", "-q", "-nx", "-batch", "-ex",
             "target remote 127.0.0.1:45362", "-ex", restore.str().c_str(),
             "-ex", "detach", static_cast<char *>(nullptr));
      _exit(127);
    }
    int status;
    pid_t done;
    do
      done = waitpid(child, &status, 0);
    while (done < 0 && errno == EINTR);
    fs::remove(payload);
    Check(done == child && WIFEXITED(status) && WEXITSTATUS(status) == 0,
          "GDB could not restore the reference probe");
    auto uploaded = dir / (source.stem().string() + "-uploaded.bin");
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(addr) + R"(,"size":)" +
               std::to_string(expected.size() + 1) + R"(,"filename":")" +
               uploaded.string() + R"("}})");
    expected.push_back(0);
    Check(FileRead(uploaded) == expected,
          "Reference transfer changed payload bytes");
    if (execute)
      cmd(clear ? "DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"
                : "ExePutS(cgprobe);Free(cgprobe);");
  };
  if (desktop == CDesktopTest::SpriteCode) {
    if (reference) {
      cmd("I64 spt_n;");
      cmd(R"(U8 *spt_p=FileRead("::/Demo/Graphics/SpriteText.HC",&spt_n);)");
      cmd(R"("SPRTSRC %X %X %X\n",spt_p,&spt_n,&spt_p;)");
      const auto source = addresses("SPRTSRC ", {1, 8, 8});
      const auto size = ReadPhysical<1>(vm, source[1])[0];
      Check(size && size < 65536, "Invalid reference SpriteText.HC size");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(source[0]) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + (dir / "SpriteText.HC").string() + R"("}})");
      Check(FileRead(dir / "SpriteText.HC") == FileRead("Demo/Graphics/SpriteText.HC"),
            "SpriteText.HC differs from the original distribution");
      cmd("Free(spt_p);");
    }
    cmd(R"hc(DocClear(,1);ExeFile2("::/Demo/Graphics/SpriteText.HC");0;)hc");
    const auto output = visible(wait_text("33333333333};"));
    Check(output.find("ENTIRE SPRITE CODE") != std::string::npos &&
              output.find("Color{BROWN/DKGRAY};") != std::string::npos &&
              output.find("Rect{(-77,-6):(156,246)};") != std::string::npos &&
              output.find("PolyPoint 491 (10,63)") != std::string::npos,
          ("Original SpriteText.HC did not emit sprite code\n" + output).c_str());
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteCodeProbe.HC"), true);
    else
      cmd(R"hc(DocClear(,1);ExeFile2("::/SpriteCodeProbe.HC");0;)hc");
    const auto report = visible(wait_text("SPRTCODE "));
    Check(report.find("SPRT ABI 45 16 16 16") != std::string::npos &&
              report.find("SPRT HDR 17 17 25 17 13 13") != std::string::npos &&
              report.find("SPRTCODE 13 281 538") != std::string::npos,
          ("Sprite code output or queued element layout differs\n" + report).c_str());
    constexpr size_t bytes = 8192;
    const auto fields = addresses("CODEBUF ", {bytes, 8, 8});
    const auto file = dir / "sprite-code.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + file.string() + R"("}})");
    constexpr uint32_t expected[]{0x4F990E26, 0x9434F9C6};
    CheckSpriteFrames(FileRead(file), 4096, expected);
    cmd("Free(sprite_code_report);");
    std::cout << "Ran the original SpriteText.HC demo\n";
    return;
  }
  if (desktop == CDesktopTest::GrabMouse) {
    if (reference) {
      cmd("I64 mouse_src_size;");
      cmd(R"(U8 *mouse_src=FileRead("::/Adam/AMouse.HC",&mouse_src_size);)");
      cmd(R"("MOUSESRC %X %X %X\n",mouse_src,&mouse_src_size,&mouse_src;)");
      const auto source = addresses("MOUSESRC ", {1, 8, 8});
      const auto size = ReadPhysical<1>(vm, source[1])[0];
      Check(size && size < 65536, "Invalid reference AMouse.HC size");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(source[0]) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + (dir / "AMouse.HC").string() + R"("}})");
      cmd("Free(mouse_src);");
      upload(fs::absolute("Linux/Fixtures/GrabMouseProbe.HC"), true);
    } else
      cmd(R"hc(ExeFile2("::/GrabMouseProbe.HC");0;)hc");
    const auto result = visible(wait_text("GRABMS "));
    constexpr size_t bytes = 4 * 32 * 32;
    const auto fields = addresses("GRABPIX ", {bytes, 8, 8});
    const auto file = dir / "grab-mouse.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + file.string() + R"("}})");
    Check(result.find("GRABMS 7 38") != std::string::npos,
          ("Unexpected mouse sprite results\n" + result).c_str());
    constexpr uint32_t expected[]{0x173949B8, 0xE197EF31, 0x317BFD1D,
                                  0x317BFD1D};
    CheckSpriteFrames(FileRead(file), 32 * 32, expected);
    cmd("Free(grab_mouse_pixels);");
    std::cout << "Drew both grab cursors and the invalid-sprite placeholder\n";
    return;
  }
  if (desktop == CDesktopTest::DocSpriteMesh) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/DocSpriteMeshProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/DocSpriteMeshProbe.HC");0;)hc");
    const auto result = visible(wait_text("DOCMESH "));
    constexpr size_t bytes = 5 * 64 * 64;
    const auto fields = addresses("DMPIX ", {bytes, 8, 8});
    const auto file = dir / "doc-sprite-mesh.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + file.string() + R"("}})");
    Check(result.find("DOCMESH F ") != std::string::npos,
          ("Unexpected DolDoc sprite mesh results\n" + result).c_str());
    constexpr uint32_t expected[]{0x67BF1E81, 0x02658651, 0xF147932A,
                                  0x67BF1E81, 0x67BF1E81};
    CheckSpriteFrames(FileRead(file), 64 * 64, expected);
    cmd("Free(doc_mesh_pixels);");
    std::cout << "Rotated DolDoc meshes and shared depth between sprite entries\n";
    return;
  }
  if (desktop == CDesktopTest::DocSpriteHit) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/DocSpriteHitProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/DocSpriteHitProbe.HC");0;)hc");
    const auto result = visible(wait_text("Sprite hit "));
    Check(result.find("Sprite hit 0 49 0 -1 0 -1 0") != std::string::npos,
          ("Unexpected DolDoc sprite hit results\n" + result).c_str());
    std::cout << "Matched DolDoc sprite hits, hidden sprites and tag origins\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteInterpolation) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteInterpolationProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/SpriteInterpolationProbe.HC");0;)hc");
    const auto result = visible(wait_text("GEOMIX "));
    Check(result.find("GEOMIX 1FF ") != std::string::npos,
          ("Unexpected sprite interpolation results\n" + result).c_str());
    constexpr size_t bytes = 6 * 512;
    const auto fields = addresses("MIXBUF ", {bytes, 8, 8});
    const auto file = dir / "sprite-interpolation.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + file.string() + R"("}})");
    constexpr uint32_t expected[]{0xC9CF37A9, 0xF33D8FC9, 0x44FD4C07,
                                  0x07040B24, 0x5CA650B5, 0xD1753AC9};
    CheckSpriteFrames(FileRead(file), 512, expected);
    cmd("Free(mix_buf);");
    std::cout << "Interpolated six packed sprite poses\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteGeometry) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteGeometryProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/SpriteGeometryProbe.HC");0;)hc");
    const auto result = visible(wait_text("GEO "));
    Check(result.find("GEO 3F0F 6 14336") != std::string::npos,
          ("Sprite transform state or extent differs from TempleOS\n" + result)
              .c_str());
    constexpr size_t frame_size = 128 * 112, pixels = 6 * frame_size;
    const auto fields = addresses("GEOBUF ", {pixels, 8, 8});
    const auto bitmap = dir / "sprite-geometry.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(pixels) +
               R"(,"filename":")" + bitmap.string() + R"("}})");
    constexpr uint32_t expected[]{0x00B4D6AC, 0x7D0FF540, 0xE69A51CE,
                                  0x9C2ADCF5, 0x6C93CCBE, 0xDB16463A};
    CheckSpriteFrames(FileRead(bitmap), frame_size, expected);
    cmd("Free(geo_buf);");
    cmd(R"hc(ExeFile2("::/Demo/Graphics/Extents.HC");0;)hc");
    wait_text("PRESS A KEY");
    key("spc");
    const auto extents = visible(wait_text("Y: "));
    Check(extents.find("X: -11 to 49") != std::string::npos &&
              extents.find("Y: -12 to 23") != std::string::npos,
          ("Original Extents.HC reported different bounds\n" + extents)
              .c_str());
    if (reference) {
      cmd("I64 ext_size;");
      cmd(R"(U8 *ext_src=FileRead("::/Demo/Graphics/Extents.HC",&ext_size);)");
      cmd(R"("EXTSRC %X %X %X\n",ext_src,&ext_size,&ext_src;)");
      const auto source = addresses("EXTSRC ", {1, 8, 8});
      const auto size = ReadPhysical<1>(vm, source[1])[0];
      Check(size && size < 65536, "Invalid reference Extents.HC size");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(source[0]) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + (dir / "Extents.HC").string() + R"("}})");
      Check(FileRead(dir / "Extents.HC") == FileRead("Demo/Graphics/Extents.HC"),
            "Extents.HC differs from the original distribution");
      cmd("Free(ext_src);");
    }
    std::cout << "Original Extents.HC reported X: -11 to 49 and Y: -12 to 23\n";
    std::cout << "Verified sprite rotation, extent, and raster conversion\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteText) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteTextProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/SpriteTextProbe.HC");0;)hc");
    const auto result = visible(wait_text("GRTEXT "));
    Check(result.find("GRTEXT FF 8 20480") != std::string::npos,
          ("Sprite text ABI or return values differ from TempleOS\n" + result)
              .c_str());
    constexpr size_t frame_size = 160 * 128, pixels = 8 * frame_size;
    const auto fields = addresses("TEXTBUF ", {pixels, 8, 8});
    const auto bitmap = dir / "sprite-text.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(pixels) +
               R"(,"filename":")" + bitmap.string() + R"("}})");
    constexpr uint32_t expected[]{0xC22B3FC0, 0x76A7B396, 0x08A2F7DC,
                                  0x61C724D6, 0x03AB0000, 0xF2414248,
                                  0xADF8A374, 0xD662EB64};
    CheckSpriteFrames(FileRead(bitmap), frame_size, expected);
    cmd("Free(text_buf);");
    std::cout << "Rendered packed text and called the HolyC graphics text APIs\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteCurves) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteCurvesProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/SpriteCurvesProbe.HC");0;)hc");
    const auto result = visible(wait_text("CURVES "));
    Check(result.find("CURVES 1FF 9 5120") != std::string::npos,
          ("Sprite curve layout or state differs from TempleOS\n" + result)
              .c_str());
    constexpr size_t frame_size = 80 * 64, pixels = 9 * frame_size;
    cmd(R"("CURVEBUF %X %X %X\n",curve_buf,&curve_n,&curve_buf;)");
    const auto fields = addresses("CURVEBUF ", {pixels, 8, 8});
    const auto bitmap = dir / "sprite-curves.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(pixels) +
               R"(,"filename":")" + bitmap.string() + R"("}})");
    constexpr uint32_t expected[]{0x9561FCCA, 0x53A5E4F6, 0x6511B2B7,
                                  0xA80222DE, 0x318D0FC2, 0x61B1BBF6,
                                  0x62737AE0, 0x93233775, 0x8CEF14DF};
    CheckSpriteFrames(FileRead(bitmap), frame_size, expected);
    cmd("Free(curve_buf);");
    std::cout << "Rendered nine packed sprite curves and rotated rectangles\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteMesh) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteMeshProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/SpriteMeshProbe.HC");0;)hc");
    std::string terminal;
    std::smatch mesh_match, body_match;
    const std::regex mesh_result(R"(MESH ([0-9]+ [0-9]+ [0-9]+ [0-9]+ [A-F0-9]+))");
    const std::regex body_result(R"(BODY ([A-F0-9]+ [A-F0-9]+ [A-F0-9]+ [A-F0-9]+))");
    wait(
        [&](const Cells &cells) {
          terminal = visible(cells);
          if (terminal.find("Compiler Parse Error") != std::string::npos ||
              terminal.find("Except:Compiler") != std::string::npos)
            throw std::runtime_error(
                "Could not compile the sprite mesh probe\n" + terminal);
          return std::regex_search(terminal, mesh_match, mesh_result) &&
                 std::regex_search(terminal, body_match, body_result);
        },
        "The sprite mesh probe did not finish");
    const std::string mesh = mesh_match[1].str(), body = body_match[1].str();
    Check(mesh == "31 60 5 16667 C8C0E04A" &&
              body == "F33F72AB C8C0E04A DB700F76 B86BDEB6",
          ("Sprite mesh output differs from TempleOS\n" + terminal).c_str());
    std::ofstream outcome(dir / "sprite-mesh.txt");
    outcome << mesh << '\n' << body << '\n';
    outcome.close();
    Check(bool(outcome), "Could not save sprite mesh result");
    constexpr size_t frame_size = 80 * 32, pixels = 5 * frame_size;
    cmd(R"("MESHBUF %X %X %X\n",mesh_probe_pixels,&mesh_calls,&mesh_winding;)");
    const auto fields = addresses("MESHBUF ", {pixels, 8, 8});
    const auto bitmap = dir / "sprite-mesh.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(pixels) +
               R"(,"filename":")" + bitmap.string() + R"("}})");
    constexpr uint32_t expected[]{0xC8C0E04A, 0xF33F72AB, 0xC8C0E04A,
                                  0xDB700F76, 0xB86BDEB6};
    CheckSpriteFrames(FileRead(bitmap), frame_size, expected);
    cmd("Free(mesh_probe_pixels);");
    std::cout << "Mesh " << mesh << "\nBody " << body << '\n';
    return;
  }
  if (desktop == CDesktopTest::MultiProc) {
    vm.ResetDeadline(180s);
    if (reference)
      upload(fs::absolute("Linux/Fixtures/MultiProcProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/MultiProcProbe.HC");0;)hc");
    std::string terminal;
    std::smatch match;
    const std::regex result("MP probe ([0-9]+) ([0-9A-F]+) ");
    wait([&](const Cells &cells) {
      terminal = visible(cells);
      if (terminal.find("Except:Compiler") != std::string::npos ||
          terminal.find("Compiler Parse Error") != std::string::npos)
        throw std::runtime_error("Could not compile the multicore probe\n" + terminal);
      return std::regex_search(terminal, match, result);
    }, "The multicore probe did not finish", 4000);
    Check(match[2].str() == "FF", ("Multicore check failed\n" + terminal).c_str());
    unsigned count = std::stoul(match[1].str());
    std::ofstream outcome(dir / "multicore-count.txt");
    outcome << count << '\n';
    outcome.close();
    Check(bool(outcome), "Could not save multicore count");
    if (count > 1) {
      cmd(R"hc(ExeFile2("::/Demo/MultiCore/Lock.HC");0;)hc");
      const std::string locked = "Correct Cnt:2000000 Actual Cnt:2000000";
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        if (screen.find("Except:Compiler") != std::string::npos ||
            screen.find("Compiler Parse Error") != std::string::npos)
          throw std::runtime_error("Could not compile original Lock.HC\n" + screen);
        const auto first = screen.find("Correct Cnt:2000000 Actual Cnt:");
        return first != std::string::npos &&
               screen.find(locked, first + 1) != std::string::npos;
      }, "The original Lock.HC demo did not finish both tests", 4000);
      std::cout << "Original Lock.HC counted 0x2000000 locked increments\n";
    }
    std::cout << "Verified Seth tasks, job results and timers with "
              << count << " configured CPUs\n";
    return;
  }
  if (desktop == CDesktopTest::ScreenCastVideo) {
    cmd("CBlkDev *scvbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    cmd("scvbd->max_blk=131071;BlkDevAdd(scvbd,,0,1);");
    cmd(R"(Cd("B:/");)");
    wait_text("B:/>");
    if (reference)
      upload(fs::absolute("Linux/Fixtures/ScreenCastVideoProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/ScreenCastVideoProbe.HC");0;)hc");
    const auto result = wait_text("SC video ");
    Check(visible(result).find("SC video FF ") != std::string::npos,
          ("Video capture probe failed\n" + visible(result)).c_str());
    auto save = [&](std::string_view marker, const fs::path &file) {
      const auto fields = addresses(marker, {1, 8, 8});
      const auto size = ReadPhysical<1>(vm, fields[1])[0];
      Check(size > 49 && size <= 307200 * 2 && in_memory(fields[0], size),
            "Invalid captured movie buffer");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(fields[0]) + R"(,"size":)" +
                 std::to_string(size) + R"(,"filename":")" +
                 file.string() + R"("}})");
    };
    cmd(R"("SCMV %X %X %X\n",scv_movie,&scv_movie_size,&scv_movie;)");
    const auto saved = dir / "screencast.mv";
    save("SCMV ", saved);
    auto movie = FileRead(saved);
    Check(ReadLE(movie, 8, 8) == 0 && ReadLE(movie, 16, 4) == 640 &&
              ReadLE(movie, 24, 4) == 480 && ReadLE(movie, 28, 4) == 1,
          "Invalid full frame");
    const auto packed = ReadLE(movie, 32, 8);
    Check(movie.size() >= 98 && packed >= 17 && packed <= movie.size() - 81,
          "The movie should contain a full frame and one delta");
    const auto full_size = 32 + packed;
    Check(ReadLE(movie, full_size + 8, 4) == 41 &&
              ReadLE(movie, full_size + 12, 4) == 31 &&
              ReadLE(movie, full_size + 16, 4) == 2 &&
              ReadLE(movie, full_size + 24, 4) == 2 &&
              ReadLE(movie, full_size + 28, 4) == 1 &&
              ReadLE(movie, full_size + 32, 8) == movie.size() - full_size - 32 &&
              ReadLE(movie, full_size, 8) > ReadLE(movie, 0, 8),
          "Invalid video delta");
    std::fill_n(movie.begin(), 8, 0);
    std::fill_n(movie.begin() + full_size, 8, 0);
    std::ofstream normalized(dir / "screencast-normalized.mv", std::ios::binary);
    normalized.write(reinterpret_cast<const char *>(movie.data()), movie.size());
    normalized.close();
    Check(bool(normalized), "Could not save movie comparison bytes");
    std::cout << "Captured one full frame and one delta in " << movie.size()
              << " movie bytes, then deleted the input frames\n";
    vm.ResetDeadline(240s);
    cmd("SCVSplit;0;");
    const auto split = wait(
        [&](const Cells &cells) {
          return visible(cells).find("SC split ") != std::string::npos;
        },
        "Movie split did not finish", 6000);
    Check(visible(split).find("SC split 7 ") != std::string::npos,
          ("Incorrect movie split\n" + visible(split)).c_str());
    cmd(R"("SCKF %X %X %X\n",scv_keyframe,&scv_keyframe_size,&scv_keyframe;)");
    save("SCKF ", dir / "screencast-keyframe.mv");
    std::cout << "Split the movie at the reference limit and rebuilt its next keyframe\n";
    if (!reference) {
      cmd("SCVWriteFailure;0;");
      const auto failure = wait_text("\n SC failure ");
      Check(visible(failure).find("\n SC failure 7 ") != std::string::npos,
            ("Failed video writes damaged the recording\n" + visible(failure)).c_str());
      std::cout << "Preserved the video base and inputs after failed writes\n";
    }
    return;
  }
  if (desktop == CDesktopTest::NativeSourceMap) {
    if (reference) {
      const auto fixture = fs::absolute("Linux/Fixtures/NativeSourceMapProbe.HC");
      upload(fixture, false, false);
      cmd("FileWrite(\"B:/NativeSourceMapProbe.HC\",cgprobe," +
          std::to_string(fs::file_size(fixture)) + ");");
      cmd(R"hc(ExeFile2("B:/NativeSourceMapProbe.HC");0;)hc");
    } else
      cmd(R"hc(ExeFile2("::/NativeSourceMapProbe.HC");0;)hc");
    cmd(reference ? "NativeMapProbe(TRUE);0;" : "NativeMapProbe;0;");
    const auto result = visible(wait_text("\n Native boot maps "));
    Check(result.find("\n Native boot maps F") != std::string::npos,
          ("Boot source map lookup failed\n" + result).c_str());
    cmd("NativeMapOpen;0;");
    const auto source = reference ? "I64 Cmp(U8 *filename" : "CExeResult ExePutS(";
    wait_text(source);
    snapshot("native-map-editor");
    key("shift-esc");
    wait_text("\n Native source editor 1");
    wait([&](const Cells &cells) {
      const auto screen = visible(cells);
      return screen.find(source) == std::string::npos &&
             screen.find(prompt) != std::string::npos;
    }, "Source editor did not return to the prompt");
    std::cout << "Boot source maps resolved kernel and compiler addresses and opened source\n";
    return;
  }
  if (extern_import) {
    const bool jit = desktop == CDesktopTest::ExternImportOptionJIT;
    const auto *name = jit ? "ExternImportOptionInvalid.HC" : "ExternImportOption.PRJ";
    const std::string source = jit ? "ETO.HC" : "ETO.PRJ";
    if (reference) {
      cmd(R"(Cd("B:/");)");
      wait_text("B:/>");
      const auto project = fs::absolute(fs::path("Linux/Fixtures") / name);
      upload(project, false, false);
      cmd("FileWrite(\"" + source + "\",cgprobe," +
          std::to_string(fs::file_size(project)) + ");");
    } else
      cmd(std::string("Copy(\"::/") + name + "\",\"" + source + "\");");
    if (jit) {
      cmd(R"(ExeFile2("ETO.HC");)");
      wait_compiler_exception(reference ? "B:/>" : "A:/>");
      const auto doc = save_diagnostic("extern-import-jit.bin");
      const auto *link = reference ? "FL:B:/ETO.HC,4" : "FL:A:/ETO.HC,4";
      Check(doc.find(R"(import not needed at ";")") != std::string::npos &&
                doc.find(link) != std::string::npos,
            "JIT extern conversion reported a different error");
      std::cout << "JIT rejected the converted import at the declaration\n";
      return;
    }
    cmd(R"("EC %X\n",Cmp("ETO.PRJ",,"ETO.BIN");)");
    wait_text("EC 0");
    cmd("public I64 ETOProvider(I64 n){return n*2;}");
    cmd("public I64 ETOData=11,_ETOData=13;");
    cmd(R"hc(if(Load("ETO.BIN"))"EL %X\n",1;)hc");
    wait_text("EL 1");
    cmd("_extern _ETORun I64 ETORun(I64 value);");
    cmd(R"("EV %X\n",ETORun(2);)");
    wait_text("EV 2A");
    std::cout << "Cmp and Load matched extern conversion and local forward declarations\n";
    return;
  }
  if (desktop == CDesktopTest::AOTDataHeap || desktop == CDesktopTest::AOTDataHeapInvalid) {
    const bool invalid = desktop == CDesktopTest::AOTDataHeapInvalid;
    const auto *name = invalid ? "HeapGlobalsInvalid.PRJ" : "HeapGlobals.PRJ";
    if (reference) {
      cmd(R"(Cd("B:/");)");
      wait_text("B:/>");
      const auto project = fs::absolute(fs::path("Linux/Fixtures") / name);
      upload(project, false, false);
      cmd(R"(FileWrite("Heap.PRJ",cgprobe,)" + std::to_string(fs::file_size(project)) + ");");
    } else
      cmd(std::string(R"(Copy("::/)") + name + R"(","Heap.PRJ");)");
    cmd(R"("HC %X\n",Cmp("Heap.PRJ",,"Heap.BIN");)");
    wait_text(invalid ? "HC 1" : "HC 0");
    if (invalid) {
      cmd(R"("HN %X\n",FileFind("Heap.BIN")==0;)");
      wait_text("HN 1");
      const auto doc = save_diagnostic("aot-heap-invalid.bin");
      Check(doc.find("Can't init glbl var on data heap in AOT module") != std::string::npos &&
                doc.find("Errs:1 Warns:0 Code:0 Size:0") != std::string::npos,
            "AOT heap initializer reported a different error");
      std::cout << "Cmp rejected the AOT heap initializer without publishing a module\n";
      return;
    }
    cmd(R"(I64 hs;U8 *hb=FileRead("Heap.BIN",&hs);)");
    cmd(R"("HB %X %X %X\n",hb,&hs,&hb;)");
    const auto fields = addresses("HB ", {1, 8, 8});
    const auto size = ReadPhysical<1>(vm, fields[1])[0];
    Check(size && size < 8192 && in_memory(fields[0], size), "Invalid TOSB buffer");
    const auto module = dir / "heap-module.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(size) +
               R"(,"filename":")" + module.string() + R"("}})");
    CheckAOTDataHeapImage(FileRead(module));
    cmd(R"hc(if(Load("Heap.BIN"))"HL %X\n",1;)hc");
    wait_text("HL 1");
    cmd("_extern _HeapProbeRun I64 HeapRun(I64 v);");
    cmd("_extern _HeapProbeRead I64 HeapRead();");
    cmd(R"("HV %X\n",HeapRun(40);)");
    wait_text("HV 2A");
    cmd(R"("HR %X\n",HeapRead;)");
    wait_text("HR 28");
    std::cout << "Cmp and Load matched the AOT data-heap records and runtime results\n";
    return;
  }
  if (compiler_warning) {
    const auto *name = "CompilerWarningProbe.HC";
    const auto *call = R"("WJ %X\n",WarnUnused(42);)";
    if (forward_warning) {
      name = "ForwardTypeWarningProbe.HC";
      call = R"("WJ %X\n",ForwardRead;)";
    } else if (header_warning) {
      name = "HeaderWarningProbe.HC";
      call = R"("WJ %X\n",HeaderRead(42);)";
    }
    if (reference)
      upload(fs::absolute(fs::path("Linux/Fixtures") / name));
    else
      cmd(std::string("ExeFile2(\"::/") + name + "\");");
    wait_text("WW 1");
    cmd("DocClear(,1);");
    cmd(R"("WC %X\n",Cmp("Warn.PRJ",,"Warn.BIN");)");
    wait_text("WC 0");
    cmd(R"(ExeFile("Warn.PRJ");)");
    cmd(call);
    wait_text("WJ 2A");
    const auto doc = save_diagnostic("compiler-warnings.bin");
    auto occurrences = [&](std::string_view str) {
      size_t count = 0;
      for (auto pos = doc.find(str); pos != std::string::npos;
           pos = doc.find(str, pos + str.size()))
        count++;
      return count;
    };
    if (header_warning) {
      Check(occurrences("Fun Header return mismatch '") == 4 &&
                occurrences("Fun Header return mismatch 'FHReturn'") == 2 &&
                occurrences("Fun Header return mismatch 'FHOn'") == 2 &&
                occurrences("Fun header args mismatch '") == 18 &&
                occurrences("Unused extern 'FHRedecl'") == 4 &&
                doc.find("Errs:0 Warns:25 ") != std::string::npos,
            "Function header warnings or AOT count differ");
      for (const auto *symbol : {"FHName", "FHClass", "FHCount", "FHNum", "FHText",
                                 "FHAdd", "FHDrop", "FHRedecl", "FHOn"}) {
        const auto expected = std::string("Fun header args mismatch '") + symbol + "'";
        if (occurrences(expected) != 2)
          throw std::runtime_error("Unexpected count for " + expected);
      }
      std::cout << "Function header return and argument warnings matched\n";
      return;
    }
    if (forward_warning) {
      Check(occurrences("Unused extern 'NoUseClass'") == 2 &&
                occurrences("Unused extern 'NoUseUnion'") == 2 &&
                !occurrences("Unused extern 'UsedClass'") &&
                !occurrences("Unused extern 'UsedUnion'") &&
                doc.find("Errs:0 Warns:2 ") != std::string::npos,
            "Forward type warnings or AOT count differ");
      std::cout << "Unused forward class and union warnings matched\n";
      return;
    }
    Check(occurrences(R"(Assert Failed "I64i")") == 2 &&
              occurrences("Function should return val in fun 'NoValue'.") == 4 &&
              occurrences("Function should NOT return val in fun 'VoidValue'.") == 2 &&
              occurrences("Unused extern 'WarnUnused'") == 2 &&
              occurrences("FL:A:/Warn.PRJ,2") >= 6 &&
              occurrences("FL:A:/Warn.PRJ,3") >= 2 &&
              doc.find("Errs:0 Warns:5 ") != std::string::npos,
          "Compiler warning text, source links or AOT count differ");
    std::cout << "HolyC assertion, return and unused-extern warnings matched\n";
    return;
  }
  if (!module_files.empty()) {
    Check(reference && !text_probes.empty(),
          "A module transfer needs a reference text probe");
    vm.ResetDeadline(300s);
    cmd("CBlkDev *hmdrive=Let2BlkDev('B',FALSE);");
    cmd("I64 hmcluster=0,hmsize=0;U8 *hmfile,*hmpath;Bool hmready;");
    for (const auto &module : module_files) {
      vm.ResetDeadline(300s);
      const auto expected = FileRead(module.source);
      cmd("DocClear(,1);");
      upload(module.source, false, false);
      cmd(std::string("hmpath=\"B:/") + module.guest_name + "\";");
      cmd("hmready=hmdrive && hmdrive->type==BDT_RAM;");
      cmd("hmready=hmready && FileFind(hmpath)==0;");
      cmd(R"("HMREADY:%d:END\n",hmready;)");
      wait_text("HMREADY:1:END");
      cmd("hmcluster=FileWrite(hmpath,cgprobe," +
          std::to_string(expected.size()) + ");");
      cmd("Free(cgprobe);");
      cmd("hmsize=0;hmfile=FileRead(hmpath,&hmsize);");
      cmd(R"("HMFILE:%X:%X:%X:END\n",hmfile,hmsize,hmcluster;)");
      const std::regex pattern(
          "HMFILE:([0-9A-Fa-f]+):([0-9A-Fa-f]+):([0-9A-Fa-f]+):END");
      std::smatch match;
      std::string screen;
      wait(
          [&](const Cells &cells) {
            screen = visible(cells);
            return std::regex_search(screen, match, pattern);
          },
          "Missing reference module file readback");
      const auto addr = std::stoull(match[1].str(), nullptr, 16);
      const auto size = std::stoull(match[2].str(), nullptr, 16);
      const auto cluster = std::stoull(match[3].str(), nullptr, 16);
      Check(size == expected.size() && cluster && cluster != UINT64_MAX &&
                in_memory(addr, size),
            "Invalid reference module file readback");
      const auto readback =
          dir / (std::string(module.evidence_name) + "-file-readback.bin");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(addr) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + readback.string() + R"("}})");
      Check(FileRead(readback) == expected,
            "Reference module file bytes differ");
      cmd("Free(hmfile);");
      std::cout << "Verified " << size
                << " module bytes after upload and RAM-file readback\n";
    }
  }
  if (!text_probes.empty()) {
    std::string failures;
    for (const auto &probe : text_probes) {
      vm.ResetDeadline(150s);
      cmd("DocClear(,1);");
      const bool god_input = std::string_view(probe.name) == "god-input";
      const bool god_song = std::string_view(probe.name) == "god-song";
      const bool god_bible = std::string_view(probe.name) == "god-bible";
      const bool god_doodle = std::string_view(probe.name) == "god-doodle";
      const bool help_idx = std::string_view(probe.name) == "help-idx";
      const bool source_map = std::string_view(probe.name) == "source-map";
      const bool expression_map = std::string_view(probe.name) == "expression-map";
      const bool funseg_cache = std::string_view(probe.name) == "funseg-cache";
      const bool stack_probe = std::string_view(probe.name) == "stack-probe";
      const bool raw_vga = std::string_view(probe.name) == "raw-vga";
      const bool raw_report = std::string_view(probe.name) == "raw-report";
      const bool debugger_probe = source_map || expression_map || funseg_cache ||
                                  stack_probe || raw_vga || raw_report;
      std::array<uint64_t, 3> mouse{};
      if (god_input || god_song) {
        cmd(R"("GIM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
        mouse = addresses("GIM ", {16, 1, 1});
      }
      if (reference && probe.reference_file)
        cmd(std::string("DocClear(,1);ExeFile2(\"") + probe.reference_file + "\");");
      else if (debugger_probe) {
        const std::string name = (reference ? "B:" : "::") + std::string(probe.source);
        if (reference) {
          const auto source = fs::absolute(std::string("Linux/Fixtures") + probe.source);
          upload(source, false, false);
          cmd("FileWrite(\"" + name + "\",cgprobe," +
              std::to_string(fs::file_size(source)) + ");");
        }
        cmd("ExeFile2(\"" + name + "\");0;");
        if (expression_map)
          cmd(reference ? "ExprMapProbe(TRUE);0;" : "ExprMapProbe;0;");
        else if (funseg_cache)
          cmd("FunSegCacheProbe;0;");
        else if (stack_probe)
          cmd("StackProbe;0;");
        else if (raw_vga)
          cmd("RawVGAProbe;0;");
        else if (raw_report)
          cmd("RawReportProbe;0;");
        else {
          cmd(reference
                  ? "MapProbeMain(TRUE);MapProbeOpen;0;"
                  : "MapProbeMain;MapProbeOpen;0;");
          wait_text("x=x*5;");
          snapshot("source-map-editor");
          key("shift-esc");
        }
      } else if (help_idx) {
        if (reference) {
          const auto source = fs::absolute(std::string("Linux/Fixtures") + probe.source);
          upload(source, false, false);
          cmd("FileWrite(\"B:/HelpIdxProbe.HC\",cgprobe," +
              std::to_string(fs::file_size(source)) + ");");
        }
        cmd(reference
                ? R"hc(ExeFile2("B:/HelpIdxProbe.HC");"Help fixture ready\n";0;)hc"
                : R"hc(ExeFile2("::/HelpIdxProbe.HC");"Help fixture ready\n";0;)hc");
        wait_text("\n Help fixture ready");
        if (!reference) {
          cmd(R"(PopUpHelpIndex("PopupGuide",Fs);)");
          wait([&](const Cells &cells) {
            const auto screen = visible(cells);
            return screen.find("PopupGuide") != std::string::npos &&
                   screen.find("The help index preprocessor") != std::string::npos;
          }, "Generated help popup did not show its category", 3000);
          snapshot("help-idx-popup");
          key("shift-esc");
          wait([&](const Cells &cells) {
            const auto screen = visible(cells);
            return screen.find(prompt) != std::string::npos &&
                   screen.find("The help index preprocessor") == std::string::npos;
          }, "Generated help popup did not return to the prompt");
        }
        cmd("DocClear(,1);HelpIdxOpen;0;");
      } else if (reference)
        upload(fs::absolute(std::string("Linux/Fixtures") + probe.source), true);
      else if (god_input || god_song || god_bible || god_doodle ||
               std::string_view(probe.name) == "doc-song" ||
               std::string_view(probe.name) == "god-vocabulary")
        cmd(std::string("ExeFile2(\"::") + probe.source + "\");0;");
      else
        cmd(std::string("ExeFile(\"::") + probe.source + "\");0;");
      if (std::string_view(probe.name) == "popup-menus") {
        wait_text("Menu Beta");
        snapshot("popup-menu");
        key("tab");
        key("spc");
        wait_text("Cancel menu");
        key("shift-esc");
        wait_text("Popup Value:");
        key("esc");
        wait_text("One-time probe");
        snapshot("popup-checkbox");
        key("spc");
        key("tab");
        key("spc");
        wait_text("One-time cancel");
        key("shift-esc");
        wait_text("Registry Notice");
        key("spc");
        key("tab");
        key("spc");
      }
      if (help_idx) {
        wait([&](const Cells &cells) {
          return visible(cells).find("Alpha comment from source") != std::string::npos;
        }, "Generated help editor did not show the source comment", 3000);
        snapshot("help-idx-editor");
        key("shift-esc");
      }
      if (std::string_view(probe.name) == "training-input")
        training_input();
      if (std::string_view(probe.name) == "file-editor")
        file_editor();
      auto accept_timer = [&](const char *capture_name) {
        wait_text("a random num from a timer.");
        const auto screen = visible(wait_text("Latch:"));
        const auto button = screen.rfind("OKAY");
        Check(button != screen.find("OKAY"), "Missing timer OKAY button");
        snapshot(capture_name);
        click_cell(button, mouse);
      };
      if (god_input)
        accept_timer("god-input-timer");
      if (god_song) {
        wait_text("Octave:4");
        snapshot("god-song-settings");
        key("esc");
        accept_timer("god-song-first-timer");
        wait_text("Octave:4");
        key("home");
        key("spc");
        wait_text("Complex");
        key("home");
        key("down");
        key("down");
        key("esc");
        wait_text("[Complex]");
        key("tab");
        key("spc");
        key("tab");
        key("spc");
        key("tab");
        key("esc");
        accept_timer("god-song-second-timer");
      }
      if (std::string_view(probe.name) == "key-map") {
        wait_text("Press the key map probe chord");
        key("ctrl-alt-q");
        const auto key_map = visible(wait([&](const Cells &cells) {
          return visible(cells).find("KeyMap Completed.") != std::string::npos;
        }, "KeyMap did not complete its key description scan", 2700));
        Check(std::regex_search(key_map, std::regex(R"(CTRL ALT +DELETE +Cmd /Reboot)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +ESC +Cmd /Terminal Window)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +TAB +Cmd /Next Focus Task)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +d +Cmd /Enter Debugger)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +m +Cmd /Toggle Mute)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +v +Cmd /VGA Flush)")),
              "KeyMap is missing a Ctrl-Alt command description");
      }
      const auto cells = wait(
          [&](const Cells &cells) {
            const auto screen = visible(cells);
            const auto finish = screen.find(probe.finish);
            return finish != std::string::npos &&
                   screen.find(prompt, finish) != std::string::npos;
          },
          "Missing completed reference text probe",
          god_bible || god_doodle || help_idx ? 3000 : 180);
      const auto screen = visible(cells);
      std::ofstream screen_file(
          dir / (std::string(probe.name) + "-reference-screen.txt"));
      screen_file << screen;
      screen_file.close();
      Check(bool(screen_file), "Could not record reference text screen");
      snapshot(probe.name);
      if (std::string_view(probe.name) == "memory-dump")
        Check(screen.find(".. $ABCDEFGHIJKL") != std::string::npos,
              "Memory dump character column differs");
      const auto first = screen.find(probe.first);
      Check(first != std::string::npos,
            "Missing first reference text probe line");
      if (std::string_view(probe.name) == "assert-warning") {
        Check(first / 81 > 2 && first % 81 == 1,
              "Reference assert warning did not precede the program body");
        const auto diagnostic =
            std::string_view(screen).substr(2 * 81 + 1, first - (2 * 81 + 1));
        const auto warning = diagnostic.find("WARNING:");
        const auto assertion = diagnostic.find("Assert Failed ");
        Check(warning != std::string_view::npos && assertion > warning &&
                  assertion != std::string_view::npos &&
                  diagnostic.find("WARNING:", warning + 1) ==
                      std::string_view::npos &&
                  diagnostic.find("Assert Failed ", assertion + 1) ==
                      std::string_view::npos &&
                  diagnostic.find("ERROR:") == std::string_view::npos,
              "Reference failed assertion did not produce exactly one warning");
      } else if (!probe.allow_prefix)
        Check(
            first / 81 == 2 && first % 81 == 1,
            "Reference text probe did not begin at the cleared window origin");
      else
        Check(first % 81 == 1,"Reference probe result did not begin at a line");
      const auto finish = screen.find(probe.finish, first);
      Check(finish != std::string::npos,
            "Missing last reference text probe line");
      auto terminal_line = [&](size_t row) {
        auto line = std::string_view(screen).substr(row * 81 + first % 81,
                                                    80 - first % 81);
        const auto end = line.find_last_not_of(' ');
        return line.substr(0, end == std::string_view::npos ? 0 : end + 1);
      };
      std::string output;
      for (size_t row = first / 81; row <= finish / 81; row++) {
        output.append(terminal_line(row));
        output += '\n';
      }
      const auto prompt_pos = screen.find(prompt, finish);
      Check(prompt_pos != std::string::npos && prompt_pos % 81 == first % 81 &&
                terminal_line(prompt_pos / 81) == prompt,
            "Reference probe did not return to an empty command prompt");
      bool timed = false;
      const bool answer = !reference || help_idx || debugger_probe ||
                          std::string_view(probe.name) == "startup-exec";
      const std::regex timing(answer ? R"([0-9]+\.[0-9]{6}s ans=0x00000000=0)"
                                     : R"([0-9]+\.[0-9]{6}s)");
      for (size_t row = finish / 81 + 1; row < prompt_pos / 81; row++) {
        const auto line = terminal_line(row);
        if (line.empty())
          continue;
        Check(!timed && std::regex_match(line.begin(), line.end(), timing),
              "Unexpected reference output after the text probe");
        timed = true;
      }
      std::ofstream file(dir / (std::string(probe.name) + "-reference.txt"));
      file << output;
      file.close();
      Check(bool(file), "Could not record reference text probe output");
      std::cout << output;
      if (output != probe.expected)
        failures +=
            std::string("Reference output differs: ") + probe.source + "\n";
      if (raw_vga && output == probe.expected) {
        cmd("RawVGAPicture;0;");
        // Match the five cells from the pinned standard 8x8 font.
        constexpr uint64_t glyphs[]{
            0, 0x006666667E66663C, 0x003E66663E66663E, 0x003C66060606663C, 0};
        bool pictured = false;
        for (unsigned attempt = 0; attempt < 20 && !pictured; ++attempt) {
          snapshot("raw-vga-display");
          const auto rgb = ReadVGA(dir / "raw-vga-display.ppm");
          pictured = true;
          for (unsigned y = 0; y < 8 && pictured; ++y)
            for (unsigned x = 0; x < 40 && pictured; ++x) {
              const auto expected = (glyphs[x / 8] >> (y * 8 + x % 8)) & 1 ? 255 : 0;
              const auto offset = ((88 + y) * 640 + 56 + x) * 3;
              pictured = rgb[offset] == expected &&
                         rgb[offset + 1] == expected &&
                         rgb[offset + 2] == expected;
            }
          if (!pictured)
            std::this_thread::sleep_for(75ms);
        }
        Check(pictured, "Raw VGA glyphs did not match the 40 by 8 screenshot crop");
        std::cout << "Raw VGA screenshot matched all 320 pixels\n";
        wait([&](const Cells &cells) {
          const auto restored = visible(cells);
          const auto call = restored.find("RawVGAPicture;0;");
          if (call == std::string::npos)
            return false;
          const auto next = restored.find(prompt, call);
          return next != std::string::npos &&
                 restored.find_first_not_of(' ', next + prompt.size()) ==
                     (next / 81 + 1) * 81 - 1;
        }, "Raw VGA output did not return to the DolDoc prompt");
      }
      if (help_idx && output == probe.expected)
        std::cout << (reference ? "Generated help editor returned to the prompt\n"
                                : "Generated help editor and popup returned to the prompt\n");
      if (god_doodle && output == probe.expected) {
        vm.ResetDeadline(150s);
        cmd(R"hc("GDDC %X %X %X\n",&god.doodle_dc,&god.doodle_ch,&god.doodle_done;)hc");
        const auto state = addresses("GDDC ", {8, 8, 1});
        cmd(R"hc("GDDM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)hc");
        const auto mouse = addresses("GDDM ", {16, 1, 1});
        key("shift-f6");
        wait_text("can puppet you.");
        const auto intro = visible(wait_text("OKAY"));
        snapshot("god-doodle-intro");
        click_cell(intro.rfind("OKAY"), mouse);
        wait([&](const Cells &) {
          return ReadPhysical<1>(vm, state[0])[0] != 0;
        }, "Shift-F6 did not start the doodle");
        wait([&](const Cells &) {
          snapshot("god-doodle-canvas");
          const auto rgb = ReadVGA(dir / "god-doodle-canvas.ppm");
          for (size_t y = 231; y < 248; y++)
            for (size_t x = 220; x < 421; x++) {
              const auto p = (y * 640 + x) * 3;
              if (rgb[p + 1] > rgb[p] + 64 && rgb[p + 1] > rgb[p + 2] + 64)
                return true;
            }
          return false;
        }, "Doodle canvas did not draw the green keyboard instructions", 100);
        auto expect_key = [&](const char *name, uint64_t ch) {
          key(name);
          const std::string failure = "Doodle did not receive " + std::string(name);
          uint64_t observed = 0;
          try {
            wait([&](const Cells &) {
              observed = ReadPhysical<1>(vm, state[1])[0];
              return observed == ch;
            }, failure.c_str());
          } catch (const std::runtime_error &error) {
            throw std::runtime_error("Doodle key was " + std::to_string(observed) +
                                     "\n" + error.what());
          }
        };
        expect_key("ret", '\n');
        expect_key("1", '1');
        expect_key("spc", ' ');
        key("shift-esc");
        wait([&](const Cells &cells) {
          return visible(cells).find(prompt) != std::string::npos &&
                 ReadPhysical<1>(vm, state[0])[0] == 0 &&
                 ReadPhysical<1>(vm, state[1])[0] == CH_SHIFT_ESC &&
                 ReadPhysical<1>(vm, state[2], 'b')[0] == 0;
        }, "Doodle cancellation did not restore the prompt", 600);
        std::cout << "Shift-F6 accepted clear, smoothing, and drawing keys, then cancelled\n";
      }
      if (god_bible && output == probe.expected) {
        vm.ResetDeadline(150s);
        cmd("DocClear(,1);");
        key("ctrl-alt-b");
        wait([&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find("Genesis") != std::string::npos;
        }, "Ctrl-Alt-B did not open the Bible book trees", 3000);
        snapshot("bible-viewer");
        key("shift-esc");
        wait([&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find(prompt) != std::string::npos &&
                 screen.find("Genesis") == std::string::npos;
        }, "Bible viewer did not return to the prompt", 600);
        std::cout << "Ctrl-Alt-B opened the Bible viewer and returned to the prompt\n";
      }
      if (std::string_view(probe.name) == "dictionary" && output == probe.expected) {
        cmd("AutoComplete(1);");
        dictionary_keys();
        std::cout << "Dictionary keyboard actions passed\n";
        pane_links();
      }
    }
    if (!failures.empty())
      throw std::runtime_error(failures);
    if (std::string_view(text_probes.front().name) == "popup-menus") {
      cmd(R"(ExeFile("::/Demo/DolDoc/MenuBttn.HC");0;)");
      wait_text("Menu Demo");
      key("tab");
      key("spc");
      wait_text("100 Hz");
      snapshot("menu-button-demo");
      key("tab");
      key("spc");
      wait([&](const Cells &cells) {
        auto screen = visible(cells);
        return screen.find("100 Hz") == std::string::npos &&
               screen.find("Menu Demo") != std::string::npos;
      }, "MenuBttn.HC did not return from the frequency popup");
      key("end");
      key("spc");
      wait_text("T:/Home>");
      std::cout << "MenuBttn.HC opened the frequency menu and returned to the prompt\n";
    }
    if (std::string_view(text_probes.front().name) == "ins-reg") {
      cmd("InsReg;0;");
      wait_text("Install Registration");
      wait_text("Host OS:");
      wait_text("Host VM:");
      wait_text("Your Initials:");
      wait_text("This Machine Num (Choose Any):");
      snapshot("ins-reg-form");
      key("spc");
      wait_text("Windows");
      key("down");
      key("down");
      key("esc");
      wait_text("[Linux]");
      key("tab");
      key("spc");
      wait_text("VirtualBox");
      key("down");
      key("down");
      key("down");
      key("esc");
      wait_text("[QEMU]");
      key("tab");
      type("ABC");
      key("tab");
      type("4");
      wait_text("This Machine Num (Choose Any):4");
      snapshot("ins-reg-filled");
      key("esc");
      wait_text("InsReg:ABC:4");
      cmd(R"("Reg fields %d %d\n",ins_reg.host_os,ins_reg.host_vm;0;)");
      wait_text("Reg fields 2 3");
      snapshot("ins-reg-saved");
      std::cout << "Install registration saved Linux, QEMU, ABC and 4\n";
    }
    return;
  }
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
    auto move = [&](int x, int y) {
      for (unsigned i = 0; i < 50; i++) {
        auto pos = ReadPhysical<2>(vm, mouse);
        auto dx = x - int64_t(pos[0]), dy = y - int64_t(pos[1]);
        if (!dx && !dy)
          return;
        MouseMove(vm, std::clamp(dx, int64_t(-40), int64_t(40)) * 2,
                  std::clamp(dy, int64_t(-40), int64_t(40)) * 2);
        std::this_thread::sleep_for(60ms);
      }
      throw std::runtime_error("Spline mouse did not reach target");
    };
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
      move(x0 + x, y0 + y);
      frames(4);
      for (bool down : {true, false}) {
        MouseButton(vm, name, down);
        unsigned tries = 0;
        while (bool(ReadPhysical<1>(vm, addr, 'b')[0]) != down && tries++ < 100)
          std::this_thread::sleep_for(30ms);
        Check(tries < 100, "Spline mouse button was not consumed");
        frames(4);
      }
    };
    // These complete drawing buffers were captured on the pinned guest.
    constexpr uint64_t initial = 0x24CDA718D8961325;
    constexpr uint64_t point_hashes[] = {
        0xF989890895D2A096, 0xDCF117DDEBC20395, 0x924113F1B3D82546,
        0xE7FD6E2559370945, 0x6324DC5288E4889E};
    auto before = bitmap("spline-initial");
    Check(fingerprint(before) == initial, "BSpline initial drawing differs");
    unsigned i = 0;
    for (auto [x,y] : {std::pair{130,130}, std::pair{360,100},
                       std::pair{400,290}, std::pair{200,320},
                       std::pair{110,230}}) {
      click("left", lb, x, y);
      auto after = bitmap("spline-point" + std::to_string(++i));
      Check(std::count(after.begin(), after.end(), uint8_t(2)) >
                std::count(before.begin(), before.end(), uint8_t(2)),
            "BSpline did not mark a clicked control point");
      Check(fingerprint(after) == point_hashes[i - 1],
            "BSpline control points differ from the pinned guest");
      before = std::move(after);
    }
    click("right", rb, 300, 380);
    wait_text("PRESS A KEY");
    frames(4);
    auto drawn = bitmap("spline-drawn");
    Check(std::count(drawn.begin(), drawn.end(), uint8_t(4)) > 100 &&
              std::count(drawn.begin(), drawn.end(), uint8_t(1)) > 100,
          "BSpline did not draw both closed curves");
    auto hash = fingerprint(drawn);
    std::cout << "BSpline drawing " << std::hex << hash << std::dec << '\n';
    Check(hash == 0xFE26C3D4972FD4F0,
          "BSpline closed curves differ from the pinned guest");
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
      auto value = image_hash();
      for (unsigned i = 0; i < 30; i++) {
        std::this_thread::sleep_for(40ms);
        auto next = image_hash();
        if (next == value) {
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
      }
      throw std::runtime_error("TicTacToe graphics did not settle");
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
    wait_text("T:/Home>");
    Check(ReadPhysical<1>(vm, exception)[0] == 0x6B61657242,
          "TicTacToe exit did not catch Break");
    Check(!(ReadPhysical<1>(vm, flags)[0] & 0xC00),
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
  auto old_font = ReadPhysical<1>(vm, font_slot)[0];
  auto old_draw = ReadPhysical<1>(vm, draw_slot)[0];
  auto old_anim = ReadPhysical<1>(vm, anim_slot)[0];
  auto old_flags = ReadPhysical<1>(vm, flags_slot)[0] & 0x3800;
  auto old_window = ReadPhysical<4>(vm, window_slot);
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
  auto scroll = [&](const Cells &before, const char *button, int dx, int dy,
                    const char *name) {
    const size_t axis = dx ? 0 : 1;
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
        shifted = matches_shift(before, now, dx, dy);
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
  auto right = scroll(initial, "right", 4, 0, "char-right");
  auto down = scroll(right, "down", 0, 4, "char-down");
  auto left = scroll(down, "left", -4, 0, "char-left");
  auto up = scroll(left, "up", 0, -4, "char-up");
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
