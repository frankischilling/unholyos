#pragma once

static void CheckBootProbeOrder(const std::string &serial,
                                std::span<const char *const> paths)
{
  const auto module = serial.find("UnholyOS: compiler module ");
  const auto boot = serial.find(BOOT_MARKER);
  std::smatch initialized;
  Check(
      std::regex_search(
          serial, initialized,
          std::regex(
              R"(UnholyOS: text base 0x[0-9a-f]+, compiler run level (0x[0-9a-f]+)\r\n)")) &&
          std::stoull(initialized[1].str(), nullptr, 16) == 0x7FFF &&
          module != std::string::npos &&
          module < size_t(initialized.position()) && boot != std::string::npos,
      "Missing text probe initialization or startup report");
  size_t previous = initialized.position() + initialized.length();
  for (const auto *path : paths) {
    const auto start = std::string("UnholyOS: executing ") + path + "\r\n";
    const auto finish = std::string("UnholyOS: finished ") + path +
                        ", checks 0x0000000000000001\r\n";
    const auto begin = serial.find(start), end = serial.find(finish, begin);
    Check(begin != std::string::npos && end != std::string::npos &&
              previous <= begin && begin < end && end + finish.size() <= boot &&
              serial.find(start, begin + start.size()) == std::string::npos &&
              serial.find(finish, end + finish.size()) == std::string::npos,
          "Text probe did not run once in order between initialization and "
          "startup");
    previous = end + finish.size();
  }
}

static void CheckBootSourceProbe(const std::string &serial,
                                 const CTextProbe &probe, const fs::path &dir)
{
  const auto output = TextProbeOutput(serial, probe, probe.source);
  const char *paths[]{probe.source};
  CheckBootProbeOrder(serial, paths);
  std::ofstream file(dir / (std::string(probe.name) + "-native.txt"));
  file << output;
  file.close();
  Check(bool(file), "Could not record source probe output");
#ifdef UNHOLYOS_HEAP_DEBUG
  // The original probes read the owner at -16 and expect a 16-byte
  // header. DefineHeap checks both properties with the guest layout.
  static_assert(sizeof(CMemUsed)==48);
  std::string expected(probe.expected);
  auto replace=[&](std::string_view from,std::string_view to) {
    expected.replace(expected.find(from),from.size(),to);
  };
  if (std::string_view(probe.name)=="string-defines")
    replace("SD copy 1F","SD copy F");
  if (std::string_view(probe.name)=="color-conversions")
    replace("CC heap 24 0 7","CC heap 56 0 5");
#else
  const auto expected=probe.expected;
#endif
  if (output != expected)
    std::cerr << probe.source << " expected " << expected << "observed " << output;
  Check(output == expected, "Unexpected source probe output");
  std::cout << output;
}

static void CheckClassRecordRecovery(std::string_view serial)
{
  constexpr std::string_view prefix = "UnholyOS: class record recovery checks ";
  constexpr std::string_view expected =
      "UnholyOS: class record recovery checks 0x00000000000000ff\r\n";
  constexpr std::string_view source_finished =
      "UnholyOS: finished /ClassRecordsProbe.HC, checks 0x0000000000000001\r\n";
  const auto source = serial.find(source_finished);
  const auto recovery = serial.find(prefix), boot = serial.find(BOOT_MARKER);
  Check(source != std::string_view::npos &&
            recovery != std::string_view::npos &&
            boot != std::string_view::npos &&
            source + source_finished.size() <= recovery &&
            serial[recovery - 1] == '\n' &&
            serial.substr(recovery, expected.size()) == expected &&
            recovery + expected.size() <= boot &&
            serial.find(prefix, recovery + prefix.size()) ==
                std::string_view::npos,
        "Class record recovery did not complete once between the source probe "
        "and startup");
}

constexpr std::string_view assert_warning_output = "AW result 42\nAW DONE\n";
constexpr CTextProbe assert_warning_probes[]{
    {"assert-warning", "/AssertWarningProbe.HC", "/AssertWarningProbe.BIN.Z",
     "AW result ", "AW DONE", assert_warning_output}};

static void CheckAssertWarning(std::string_view serial)
{
  constexpr std::string_view warning =
      "&LexWarn &Lex &ExePutS &ExeFile WARNING: Assert Failed \"I64\" T:/AssertWarningProbe.HC,4 "
      "I64 AssertWarningValue(I64 value)\n";
  CheckProgramOutput(serial, "/AssertWarningProbe.HC",
                     std::string(warning) + std::string(assert_warning_output),
                     '1');
  CheckProgramOutput(serial, "/AssertWarningProbe.BIN.Z", assert_warning_output,
                     '1');
  constexpr std::string_view source_end =
      "UnholyOS: finished /AssertWarningProbe.HC, checks "
      "0x0000000000000001\r\n";
  constexpr std::string_view module_start =
      "UnholyOS: executing /AssertWarningProbe.BIN.Z\r\n";
  auto begin = serial.find(source_end);
  Check(begin != std::string_view::npos,
        "Missing assert warning source completion");
  begin += source_end.size();
  const auto end = serial.find(module_start, begin);
  Check(end != std::string_view::npos,
        "Missing assert warning module execution");
  const auto compiled=DiagnosticText(serial.substr(begin,end-begin));
  // The final #exe in ProbeHeaders.HH calls Lex again before PrsStreamBlk
  // returns. That call reads the first assertion in the next include.
  const std::regex expected(
      R"(&LexWarn &Lex PrsStreamBlk &Lex WARNING: Assert Failed "I64" T:/AssertWarningProbe\.HC,4 )"
      R"(I64 AssertWarningValue\(I64 value\)\nErrs:0 Warns:1 Code:[0-9A-F]+ Size:[0-9A-F]+\n)");
  Check(std::regex_match(compiled.begin(), compiled.end(), expected),
        "Assert warning AOT diagnostic or warning count differs");
}

static int TestCompilerDiagnostics(int argc, char **argv, std::string_view mode)
{
  const bool reference = mode.ends_with("-reference");
  auto diagnostic = CDesktopTest::CompilerDiagnostic;
  if (mode.starts_with("--menu-diagnostic"))
    diagnostic = CDesktopTest::MenuDiagnostic;
  else if (mode.starts_with("--extern-import-option"))
    diagnostic = CDesktopTest::ExternImportOption;
  else if (mode.starts_with("--aot-data-heap"))
    diagnostic = CDesktopTest::AOTDataHeap;
  else if (mode.starts_with("--aot-heap-static-init"))
    diagnostic = CDesktopTest::AOTHeapStaticInit;
  else if (mode.starts_with("--array-cast"))
    diagnostic = CDesktopTest::ArrayCast;
  else if (mode.starts_with("--top-statements"))
    diagnostic = CDesktopTest::TopStatements;
  else if (mode.starts_with("--mixed-chain"))
    diagnostic = CDesktopTest::MixedChain;
  else if (mode.starts_with("--compiler-warning"))
    diagnostic = CDesktopTest::CompilerWarning;
  else if (mode.starts_with("--compiler-parser-warning"))
    diagnostic = CDesktopTest::CompilerParserWarning;
  char path[] = "/tmp/unholyos-diagnostic-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const auto dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    if (diagnostic == CDesktopTest::MenuDiagnostic && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocTermProbe.HC", "DocTermProbe.HC");
    if (diagnostic == CDesktopTest::ExternImportOption && !reference)
      for (const auto *source : {"ExternImportOption.PRJ", "ExternImportOptionInvalid.HC"})
        VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / source, source);
    if (diagnostic == CDesktopTest::AOTDataHeap && !reference)
      for (const auto *source : {"HeapGlobals.PRJ", "HeapGlobalsInvalid.PRJ"})
        VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / source, source);
    if (diagnostic == CDesktopTest::AOTHeapStaticInit && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/HeapStaticInit.PRJ",
                            "HeapStaticInit.PRJ");
    if (diagnostic == CDesktopTest::ArrayCast && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ArrayCastProbe.HC",
                            "ArrayCastProbe.HC");
    if (diagnostic == CDesktopTest::TopStatements && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/TopStmt.HC", "TopStmt.HC");
    if (diagnostic == CDesktopTest::MixedChain && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/MixedChainProbe.HC",
                            "MixedChainProbe.HC");
    if (diagnostic == CDesktopTest::CompilerWarning && !reference)
      for (const auto *source : {"CompilerWarningProbe.HC", "ForwardTypeWarningProbe.HC",
                                 "HeaderWarningProbe.HC", "LocalWarningProbe.HC"})
        VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / source, source);
    if (diagnostic == CDesktopTest::CompilerParserWarning && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ParserWarningProbe.HC",
                            "ParserWarningProbe.HC");
    auto run = [&](const fs::path &capture, CDesktopTest test) {
      fs::create_directories(capture);
      const auto *accel=reference ? nullptr : std::getenv("FRAME_ACCEL");
      CTerminalBoot guest(argv[2],argv[3],capture,accel,reference);
      auto &vm=*guest.monitor;
      DriveCharacterGraphics(vm,capture,guest.Boot(),
                             reference, false, false, false, false, false,
                             false, false, false, {}, {}, 0x20000000, {},
                             CStockStartup::None, test);
      vm.Quit();
    };
    run(dir, diagnostic);
    if (diagnostic == CDesktopTest::CompilerDiagnostic)
      run(dir / "partial-cmp", CDesktopTest::CompilerCmpDiagnostic);
    else if (diagnostic == CDesktopTest::ExternImportOption)
      run(dir / "jit", CDesktopTest::ExternImportOptionJIT);
    else if (diagnostic == CDesktopTest::AOTDataHeap)
      run(dir / "invalid", CDesktopTest::AOTDataHeapInvalid);
    else if (diagnostic == CDesktopTest::CompilerWarning) {
      run(dir / "forward-types", CDesktopTest::CompilerForwardWarning);
      run(dir / "function-headers", CDesktopTest::CompilerHeaderWarning);
      run(dir / "local-variables", CDesktopTest::CompilerLocalWarning);
    }
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
