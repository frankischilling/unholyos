#pragma once

#include "TestDontProbe.hpp"

#include "TestStartOS.hpp"

constexpr std::string_view capture_probe_output =
    "&FileRead &GRRead &GRScrnCaptureRead &CaptureProbe "
    "ERROR: File not found: \"B:/CaptureProbeMissing.GR.Z\".\n"
    "capture probe 7F\n";

static void VerifyDirectoryProbes(std::string_view output)
{
  CheckProgramOutput(output,"/DirectoryProbe.HC",
      "RedSeaCd &Cd &DirectoryProbe &DirectoryCaller ERROR: File not found: \"NoSuchDir\".\n"
      "RedSeaCd &Cd &DirectoryProbe &DirectoryCaller ERROR: File not found: \"DirProbe\".\n"
      "Make Directory:DirProbe\n"
      "RedSeaCd &Cd &DirectoryProbe &DirectoryCaller ERROR: File not found: \"Sub\".\n"
      "Make Directory:Sub\nDirectory probe 1FF\n",'1');
  CheckProgramOutput(output,"/DirContextProbe.HC",
      "RedSeaCd &Cd &DirContextNew &DirContextProbe ERROR: File not found: \"DirScope\".\n"
      "Make Directory:DirScope\n"
      "RedSeaCd &Cd &DirContextNew &DirContextProbe ERROR: File not found: \"Nested\".\n"
      "Make Directory:Nested\n"
      "RedSeaCd &Cd &DirContextNew &DirContextProbe ERROR: File not found: \"Missing\".\n"
      "Dir context FF\n",'1');
}

static void VerifyFunctionDeclarations(std::string_view output)
{
  CheckProgramOutput(output,"/BootForwardArgs.HC",
      "UnusedExternWarning PrsFunJoin PrsFun PrsGlblVarLst WARNING: Unused extern 'FaCaller'\n"
      "Forward arguments 7 3 1042\n",'1');
  CheckProgramOutput(output,"/BootForwardArgs.BIN.Z","Forward arguments 7 3 1042\n",'1');
  CheckProgramOutput(output,"/BootPointerSig.HC","Pointer signatures FF\n",'1');
  CheckProgramOutput(output,"/BootPointerSig.BIN.Z","Pointer signatures 1\n",'1');
  CheckProgramOutput(output,"/BootRecordedSize.HC","Recorded sizes FF 28 0 DONE\n",'1');
  CheckProgramOutput(output,"/BootRecordedSize.BIN.Z","Recorded sizes 3F 28 DONE\n",'1');
}

static void CacheBootRAM(CMonitor &vm,const fs::path &dir)
{
  for (const auto &entry:ReadE820(vm))
    if (entry.type==1 && entry.base>=0x100000)
      vm.CacheStoppedRAM(dir,entry.base,entry.size);
}

static void VerifyGuestISO(const char *qemu, CMonitor &vm,
                           const fs::path &dir, const fs::path &source,
                           const fs::path &kernel, const char *memory,
                           const std::string &output)
{
  auto report=ProgramOutput(output,"/RedSeaISOProbe.HC",'1');
  constexpr std::string_view result="ISO probe 1 1 0 0 0\n";
  Check(report.ends_with(result),"Guest ISO builder result differed");
  report.remove_suffix(result.size());
  size_t copied=0;
  while (!report.empty()) {
    auto end=report.find('\n');
    Check(end!=std::string_view::npos,"Incomplete ISO copy diagnostic");
    auto line=report.substr(0,end);
    if (line.starts_with("Copying ")) {
      Check(line.find(" to Q:/")!=std::string_view::npos,
            "ISO copy did not target mounted writable image");
      copied++;
    } else
      Check(line.starts_with("Make Directory:"),"Unexpected ISO copy diagnostic");
    report.remove_prefix(end+1);
  }
  Check(copied>0,"Guest ISO builder did not copy through mounted image");
  auto image = CaptureGuestFile(vm, dir, output, "GuestBuild.ISO.C");
  auto media = VerifyMedia(image, kernel);
  auto original = VerifyMedia(source, kernel);
  VerifyCopiedTree(FileRead(source), original.root, FileRead(image), media.root);
  VerifyGuestDataISO(CaptureGuestFile(vm, dir, output, "GuestData.ISO.C"));
  // A paused VM still holds KVM. Release it before booting the guest DVD.
  vm.Quit();
  if (std::string_view(memory) == "512") {
    auto reboot = dir / "reboot";
    fs::create_directory(reboot);
    fs::path serial = reboot / "serial.log";
    const auto *accel=std::getenv("FRAME_ACCEL");
    CMonitor rebuilt(qemu,image,reboot,FrameMachine(accel),memory,false);
    rebuilt.Connect(accel);
    DriveStartupInput(rebuilt, serial);
    auto boot = rebuilt.Boot(serial);
    CheckProgramOutput(boot, "/DCProbe.HC", dc_output, '1');
    Check(boot.find("UnholyOS: depth buffer replacement 0x0000000000000001\r\n") !=
              std::string::npos,
          "Native depth buffer replacement did not reuse and reset its allocation");
    CheckProgramOutput(boot, "/BitmapDiffProbe.HC", "bitmap diff 7F E76D01B74919B2D4\n", '1');
    CheckProgramOutput(boot, "/CaptureProbe.HC", capture_probe_output, '1');
    CheckProgramOutput(boot, "/RasterProbe.HC", raster_output, '1');
    CheckProgramOutput(boot, "/Blot3Probe.HC", blot3_output, '1');
    CheckProgramOutput(boot, "/DepthSpansProbe.HC", depth_spans_output, '1');
    CheckProgramOutput(boot, "/MatrixProbe.HC", matrix_output, '1');
    CheckProgramOutput(boot, "/PenProbe.HC", pen_output, '1');
    CheckProgramOutput(boot, "/ArrowProbe.HC", arrow_output, '1');
    CheckProgramOutput(boot, "/ArcProbe.HC", arc_output, '1');
    CheckProgramOutput(boot, "/SplineProbe.HC", spline_output, '1');
    CheckProgramOutput(boot, "/CurveFlagsProbe.HC", curve_flags_output, '1');
    CheckProgramOutput(boot, "/FloodFillProbe.HC", flood_fill_output, '1');
    CheckProgramOutput(boot, "/SpriteFloodProbe.HC", sprite_flood_output, '1');
    CheckProgramOutput(boot, "/TaskSettingsProbe.HC", task_settings_output,
                       '1');
    CheckProgramOutput(boot, "/WinScrollProbe.HC", win_scroll_output, '1');
    CheckProgramOutput(boot, "/ScrollControlsProbe.HC", scroll_controls_output,
                       '1');
    CheckProgramOutput(boot, "/DocRefreshProbe.HC", doc_refresh_output, '1');
    CheckProgramOutput(boot, "/ViewAnglesProbe.HC", view_angles_output, '1');
    CheckProgramOutput(boot, "/MenuProbe.HC", menu_output, '1');
    CheckProgramOutput(boot, "/CursorProbe.HC", cursor_output, '1');
    CheckProgramOutput(boot, "/CursorExcept.HC", "cursor exception 1\n", '1');
    CheckProgramOutput(boot, "/FunctionPtrProbe.HC", function_ptr_output, '1');
    CheckProgramOutput(boot, "/FunctionPtrProbe.BIN.Z", function_ptr_output,
                       '1');
    CheckProgramOutput(boot, "/VariadicProbe.HC", variadic_output, '1');
    CheckProgramOutput(boot, "/VariadicProbe.BIN.Z", variadic_output, '1');
    CheckProgramOutput(boot, "/VariadicPtrProbe.HC", variadic_ptr_output, '1');
    CheckProgramOutput(boot, "/VariadicPtrProbe.BIN.Z", variadic_ptr_output, '1');
    VerifyFunctionDeclarations(boot);
    CheckProgramOutput(boot, "/DocFrame.HC", doc_frame_output, '1');
    CheckProgramOutput(boot, "/DocButton.HC", doc_button_output, '1');
    VerifyDirectoryProbes(boot);
    CheckProgramOutput(boot, "/FileStreamProbe.HC", "File stream probe 3FF\n", '1');
    CheckProgramOutput(boot, "/FileCopyProbe.HC", file_copy_output, '1');
    CheckProgramOutput(boot, "/Doc/QueueProbe.HC", "Queue probe FF\n", '1');
    CheckProgramOutput(boot, "/QueueProbe.BIN.Z", "Queue probe FF\n", '1');
    CheckProgramOutput(boot, "/MathHelpersProbe.HC", math_helpers_output, '1');
    CheckProgramOutput(boot, "/MathHelpersProbe.BIN.Z", math_helpers_output,
                       '1');
    CheckProgramOutput(boot,"/HeapLayoutProbe.HC","Heap layout 7 DONE\n",'1');
    CheckProgramOutput(boot,"/HeapLayoutProbe.BIN.Z","Heap layout 7 DONE\n",'1');
    CheckProgramOutput(boot, "/MusicPrecision.HC", music_precision_output, '1');
    CheckProgramOutput(boot, "/MusicPrecision.BIN.Z", music_precision_output, '1');
    CheckTextProbes(boot, string_probes);
    CheckProgramOutput(boot, "/FifoProbe.HC", "FIFO probe 1FF\n", '1');
    Check(boot.find("UnholyOS: FIFO heap cleanup 0x0000000000000001") !=
          std::string::npos, "FIFO allocations leaked");
    CheckTimeClockOutput(boot);
    CheckTextProbes(boot,file_operations_probes);
    CheckProgramOutput(boot, "/MemberMetaProbe.HC", "Member metadata 7F\n", '1');
    CheckProgramOutput(boot, "/ClassMeta.HC", class_meta_output, '1');
    CheckProgramOutput(boot, "/MemSetProbe.HC", "Memory set probe 3FF\n", '1');
    CheckProgramOutput(boot,"/DocShowFlagsProbe.HC","Doc flags 1BE 1BE 1BE 3FF 3 1BE F 1 -128 DONE\n",'1');
    CheckProgramOutput(boot, "/ClassReportProbe.HC", class_report_output, '1');
    CheckProgramOutput(boot, "/LastClassProbe.HC", last_class_output, '1');
    CheckProgramOutput(boot, "/LastClassProbe.BIN.Z", last_class_output, '1');
    CheckProgramOutput(boot, "/DateOffsetProbe.HC",
                       "date fraction EE4120D\n"
                       "date local 02/29/24 00:00:00 utc B47ECC0000000\n"
                       "date negative 02/29/24 00:00:00 utc B47ED40000000\n"
                       "Date offset 7FF\n", '1');
    CheckProgramOutput(boot, "/DocBinLinkProbe.HC", "Doc bin links 1F\n", '1');
    CheckProgramOutput(boot, "/SpriteProbe.HC", "sprite bitmap 12546 0 0 4\n",
                       '1');
    CheckProgramOutput(boot, "/DocCallback.HC", doc_callback_output, '1');
    CheckTry(boot);
    if (boot.find("UnholyOS: document callback propagation 0x0000000000000001") ==
        std::string::npos)
      throw std::runtime_error("DolDoc callback exception did not propagate");
    CheckProgramOutput(boot, "/ScreenProbe.HC", screen_output, '1');
    CheckFontText(boot);
    auto registers = StopAtIdle(rebuilt);
    rebuilt.ResetDeadline(60s);
    CacheBootRAM(rebuilt,reboot);
    const auto pml2=VerifyNativeBootStorage(boot);
    VerifyHandoff(rebuilt,boot,media,registers,true,pml2);
    VerifyBootDrive(rebuilt, boot, media, true, false);
    VerifyCompiler(rebuilt, reboot, boot, media, CBootPhase::Desktop,
                   ReadBootSymbols(rebuilt,&media.compiler),pml2);
    rebuilt.DropStoppedRAM();
    rebuilt.Command(R"({"execute":"cont"})");
    DriveUserTask(rebuilt, reboot, boot, true, false);
    rebuilt.Command(R"({"execute":"quit"})");
    fs::copy_file(image, source.parent_path() / "unholyos-guest-built.iso",
                  fs::copy_options::overwrite_existing);
  }
}

static void VerifyKernelMessages(const std::string &output,bool low,bool slave)
{
  static const std::regex banner(R"(TempleOS V5\.030\t[0-9]{2}/[0-9]{2}/[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}\n\n)");
  std::smatch match;
  Check(std::regex_search(output,match,banner),"Missing kernel version and compile time");
  const auto pos=match.position()+match.length();
  const auto irq=low?"!!! Requires 512Meg of RAM Memory !!!Enable IRQ's\n":
                     "Enable IRQ's\n";
  Check(std::string_view(output).substr(pos).starts_with(irq),"Wrong memory warning or IRQ message");
  auto next=[&output,start=size_t(pos)](std::string_view s) mutable {
    const auto p=output.find(s,start);
    if (p==output.npos)
      throw std::runtime_error("Missing boot message "+std::string(s));
    start=p+s.size();
  };
  next(" ATAPI Started Found\nDskChg(':');\n\nDefined Drives:\n");
  next("B REDSEA   RAM        0000 0000 00\n");
  next(slave?"T REDSEA   ATAPI      0170 0000 01\n":"T REDSEA   ATAPI      0170 0000 00\n");
  next("Home Dir:\"T:/Home\"\nMultiCore Start\n\n");
  next("Loading Compiler\n");
}

static void VerifyDVDSearch(std::string_view output,bool q35,bool slave)
{
  std::string expected;
  if (!q35)
    expected="Subcode:0x80 Bus:0x0 Dev:0x1 Fun:0x1\n";
  expected+="Port: 01F0,0000 Unit: 00   Nope\n"
            "Port: 01F0,0000 Unit: 01   Nope\n";
  if (q35)
    expected+="Port: 0170,0000 Unit: 00   Nope\n"
              "Port: 0170,0000 Unit: 01   Nope\n";
  else if (slave)
    expected+="Port: 0170,0000 Unit: 00   ATAPI Started NoRead NoRead Nope\n"
              "Port: 0170,0000 Unit: 01   ATAPI Started Found\n";
  else
    expected+="Port: 0170,0000 Unit: 00   ATAPI Started Found\n";
  Check(output.find(expected)!=std::string_view::npos,
        "DVD search messages differ from TempleOS");
}

static void TestBoot(const char *qemu, const fs::path &iso,
                     const fs::path &kernel, const char *machine,
                     const char *memory, uint32_t host_bridge,
                     bool hpet_enabled, bool secondary_slave = false,
                     bool startup = false,
                     CBootPhase phase = CBootPhase::Desktop,
                     const Bytes *modified_media = nullptr,
                     std::string_view failed_adam_source = {},
                     std::string_view expected_fix = {})
{
  const bool desktop = phase == CBootPhase::Desktop;
  auto media = VerifyMedia(iso, kernel,
                           modified_media ? phase : CBootPhase::Desktop,
                           !startup, modified_media);
  char path[] = "/tmp/unholyos-boot-XXXXXX";
  Check(mkdtemp(path), "Cannot create a temporary QEMU directory");
  fs::path dir = path, serial = dir / "serial.log", screen = dir / "screen.ppm";
  try {
    // Keep the explicit chipset, timer and IDE layouts for hardware tests.
    const bool plain=std::string_view(machine)=="pc" && !secondary_slave;
    const auto *accel=desktop && plain ? std::getenv("FRAME_ACCEL") : nullptr;
    CMonitor vm(qemu,iso,dir,accel?FrameMachine(accel):machine,memory,secondary_slave);
    vm.Connect(accel);
    // An empty master gets two seven-second reads before probing the slave.
    if (secondary_slave) vm.ResetDeadline(44s);
    if (std::string_view(machine)=="q35") {
      CheckDVDPrompt(vm,dir,DVD_PORT_PROMPT,"port.ppm");
      vm.Hmp("sendkey ret 35");
    }
    if (startup)
      DriveStartupInput(vm, serial);
    std::string output;
    if (desktop)
      output=vm.Boot(serial);
    else if (phase==CBootPhase::AdamSourceFailed) {
      // Some variants fail in the loader, others in LexExcept. Resume only
      // the latter and require rollback after G returns to the compiler.
      constexpr auto fix="!!! Type \"Fix;\" !!!"sv;
      const auto failure=CompilerFailureMarker(phase);
      output=vm.WaitSerial(serial,failure,0,0s,fix);
      size_t resumes=0;
      while (output.find(failure)==output.npos) {
        Check(output.find("Note: Still in boot phase.")<output.find(fix) &&
              output.find("Fault:0x32 Dbg")<output.find(fix) && ++resumes<=2,
              "Unexpected debugger entry in Adam startup");
        const auto after=ReadText(serial).rfind(fix)+fix.size();
        vm.WaitSerial(serial,">",after);
        // A queued Enter release owns a CJob on Adam's heap. Send it
        // after rollback or when the next debugger is waiting for input.
        ResumeStartupDebugger(vm,"G;",true);
        const auto resumed=vm.WaitSerial(serial,"Exit Dbg",after);
        output=vm.WaitSerial(serial,failure,after+resumed.find("Exit Dbg"),0s,fix);
        KeyboardKey(vm,"ret",false);
      }
      if (!expected_fix.empty())
        Check(resumes==1,"Expected one stop in LexExcept for the bad Adam declaration");
    } else
      output=vm.WaitSerial(serial,CompilerFailureMarker(phase));
    if (desktop) {
      Check(output.find("UnholyOS: native graphics setup 0x0000000000000001")!=output.npos,
            "The installed graphics initializer did not use the native implementation");
      WaitForOnceStartup(vm);
    }
    std::string registers = StopAtIdle(vm,true);
    vm.ResetDeadline(60s);
    if (!desktop) {
      output = ReadText(serial);
      if (std::string_view(machine)=="q35")
        Check(output.find(DVD_UNIT_PROMPT)==std::string::npos,
              "An empty port selection reached the unit prompt");
      Check(output.find(BOOT_MARKER) == std::string::npos &&
                output.find("UnholyOS: text base ") == std::string::npos,
            "Compiler failure reported completed startup");
    }
    for (auto marker : {COMPILER_FAILURE_MARKER, COMPILER_BIND_FAILURE_MARKER,
                         COMPILER_INIT_FAILURE_MARKER, ADAM_SOURCE_FAILURE_MARKER})
      Check((output.find(marker) != std::string::npos) ==
                (!desktop && marker == CompilerFailureMarker(phase)),
            "Compiler stopped at the wrong startup phase");
    if (phase == CBootPhase::AdamSourceFailed)
      Check(output.find("UnholyOS: Adam source ready") == std::string::npos &&
                output.find("UnholyOS: Adam source failed /Adam/" +
                            std::string(failed_adam_source) + "\r\n") != std::string::npos &&
                output.find("UnholyOS: Adam source rollback, code bytes 0x0000000000000000, data bytes 0x0000000000000000\r\n") != std::string::npos,
            "Failed Adam startup did not discard its private source namespace");
    if (!expected_fix.empty())
      Check(output.find("UnholyOS: Fix "+std::string(expected_fix)+"\r\n")!=output.npos,
            "Adam rollback lost the compiler's Fix location");
    if (failed_adam_source == "Gr/GrBitMap.HC")
      Check(output.find("ERROR:") == std::string::npos,
            "The fixed-argument GrVPrint must compile before binding fails");
    const auto pml2=VerifyNativeBootStorage(output);
    CacheBootRAM(vm,dir);
    uint64_t heap = VerifyHandoff(vm,output,media,registers,desktop,pml2);
    auto symbols=ReadBootSymbols(vm,&media.compiler);
    if (desktop) {
      symbols.maps=&media.native_maps;
      symbols.drive=char(ReadPhysical<1>(vm,symbols.exports.at("blkdev")+
                                        offsetof(CBlkDevGlbls,boot_drv_let))[0]);
    }
    if (desktop && !startup && std::string_view(memory)=="3072") {
      // Split the first word across two 64 KiB blocks in low RAM. QEMU's
      // byte reads go directly through xp, independent of the cache.
      constexpr uint64_t split=0x110000-3;
      std::array<uint64_t,3> words;
      Check(vm.ReadStoppedRAM(split,words),"Missing boot RAM across a block boundary");
      const auto bytes=ReadPhysical<sizeof(words)>(vm,split,'b');
      for (size_t i=0;i<bytes.size();i++)
        Check(bytes[i]==uint8_t(words[i/8]>>(8*(i%8))),"Stopped RAM differs from xp");
      Check(!vm.ReadStoppedRAM(0x100000-3,words) && !vm.ReadStoppedRAM(UINT64_MAX-3,words),
            "Stopped RAM admitted an uncached or wrapping address");
      for (const auto &[name,value]:symbols.exports)
        if (ReadBootExport(vm,name)!=(symbols.published.contains(name) ?
                                      symbols.published.at(name) : value))
          throw std::runtime_error("Hash lookup disagrees with boot export "+name);
      std::cout<<"Checked "<<symbols.exports.size()<<" boot exports by name\n";
    }
    if (phase == CBootPhase::AdamSourceFailed)
      for (const auto *slot :
           {"sprite_source_sizes", "gr_blot_source", "dc_diff_source",
            "gr_flood_fill_source", "gr_line_source", "gr_blot3_source"})
        Check(!ReadPhysical<1>(vm, symbols.exports.at(slot))[0],
              (std::string(slot) + " retained a discarded HolyC address")
                  .c_str());
    const auto compiler = VerifyCompiler(vm, dir, output, media, phase, symbols,pml2);
    if (!startup)
      VerifyFixedArea(vm,media,heap,registers,output,phase,
                      std::string_view(machine)!="q35",compiler,symbols);
    VerifyUncachedAlias(vm, output, pml2);
    VerifyKernelGlobals(vm, output);
    VerifyInterrupts(vm, output, registers, startup, desktop);
    VerifyClock(vm, output, host_bridge, hpet_enabled,
                desktop || phase==CBootPhase::AdamSourceFailed);
    VerifyDVDSearch(output,host_bridge==0x29C08086,secondary_slave);
    if (host_bridge!=0x29C08086)
      VerifyKernelMessages(output,false,secondary_slave);
    VerifyBootDrive(vm, output, media, host_bridge == 0x12378086,
                    secondary_slave);
    vm.DropStoppedRAM();

    if (startup) {
      Check(output.find("UnholyOS: opcode resource checks "
                        "0x0000000000000007\r\n") != std::string::npos,
            "Opcode resource first load, retry, or cache checks failed");
      CheckAssertWarning(output);
      CheckProgramOutput(output, "/DCProbe.HC", dc_output, '1');
      Check(output.find("UnholyOS: depth buffer replacement 0x0000000000000001\r\n") !=
                std::string::npos,
            "Native depth buffer replacement did not reuse and reset its allocation");
      CheckProgramOutput(output, "/BitmapDiffProbe.HC", "bitmap diff 7F E76D01B74919B2D4\n", '1');
      CheckProgramOutput(output, "/CaptureProbe.HC", capture_probe_output, '1');
      CheckProgramOutput(output, "/RasterProbe.HC", raster_output, '1');
      CheckProgramOutput(output, "/Blot3Probe.HC", blot3_output, '1');
      CheckProgramOutput(output, "/DepthSpansProbe.HC", depth_spans_output, '1');
      CheckProgramOutput(output, "/MatrixProbe.HC", matrix_output, '1');
      CheckProgramOutput(output, "/PenProbe.HC", pen_output, '1');
      CheckProgramOutput(output, "/ArrowProbe.HC", arrow_output, '1');
      CheckProgramOutput(output, "/ArcProbe.HC", arc_output, '1');
      CheckProgramOutput(output, "/SplineProbe.HC", spline_output, '1');
      CheckProgramOutput(output, "/CurveFlagsProbe.HC", curve_flags_output, '1');
      CheckProgramOutput(output, "/FloodFillProbe.HC", flood_fill_output, '1');
      CheckProgramOutput(output, "/SpriteFloodProbe.HC", sprite_flood_output, '1');
      CheckProgramOutput(output, "/TaskSettingsProbe.HC", task_settings_output,
                         '1');
      CheckProgramOutput(output, "/WinScrollProbe.HC", win_scroll_output, '1');
      CheckProgramOutput(output, "/ScrollControlsProbe.HC", scroll_controls_output,
                         '1');
      CheckProgramOutput(output, "/DocRefreshProbe.HC", doc_refresh_output, '1');
      CheckProgramOutput(output, "/ViewAnglesProbe.HC", view_angles_output, '1');
      CheckProgramOutput(output, "/MenuProbe.HC", menu_output, '1');
      CheckProgramOutput(output, "/CursorProbe.HC", cursor_output, '1');
      CheckProgramOutput(output, "/CursorExcept.HC", "cursor exception 1\n",
                         '1');
      CheckProgramOutput(output, "/FunctionPtrProbe.HC", function_ptr_output,
                         '1');
      CheckProgramOutput(output, "/FunctionPtrProbe.BIN.Z", function_ptr_output,
                         '1');
      CheckProgramOutput(output, "/VariadicProbe.HC", variadic_output, '1');
      CheckProgramOutput(output, "/VariadicProbe.BIN.Z", variadic_output, '1');
      CheckProgramOutput(output, "/VariadicPtrProbe.HC", variadic_ptr_output, '1');
      CheckProgramOutput(output, "/VariadicPtrProbe.BIN.Z", variadic_ptr_output,
                         '1');
      VerifyFunctionDeclarations(output);
      CheckProgramOutput(output, "/DocFrame.HC", doc_frame_output, '1');
      CheckProgramOutput(output, "/DocButton.HC", doc_button_output, '1');
      VerifyDirectoryProbes(output);
      CheckProgramOutput(output, "/FileStreamProbe.HC", "File stream probe 3FF\n",
                         '1');
      CheckProgramOutput(output, "/FileCopyProbe.HC", file_copy_output, '1');
      CheckProgramOutput(output, "/Doc/QueueProbe.HC", "Queue probe FF\n", '1');
      CheckProgramOutput(output, "/QueueProbe.BIN.Z", "Queue probe FF\n", '1');
      CheckProgramOutput(output, "/MathHelpersProbe.HC", math_helpers_output,
                         '1');
      CheckProgramOutput(output, "/MathHelpersProbe.BIN.Z", math_helpers_output,
                         '1');
      CheckProgramOutput(output,"/HeapLayoutProbe.HC","Heap layout 7 DONE\n",'1');
      CheckProgramOutput(output,"/HeapLayoutProbe.BIN.Z","Heap layout 7 DONE\n",'1');
      CheckProgramOutput(output, "/MusicPrecision.HC", music_precision_output,
                         '1');
      CheckProgramOutput(output, "/MusicPrecision.BIN.Z", music_precision_output,
                         '1');
      CheckTextProbes(output, string_probes);
      CheckProgramOutput(output, "/FifoProbe.HC", "FIFO probe 1FF\n", '1');
      Check(output.find("UnholyOS: FIFO heap cleanup 0x0000000000000001") !=
            std::string::npos, "FIFO allocations leaked");
      CheckTimeClockOutput(output);
      CheckTextProbes(output,file_operations_probes);
      CheckProgramOutput(output, "/MemberMetaProbe.HC", "Member metadata 7F\n", '1');
      CheckProgramOutput(output, "/ClassMeta.HC", class_meta_output, '1');
      CheckProgramOutput(output, "/MemSetProbe.HC", "Memory set probe 3FF\n", '1');
      CheckProgramOutput(output,"/DocShowFlagsProbe.HC","Doc flags 1BE 1BE 1BE 3FF 3 1BE F 1 -128 DONE\n",'1');
      CheckProgramOutput(output, "/ClassReportProbe.HC", class_report_output, '1');
      CheckProgramOutput(output, "/LastClassProbe.HC", last_class_output, '1');
      CheckProgramOutput(output, "/LastClassProbe.BIN.Z", last_class_output, '1');
      CheckProgramOutput(output, "/DateOffsetProbe.HC",
                         "date fraction EE4120D\n"
                         "date local 02/29/24 00:00:00 utc B47ECC0000000\n"
                         "date negative 02/29/24 00:00:00 utc B47ED40000000\n"
                         "Date offset 7FF\n", '1');
      CheckProgramOutput(output, "/DocBinLinkProbe.HC", "Doc bin links 1F\n",
                         '1');
      CheckProgramOutput(output, "/SpriteProbe.HC", "sprite bitmap 12546 0 0 4\n",
                         '1');
      CheckProgramOutput(output, "/DocCallback.HC", doc_callback_output, '1');
      CheckTry(output);
      if (output.find("UnholyOS: document callback propagation 0x0000000000000001") ==
          std::string::npos)
        throw std::runtime_error("DolDoc callback exception did not propagate");
      CheckProgramOutput(output, "/ScreenProbe.HC", screen_output, '1');
      CheckFontText(output);
      CheckProgramOutput(output, "/PaletteProbe.HC",
                         "palette focus exit 7 AAAA00000000 AAAA00000000 0 1\n"
                         "palette exit teardown 1 3 1\n"
                         "palette exit flush 0 1\n"
                         "palette tables 8 AAAA55550000 777777777777 12 BROWN LTRED\n"
                         "palette start 0 AAAA55550000 FFFFFFFFFFFF\n"
                         "palette gray 16 75D675D675D6\n"
                         "palette channels CF3C 5555 1040 0\n"
                         "palette yellow FFFFFFFF0000\n"
                         "palette restored FFFFFFFFFFFF AAAA\n", '1');
      CheckProgramOutput(output, "/MouseProbe.HC",
                         "mouse update 639 199 -3 79 24 1 0 5\n"
                         "mouse ready 168 131 80 1 1 4\n"
                         "mouse msg 4 170 154 0 0\n"
                         "mouse msg 5 170 154 1 0\n"
                         "mouse msg 6 170 154 0 0\n"
                         "mouse msg 9 170 154 0 1\n"
                         "mouse msg 10 170 154 0 0\n"
                         "mouse wheel ready\n"
                         "mouse wheel -1\n"
                         "mouse wheel back\n"
                         "mouse irq 1\n"
                         "mouse snap 168 152 171 157\n"
                         "mouse double ready\n"
                         "mouse double 7 160 160\n"
                         "mouse double 8 160 160\n", '1');
      CheckProgramOutput(output, "/MouseOverlapProbe.HC", "Mouse overlap F DONE\n", '1');
      CheckProgramOutput(output, "/WinDerivedPassProbe.HC", "Win derived pass 7 DONE\n", '1');
      CheckProgramOutput(output, "/WinInputCycleProbe.HC", "Input cycle 1F DONE\n", '1');
      CheckProgramOutput(output, "/KeyboardProbe.HC",
                         "kbd map 21E 41E 33 0 130\n"
                         "kbd empty 0\n"
                         "kbd wait key\n"
                         "kbd key 0 000000C800000048\n"
                         "kbd wait char\n"
                         "kbd char 65 0000021E0000021E\n"
                         "kbd irq 1\n", '1');
      constexpr std::string_view msg_loop =
          "CMD:02 ARG1:00000062 ARG2:0000003000000030\n"
          "CMD:03 ARG1:00000062 ARG2:0000013000000130\n"
          "CMD:02 ARG1:00000000 ARG2:0000022A0000022A\n"
          "CMD:02 ARG1:00000043 ARG2:0000022E0000022E\n"
          "CMD:03 ARG1:00000043 ARG2:0000032E0000032E\n"
          "CMD:03 ARG1:00000000 ARG2:0000012A0000012A\n"
          "CMD:02 ARG1:00000000 ARG2:000000CD0000004D\n"
          "CMD:03 ARG1:00000000 ARG2:000001CD0000014D\n"
          "CMD:02 ARG1:00000000 ARG2:0000003A0000003A\n"
          "CMD:03 ARG1:00000000 ARG2:0000113A0000113A\n"
          "CMD:03 ARG1:00000000 ARG2:0000117A0000117A\n"
          "CMD:03 ARG1:00000000 ARG2:0000117A0000117A\n"
          "CMD:02 ARG1:00000044 ARG2:0000102000001020\n"
          "CMD:03 ARG1:00000044 ARG2:0000112000001120\n"
          "CMD:02 ARG1:00000000 ARG2:0000103A0000103A\n"
          "CMD:03 ARG1:00000000 ARG2:0000013A0000013A\n"
          "CMD:03 ARG1:00000000 ARG2:0000017A0000017A\n"
          "CMD:03 ARG1:00000000 ARG2:0000017A0000017A\n"
          "CMD:02 ARG1:00000064 ARG2:0000002000000020\n"
          "CMD:03 ARG1:00000064 ARG2:0000012000000120\n"
          "CMD:02 ARG1:0000001B ARG2:0000000100000001\n";
      Check(output.find(msg_loop) != std::string::npos &&
                output.find("UnholyOS: finished /MsgLoop.HC, checks "
                            "0x0000000000000001") != std::string::npos,
            "The original message loop did not match TempleOS");
      Check(output.find("StartOS.HC size 0x0000000000000486, hash "
                        "0x68b531597d446b26") != std::string::npos,
            "The guest did not expand StartOS.HC.Z to the expected source");
      Check(output.find("source lexer 0x8676a65fcd40fc3d, "
                        "lexer flags 0xbf6dea4d260e4444") != std::string::npos,
            "The source lexer token stream differed from TempleOS");
      Check(output.find("source directives 0x488c2a2299a5649f "
                        "0x3c00b321bf773ea3, heap 0x0000000000000001, "
                        "symbols 0x0000000000000001") != std::string::npos,
            "The compiler source directive probe did not match TempleOS");
      Check(output.find("DolDoc source 0x5bdc53a30085a3c4, "
                        "text 0x22cc259f6558ab8f, sprite 0xc37e51fd8b8a58ba, "
                        "heap 0x0000000000000001") != std::string::npos,
            "The DolDoc source probe did not match TempleOS");
      Check(output.find("AOT constants 0x00000000000fffff")!=std::string::npos,
            "The early compiler lost an AOT constant or accepted a global");
      Check(output.find("native expressions 0x000000000000002a, "
                        "hash 0x452a7a6d75541fd2, heap 0x0000000000000001, "
                        "rejected 0x0000000000000001\r\n"
                        "UnholyOS: Fix FL:/ExpressionProbe.HC,21\r\n") != std::string::npos &&
                output.find(R"($RED$$BK,1$WARNING:$FG$$BK,0$ Assert Failed "INT:1" )"
                            "/ExpressionProbe.HC,21 1 + 2 * 3;") != std::string::npos,
            "The native expression probe did not match TempleOS");
      Check(output.find("native functions 0x000000000000001b, hash "
                        "0x6ebe7d79f6232350, checks "
                        "0x000000000000000f\r\n"
                        "UnholyOS: Fix FL:~/Tmp.DD.Z,1\r\n") != std::string::npos,
            "The native HolyC function results or stack ABI differed");
      for (const char *message:{
          R"(Expecting type at "y" ~/Tmp.DD.Z,1 I64 Invalid(I64 x, y))",
          "&LexExcept PrsStmt PrsStmt PrsFun $LTRED$$BK,1$ERROR:$FG$$BK,0$ "
          R"(Duplicate goto label at "lc_d" ~/Tmp.DD.Z,1 I64 Invalid())",
          "&LexExcept PrsStmt PrsWhile PrsStmt $LTRED$$BK,1$ERROR:$FG$$BK,0$ "
          R"(Expecting identifier at "INT:8" ~/Tmp.DD.Z,1 I64 Invalid())",
          "COCDel COCCompile PrsFun PrsGlblVarLst $RED$$BK,1$WARNING:$FG$$BK,0$ "
          "Unused label unused2",
          "COCDel COCCompile PrsFun PrsGlblVarLst $LTRED$$BK,1$ERROR:$FG$$BK,0$ "
          "Undefined goto label missing2",
          "&LexExcept COCDel COCCompile PrsFun $LTRED$$BK,1$ERROR:$FG$$BK,0$ "
          R"(Undefined goto label at "T:0" ~/Tmp.DD.Z,1 I64 Invalid(I64 n))",
          R"(Expecting ',' at "INT:2" ~/Tmp.DD.Z,1 Min(1 2);)",
          R"(Missing ')' at "," ~/Tmp.DD.Z,1 Max(1,2,3);)",
          R"(Expecting ',' at "INT:3" ~/Tmp.DD.Z,1 Print(0 3);)",
          R"(Missing ')' at "INT:4" ~/Tmp.DD.Z,1 Print(0,1 4);)",
          R"(No arrays in fun args at "[" ~/Tmp.DD.Z,1 U0 Invalid(I64 a[2]){})",
          R"(No arrays in fun args at "[" ~/Tmp.DD.Z,1 U0 Invalid(I64 (*f)(U8 a[3])){})",
          R"(Expecting ',' at "INT:5" ~/Tmp.DD.Z,1 U0 Invalid(){I64 (*f)(I64,I64);f(1 5);})",
          R"(Expecting identifier at "INT:7" ~/Tmp.DD.Z,1 U0 Invalid(I64 7){})",
          R"(Missing ';' at"y" ~/Tmp.DD.Z,1 U0 Invalid(I64 x y){})",
          R"(Expecting '*' at "f" ~/Tmp.DD.Z,1 U0 Invalid(I64 (f)){})",
          R"(Missing ')' at "(" ~/Tmp.DD.Z,1 U0 Invalid(I64 (*f()){})",
          "Expecting '(' at \")\" ~/Tmp.DD.Z,1 U0 Invalid(I64 (*f)){}"})
        Check(output.find(message)!=std::string::npos,message);
      constexpr std::string_view print_output =
          "123.45679M\n12.345000K\n123456.79K\n12.345000K\n\n"
          "With the ',' flag:\n123,456.8K\n 12.345,0K\n\n"
          "Floating Point:\n1.2345678900000m\n12.345000000000K\n"
          "        1234.57\xe6\n 12345000000.00\xe6\n\n"
          "xxxxxxxxxxxxxxxxxxxxxxxxx\nyyyyyyyyyyyyyyyyyyyyyyyyy\nzzzz\n\n";
      CheckProgramOutput(output, "/Print.HC", print_output, '1');
      CheckProgramOutput(output, "/PrintSourceProbe.HC",
                         "join ab 1 2  -2.50\nparen 7 kept %\nraw B\n"
                         "100% raw\norder 21\n");
      CheckProgramOutput(output, "/StreamProbe.HC",
                         "load 1 0\nstream 87 77 11 46\n", '1');
      Check(output.find("source file result 0x00000000000000a4") !=
                    std::string::npos &&
                output.find("stream checks 0x000000000000000f") !=
                    std::string::npos,
            "The source file result or compile-time stream cleanup failed");
      Check(output.find("range label checks 0x000000000000001f")!=std::string::npos,
            "Range labels used the wrong buffer, lost digits or leaked storage");
      CheckProgramOutput(output, "/MemoryProbe.HC",
                         "grid 12 -280 2 1100000\nptr 2 2 24 8\n"
                         "local 5492 narrow 255\nbyte -1 187 255 -1\n"
                         "cast 0123456789ABCDF1 -15 CDF1 3FF0000000000000\n"
                         "text ABC B byte -1\n", '1');
      CheckProgramOutput(output, "/SubIntAccess.HC",
                         "q\t\t=FEDCBA9876543210\nq.i16[2]\t=FFFFFFFFFFFFBA98\n"
                         "q.u8[5]\t\t=00000000000000BA\n"
                         "q.i32[1].u8[2]\t=00000000000000DC\n"
                         "q.i32[0].i8[1]\t=0000000000000032\n", '1');
      Check(output.find("memory type checks 0x000000000000000f") !=
                std::string::npos,
            "Typed memory declarations, result types, or heap cleanup failed");
      CheckProgramOutput(output, "/AggregateProbe.HC",
                         "node 9 1 -3 7\nclass 9 1 11 9 127\n"
                         "union 6 1 5 5678 EF B2 A1B2\n"
                         "init 12 1 12 18 one two\narray 24 60 4 hi!\n"
                         "omitted 0 0\nlocal 274 static 33\nstatic 34\n", '1');
      Check(output.find("aggregate checks 0x000000000000000f") !=
                std::string::npos,
            "Class initialization, forward declaration, or cleanup failed");
      CheckProgramOutput(output, "/CompoundProbe.HC",
                         "alias 33\norder 12 store 33\nchain 29\nmath 29 15 1\n"
                         "byte -127\nbyte store -127 shift 60\n"
                         "bits BC\nbits B0\nbits A2\nbits 288\nbits store 88\n"
                         "pointer 13\npointer 33\nfloat 15.00\nfloat 2.25\n"
                         "float 1.12\nmixed 27\nsigned shift -2\n"
                         "signed divide -5\nfloat shift 4\nfloat bits -1.00\n"
                         "narrow runtime 129\nnarrow store -127\n", '1');
      Check(output.find("compound checks 0x0000000000000001") !=
                std::string::npos,
            "Invalid compound assignment published a symbol or leaked memory");
      Check(output.find("Unresolved Reference:LoadProbe") != std::string::npos,
            "The caller import was not deferred");
      Check(output.find("TOSB probe 0x0000000000000028, caller "
                        "0x000000000000001c, relocated 0x0000000000000001, "
                        "aligned 0x0000000000000001, kernel copy "
                        "0x0000000000000001, heap value "
                        "0x0000000000000028") != std::string::npos,
            "The guest did not run both native TOSB fixtures");
      // The archived binaries use MSize2 and DocSize totals from the
      // default layout. HeapLayoutProbe repeats all three checks above.
      const bool stock_headers=sizeof(CMemUsed)==16;
      Check(output.find(stock_headers ? "UnholyOS: runtime probe 0x00000000000000ff\r\n" :
                                        "UnholyOS: runtime probe 0x00000000000000fe\r\n")!=
            std::string::npos,"Unexpected RuntimeProbe.BIN result");
      Check(output.find("file probe 0x000000000000007f") != std::string::npos,
            "The native HolyC file probe did not pass all checks");
      Check(output.find("write probe 0x000000000000007f") != std::string::npos,
            "The native HolyC file-write probe did not pass all checks");
      Check(output.find("exception probe 0x000000000000007f") !=
                    std::string::npos &&
                std::regex_search(output,std::regex(
                    R"(Except:Print:ProbePutExcept\+0x[0-9A-F]+:ProbeExceptAll\+0x[0-9A-F]+:ExceptProbeResult\+0x[0-9A-F]+:)")) &&
                output.find("Except:Leaf:") == std::string::npos,
            "The native HolyC exception probe did not pass all checks");
      Check(
          output.find("format probe 0x00000000000001ff") != std::string::npos &&
              output.find("FORMAT-PRINT abc:29\nTAB\n") != std::string::npos &&
              output.find("$LTRED$$BK,1$ERROR:$FG$$BK,0$ FORMAT-ERR 7E\n") != std::string::npos &&
              output.find("$RED$$BK,1$WARNING:$FG$$BK,0$ FORMAT-WARN xy\n") != std::string::npos &&
              output.find(
                  "$LTRED$$BK,1$ERROR:$FG$$BK,0$ Undefined Define: 'ST_FORMAT_PROBE_MISSING'.\n") !=
                  std::string::npos &&
              output.find("FORMAT-SILENT") == std::string::npos &&
              output.find("SILENT!") == std::string::npos,
          "The native HolyC formatter probe did not pass all checks");
      Check(output.find("hash probe 0x000000000000003f") != std::string::npos &&
                output.find("Unresolved Reference:HashTargetFn") !=
                    std::string::npos &&
                output.find("Unresolved Reference:HashTargetVar") !=
                    std::string::npos &&
                output.find("UnholyOS: typed imports resolved") !=
                    std::string::npos,
            "The native HolyC symbol probe did not pass all checks");
      Check(output.find(stock_headers ? "UnholyOS: document probe 0x000000000000007f\r\n" :
                                        "UnholyOS: document probe 0x000000000000007c\r\n") !=
                    std::string::npos &&
                output.find("DOC-LINE\n") != std::string::npos,
            "Unexpected DocProbe.BIN result");
      Check(output.find("compiler runtime probe 0x000000000000003f") !=
                    std::string::npos &&
                output.find("RAW-LOCATION.HC,0027\n") != std::string::npos,
            "The native HolyC compiler runtime probe did not pass all checks");
      auto isolated = output.find("UnholyOS: AOT symbols isolated");
      Check(output.find("cmp compile 0\n") != std::string::npos &&
                output.find("cmp reject 2\n") != std::string::npos &&
                output.find("cmp print 0\n") != std::string::npos &&
                isolated != std::string::npos &&
                output.find("UnholyOS: AOT source map") != std::string::npos &&
                output.find("$LK,\"CmpProbeSum\",A=\"FL:::/CmpProbe.PRJ.Z,") !=
                    std::string::npos &&
                output.find("cmp module 32 ready\n") != std::string::npos &&
                output.find("cmp module 32 ready\n") > isolated &&
                output.find("UnholyOS: AOT result 0x0000000000000020") !=
                    std::string::npos,
            "Guest Cmp failed to build or load the HolyC module");
      CheckProgramOutput(output, "/CmpPrint.BIN.Z", print_output, '1');
      if (std::string_view(memory) == "512")
        fs::copy_file(CaptureGuestFile(vm, dir, output, "CmpOutput.BIN.Z"),
                      iso.parent_path() / "CmpOutput.BIN.Z",
                      fs::copy_options::overwrite_existing);
      Check(output.find("native link build 0 0\n") != std::string::npos &&
                output.find("Unresolved Reference:NativeLinkAdd") !=
                    std::string::npos &&
                output.find("Unresolved Reference:NativeLinkBias") !=
                    std::string::npos &&
                output.find("native link 34\n") != std::string::npos &&
                output.find("native late build 0\n") != std::string::npos &&
                output.find("Unresolved Reference:NativeLateFn") !=
                    std::string::npos &&
                output.find("Unresolved Reference:NativeLateData") !=
                    std::string::npos &&
                output.find("native late 34\n") != std::string::npos &&
                output.find("UnholyOS: AOT system alias matched") !=
                    std::string::npos &&
                output.find("UnholyOS: extern and import rejection matched") !=
                    std::string::npos,
            "Guest-built imports or extern declarations failed to link");
      CheckProgramOutput(output, "/ImportExtern.HC",
                         "native extern 15 34 49\nnative extern date 1\n"
                         "UnusedExternWarning PrsFunJoin PrsFun PrsGlblVarLst WARNING: "
                         "Unused extern 'NativeLateFn'\n"
                         "PrsGlblVarLst PrsStmt &LexStmt2Bin &ExeCmdLine WARNING: "
                         "Unused extern 'NativeLateData'\n", '1');
      if (std::string_view(memory) == "512")
        for (auto *name : {"ImportCaller.BIN.Z", "ImportProvider.BIN.Z"})
          fs::copy_file(CaptureGuestFile(vm, dir, output, name),
                        iso.parent_path() / name,
                        fs::copy_options::overwrite_existing);
      Check(output.find("asm scope 0 1\n")!=std::string::npos &&
                output.find("Unresolved Reference:INLINE_ASM_ADD\n")!=std::string::npos &&
                output.find("Undefined goto label from_asm\n")!=std::string::npos,
            "AOT assembly shared labels across blocks or with a HolyC goto");
      Check(
          output.find("asm build 0 0 0 0 0 0 0\n") != std::string::npos &&
              output.find("UnholyOS: asm rejected unresolved local") !=
                  std::string::npos &&
              output.find("UnholyOS: asm opcode modes and alignment matched") !=
                  std::string::npos,
          "Guest assembly build, label cleanup, or opcode check failed");
      CheckProgramOutput(output, "/DivByHand.HC", "123456/10=12345\n", '1');
      CheckProgramOutput(output, "/AsmHelloWorld.HC",
                         "0A Hello World\n09 Hello World\n08 Hello World\n"
                         "07 Hello World\n06 Hello World\n05 Hello World\n"
                         "04 Hello World\n03 Hello World\n02 Hello World\n"
                         "01 Hello World\n", '1');
      CheckProgramOutput(output, "/MulByHand.HC",
                         "2*7   =0xE\n100*10=0x3E8\n"
                         "0x0123466789ABCDEF*0x1000001=0x000000000001234568ACF13578ABCDEF\n", '1');
      CheckProgramOutput(output, "/PutDec.HC", "122333221\n", '1');
      CheckProgramOutput(
          output, "/AsmAndC3.HC",
          "Meaning of life:42\nMeaning of life:42\nMeaning of life:42\n", '1');
      CheckProgramOutput(output, "/InlineAsmProbe.HC",
                         "inline import\ninline asm 42\ninline counters 1\n",
                         '1');
      CheckProgramOutput(output, "/InlineAsmAOT.BIN.Z",
                         "inline import\ninline asm 42\ninline counters 1\n",
                         '1');
      Check(
          output.find("UnholyOS: goto rejected missing and duplicate labels") !=
              std::string::npos,
          "Compiler accepted an invalid goto label");
      CheckProgramOutput(output, "/GotoProbe.HC", "goto 42 5\n", '1');
      CheckProgramOutput(output, "/GotoAOT.BIN.Z", "goto 42 5\n", '1');
      Check(output.find("UnholyOS: opcode table mode bytes matched") !=
                std::string::npos,
            "Opcode table emitted unexpected mode prefixes");
      std::ostringstream buzz_fizz;
      buzz_fizz << std::hex << std::uppercase << std::setfill('0');
      for (unsigned n = 1; n <= 100; n++) {
        buzz_fizz << std::setw(16) << n << ' ';
        if (n % 6 == 0)
          buzz_fizz << "FIZZ ";
        if (n % 7 == 0)
          buzz_fizz << "BUZZ ";
        buzz_fizz << '\n';
      }
      CheckProgramOutput(output, "/BuzzFizz.HC", buzz_fizz.str(), '1');
      CheckProgramOutput(output, "/OpcodeProbe.HC", "opcode table 42 2 2 42\n",
                         '1');
      CheckProgramOutput(output, "/OpcodeProbe.BIN.Z",
                         "opcode table 42 2 2 42\n", '1');
      for (const char *msg :
           {"UnholyOS: JIT branch values and bytes matched",
            "UnholyOS: AOT branch values and bytes matched",
            "UnholyOS: short and near branch imports matched",
            "UnholyOS: short branches rejected out-of-range targets",
            "Branch out of range at line:"})
        Check(output.find(msg) != std::string::npos,
              "Assembly branch values, bytes, or range checks differed");
      constexpr std::string_view listing =
          "                        00000000 _ASM_LIST_VALUES::\n"
          "B8 0000002A             00000000 \tMOV RAX,42\n"
          "                        00000000   RET\n"
          "C3                      00000005 \n"
          "                        00000005   // Values use both byte and "
          "scalar columns.\n"
          "AB 00                   00000006   DU8 0xAB,0;\n"
          "34 12                   00000008   DU16 0x1234;\n"
          "11223344                0000000A   DU32 0x11223344;\n"
          "1122334455667788        0000000E   DU64 0x1122334455667788;\n"
          "                        0000000E   NOLIST\n"
          "                        00000017 _ASM_LIST_TAIL::\n"
          "90 90 90 90 90 90 90 90 \n"
          "90 90                   00000017   DU8 10 DUP (0x90);\n"
          "EB DD                   00000021   JMP @@done\n"
          "00                      00000023   DU8 0;\n"
          "                        00000024 @@done:\n"
          "                        00000024   RET\n"
          "C3 ";
      CheckProgramOutput(output, "/AsmListingProbe.HC", listing, '1');
      auto cmp_listing = "UnholyOS: executing listing Cmp\r\n" +
                         std::string(listing) + "Errs:0 Warns:0 ";
      Check(output.find(cmp_listing) != std::string::npos &&
                output.find("UnholyOS: listed module returned 42") !=
                    std::string::npos,
            "DolDoc assembly listing or the loaded code differed");
      CheckProgramOutput(
          output, "/AsmListingScope.HC",
          "44 33 22 11             0000FFFC   DU32 0x11223344;\n"
          "1122334455667788        00010000   DU64 0x1122334455667788;\n"
          "                        00010000   NOLIST\n"
          "90 B8 0000002F             00000000     MOV RAX,47\n"
          "                        00000000     NOP\n"
          "90                      00000005     NOLIST\n"
          "inline listing 47\n",
          '1');
      CheckProgramOutput(output, "/SoundProbe.HC",
                         "sound notes 0000000000000000 407B800000000000 "
                         "407EDE22007F791A 4029F4E00A91D08E\n"
                         "sound keys 0 60 60 1 127\n",
                         '1');
      for (const char *msg :
           {"UnholyOS: beeps completed and stopped",
            "UnholyOS: speaker gate, mute and reset matched",
            "UnholyOS: sound event queue and default format matched"})
        Check(output.find(msg) != std::string::npos,
              "The speaker, timing, or sound event recording failed");
      VerifyAU(vm, dir, output);
      VerifyMusic(vm, dir, output);
      CheckProgramOutput(output, "/FixedAsm.HC", "fixed jit 1 42\n", '1');
      CheckProgramOutput(output, "/FixedImage.BIN", "fixed load 42\n", '1');
      Check(output.find("UnholyOS: invalid ORG left the destination intact") !=
                std::string::npos,
            "Invalid ORG modified its destination or published a symbol");
      Check(output.find(
                "UnholyOS: BINFILE checked missing file and terminator") !=
                std::string::npos,
            "BINFILE missing-file or terminator behavior changed");
      Check(
          output.find(
              "UnholyOS: rejected malformed fixed image before copying") !=
              std::string::npos,
          "Invalid fixed image modified its destination or published a symbol");
      auto dup=output.find("Duplicate case at ",output.find("switch build 0\n"));
      auto rejected=output.find("UnholyOS: switch rejected duplicate case",dup);
      auto pos=rejected;
      for (int i=0;i<3 && pos!=std::string::npos;i++)
        pos=output.find("switch range error at ",pos+1);
      Check(output.find("UnholyOS: switch rejected oversized and empty ranges",pos)!=std::string::npos,
            "Missing switch build, duplicate case or range error report");
      CheckProgramOutput(output, "/NullCase.HC",
                         "Zero\nOne\nTwo\nThree\nTen\nEleven\n", '1');
      CheckProgramOutput(output, "/SubSwitch.HC",
                         "Zero [One] Two [Three] Four [Five] \n", '1');
      for (const char *name : {"/SwitchProbe.HC", "/SwitchProbe.BIN.Z"})
        CheckProgramOutput(output, name, "switch 12 2 -1 99 17 34\n", '1');
      for (const char *name : {"/SchedulerProbe.HC", "/SchedulerProbe.BIN.Z"})
        CheckProgramOutput(output, name, "sched 1234 1 1 1 1\n", '1');
      for (const char *name : {"/JobProbe.HC", "/JobProbe.BIN.Z"})
        CheckProgramOutput(output, name,
                           "jobs masks 2 65 3 30 0 0 0\n"
                           "jobs result 42 47 1 77 22\n"
                           "jobs servant 93 0\n", '1');
      Check(output.find("UnholyOS: dead tasks reaped") != std::string::npos,
            "Terminated tasks remain in the scheduler queues");
      CheckProgramOutput(output, "/DivByHand.BIN.Z", "123456/10=12345\n", '1');
      CheckProgramOutput(output, "/AsmProbe.BIN.Z",
                         "asm import\nasm result 42\n", '1');
      if (std::string_view(memory) == "512") {
        for (auto *name :
             {"AsmProbe.BIN.Z", "DivByHand.BIN.Z", "InlineAsmAOT.BIN.Z",
              "GotoAOT.BIN.Z", "SwitchProbe.BIN.Z", "OpcodeProbe.BIN.Z",
              "FixedImage.BIN", "AsmBranchProbe.BIN.Z",
              "AsmBranchImport.BIN.Z", "AsmListingProbe.BIN.Z",
              "SchedulerProbe.BIN.Z", "JobProbe.BIN.Z", "SoundRecord.BIN.Z"})
          fs::copy_file(CaptureGuestFile(vm, dir, output, name),
                        iso.parent_path() / name,
                        fs::copy_options::overwrite_existing);
        constexpr struct
        {
          const char *name;
          size_t size;
          uint64_t hash;
        } graphics_files[]{
            {"DCProbe.GR.Z", 118, 0x1F9B24E015B471C5},
            {"RasterProbe.GR.Z", 137, 0x707AB6E911CC6482},
        };
        for (const auto &expected : graphics_files) {
          auto path = CaptureGuestFile(vm, dir, output, expected.name);
          const auto archive = FileRead(path);
          uint64_t hash = 0xCBF29CE484222325;
          for (uint8_t byte : archive)
            hash = (hash ^ byte) * 0x100000001B3;
          Check(archive.size() == expected.size && hash == expected.hash,
                "The GR.Z disk file differs from pinned TempleOS");
          fs::copy_file(path, iso.parent_path() / expected.name,
                        fs::copy_options::overwrite_existing);
        }
      }
      if (std::string_view(memory) == "4608") {
        std::smatch address;
        Check(std::regex_search(output, address,
                                std::regex(R"(heap address (0x[0-9a-f]+))")) &&
                  std::stoull(address[1].str(), nullptr, 16) >= (1ULL << 32),
              "The module's data allocation did not use RAM above 4 GiB");
      }
    }
    if (desktop && !startup && std::string_view(machine) == "pc" &&
        std::string_view(memory) == "512" && !secondary_slave) {
      vm.Command(R"({"execute":"cont"})");
      DriveUserTask(vm, dir, output);
    }
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               screen.string() + R"("}})");
    VerifyVGA(screen);
    if (startup)
      VerifyGuestISO(qemu, vm, dir, iso, kernel, memory, output);
    else
      vm.Quit();
    std::cout << "QEMU " << machine << " with " << memory << " MiB\n" << output;
    if (desktop)
      std::cout
          << "Verified RedSea, BIOS handoff, long mode, VGA, kernel "
             "tables, interrupt gates, PIT, PCI, and the boot DVD.\n"
          << (startup
                  ? "Verified StartOS.HC expansion, native HolyC compilation, "
                    "TOSB execution, runtime calls, and guest-built ISO "
                    "contents.\n"
                  : "Verified Adam startup, allocator pools, and device "
                    "memory.\n");
    else
      std::cout
          << "Verified BIOS handoff, long mode, VGA, kernel tables, "
             "interrupt gates, PIT, PCI, allocator pools, and device memory.\n"
             "Compiler startup stopped before Adam graphics and terminal tasks.\n";
  } catch (...) {
    std::cerr << ReadText(serial) << ReadText(dir / "qemu.log");
    const auto reboot_log=dir / "reboot" / "serial.log";
    if (fs::exists(reboot_log))
      std::cerr << "Guest-built DVD serial log\n" << ReadText(reboot_log);
    std::cerr << "Evidence: " << dir << '\n';
    throw;
  }
  fs::remove_all(dir);
}

// Each group has its own temporary directory. TestBoot waits for QEMU to
// exit before the next case changes the DVD.
class CCompilerFailureDVD
{
public:
  CCompilerFailureDVD(const fs::path &dir, const Bytes &original)
      : path(dir / "compiler-failure.iso"), original(original),
        dirty(original.size() / DVD_BLK_SIZE, true)
  {
    Check(!original.empty() && original.size() % DVD_BLK_SIZE == 0,
          "Incomplete compiler test DVD");
  }

  const fs::path &Write(const Bytes &image)
  {
    Check(image.size() == original.size(),
          "Compiler test changed the DVD size");
    std::ofstream file(path, std::ios::binary |
                                 (count ? std::ios::in : std::ios::trunc));
    Check(bool(file), "Cannot open the private compiler test DVD");
    size_t first = image.size();
    auto flush = [&](size_t end) {
      if (first >= end)
        return;
      file.seekp(first);
      file.write(reinterpret_cast<const char *>(image.data() + first),
                 end - first);
      written += end - first;
      first = image.size();
    };
    for (size_t i = 0; i < dirty.size(); ++i) {
      const size_t pos = i * DVD_BLK_SIZE;
      const bool changed =
          !std::equal(image.data() + pos, image.data() + pos + DVD_BLK_SIZE,
                      original.data() + pos);
      // Restore the previous case's sectors even if this case leaves them
      // alone.
      const bool write = dirty[i] || changed;
      dirty[i] = changed;
      if (write)
        first = std::min(first, pos);
      else
        flush(pos);
    }
    flush(image.size());
    file.close();
    Check(bool(file), "Cannot write the private compiler test DVD");
    ++count;
    return path;
  }

  void Report() const
  {
    std::cout << "Compiler failure DVDs checked " << count << ", bytes written "
              << written << ", private image size " << original.size() << '\n';
  }

private:
  fs::path path;
  const Bytes &original;
  std::vector<bool> dirty;
  size_t count = 0, written = 0;
};

static void TestWindowSetupFailure(const char *qemu, const fs::path &dir,
                                   Bytes image, uint64_t adam_dir,
                                   CCompilerFailureDVD &dvd)
{
  // Fail the first zoom allocation in a private DVD copy, after all four
  // families of brushes exist and before the manager publishes its alias.
  const auto gr = FindRedSeaEntry(image, adam_dir, "Gr");
  const auto entry =
      FindRedSeaEntry(image, ReadLE(image, gr + 40, 8), "GrInitB.HC");
  const auto begin = image.begin() + ReadLE(image, entry + 40, 8) * 512;
  const auto end = begin + ReadLE(image, entry + 48, 8);
  constexpr std::string_view alloc =
      "dst=gr.scrn_zoom_tables[i]=MAlloc(256*i);";
  constexpr std::string_view fail = "throw('WinInit');";
  static_assert(fail.size() <= alloc.size());
  const auto at = std::search(begin, end, alloc.begin(), alloc.end());
  Check(at != end, "Missing zoom allocation in GrSetUpTables");
  std::fill_n(at, alloc.size(), ' ');
  std::copy(fail.begin(), fail.end(), at);
  const auto &variant = dvd.Write(image);
  Check(FileRead(variant) == image,
        "Window setup DVD differs from the requested case");

  const auto *accel=std::getenv("FRAME_ACCEL");
  CMonitor vm(qemu,variant,dir,FrameMachine(accel),"512",false);
  vm.Connect(accel);
  const auto output = vm.WaitSerial(
      dir / "serial.log", "UnholyOS: Could not start the window manager");
  Check(output.find("UnholyOS: Adam source ready") != std::string::npos &&
            output.find("Except:WinInit:") != std::string::npos &&
            output.find(BOOT_MARKER) == std::string::npos,
        "The graphics exception stopped startup at the wrong phase");
  vm.Hmp("stop");
  vm.ResetDeadline(60s);
  CacheBootRAM(vm,dir);
  const auto symbols=ReadBootSymbols(vm,nullptr,{"/Adam/Gr/GrInitB.HC"});
  const auto level =
      ReadPhysical<1>(vm, symbols.exports.at("SYS_RUN_LEVEL"), 'w')[0];
  constexpr auto ready=RLF_RAW | RLF_BLKDEV | RLF_COMPILER | RLF_DOC;
  Check((level & ready) == ready &&
            !(level & (RLF_WINMGR | RLF_HOME | RLF_ADAM_SERVER)) &&
            !ReadPhysical<1>(vm, symbols.exports.at("sys_winmgr_task"))[0],
        "Failed window manager was published");
  const auto state = FileRead(CaptureGuestFile(
      vm, dir / "graphics.bin", symbols.exports.at("gr"), sizeof(CGrGlbls)));
  Check(std::ranges::all_of(state, [](uint8_t b) { return !b; }),
        "Failed window startup retained graphics state");
  vm.Quit();
  std::cout << "Window setup exception cleared the graphics state before "
               "desktop startup\n";
}

static void TestEditedLine(const char *qemu,const fs::path &dir,
                           Bytes image,uint64_t adam_dir,CCompilerFailureDVD &dvd)
{
  // Keep GrPrimatives.HC intact. A later include must see the user's Line
  // through GrLine even when GrLine itself still matches the DVD.
  const auto gr=FindRedSeaEntry(image,adam_dir,"Gr");
  const auto graphics=ReadLE(image,gr+40,8);
  const auto math=FindRedSeaEntry(image,graphics,"GrMath.HC");
  const auto begin=image.begin()+ReadLE(image,math+40,8)*512;
  const auto end=begin+ReadLE(image,math+48,8);
  constexpr std::string_view comment="//Step through line segment calling callback.";
  constexpr std::string_view edit="if (step==77) return FALSE; //";
  static_assert(edit.size()<=comment.size());
  const auto site=std::search(begin,end,comment.begin(),comment.end());
  Check(site!=end,"Missing Line edit site");
  std::copy(edit.begin(),edit.end(),site);

  const auto entry=FindRedSeaEntry(image,graphics,"GrComposites.HC");
  const auto size=ReadLE(image,entry+48,8);
  constexpr std::string_view calls=R"(
CDC *edit_dc=CAlloc(sizeof(CDC));
edit_dc->width=edit_dc->height=edit_dc->width_internal=8;
edit_dc->flags=DCF_DONT_DRAW|DCF_RECORD_EXTENTS;
edit_dc->min_x=99;
I64 edit_line=GrLine(edit_dc,0,0,6,0,77);
edit_line=10*edit_line+edit_dc->min_x;
edit_line+=1000*GrLine(edit_dc,0,0,6,0,2);
Free(edit_dc);
)";
  Check(size+calls.size()<=CeilDiv(size,512)*512,"GrComposites test exceeds its extent");
  std::copy(calls.begin(),calls.end(),image.begin()+ReadLE(image,entry+40,8)*512+size);
  WriteLE(image,entry+48,size+calls.size(),8);

  const auto *accel=std::getenv("FRAME_ACCEL");
  CMonitor vm(qemu,dvd.Write(image),dir,FrameMachine(accel),"512",false);
  vm.Connect(accel);
  vm.Boot(dir/"serial.log");
  vm.Hmp("stop");
  vm.ResetDeadline(60s);
  Check(ReadPhysical<1>(vm,ReadBootExport(vm,"edit_line"))[0]==1099,
        "GrLine bypassed the edited Line or changed its return value");
  vm.Quit();
  std::cout<<"GrLine honored an edit to Line in GrMath.HC\n";
}

static size_t AdamSourceEntry(const Bytes &image,uint64_t dir,std::string_view path)
{
  const auto slash=path.find('/');
  if (slash!=path.npos) {
    dir=ReadLE(image,FindRedSeaEntry(image,dir,path.substr(0,slash))+40,8);
    path.remove_prefix(slash+1);
  }
  return FindRedSeaEntry(image,dir,path);
}

static void TestEditedAdamSources(const char *qemu,const fs::path &dir,
                                  Bytes image,uint64_t root,uint64_t adam_dir,CCompilerFailureDVD &dvd)
{
  auto replace=[&](size_t entry,const auto &bytes) {
    Check(!bytes.empty() && bytes.size()<=ReadLE(image,entry+48,8),"Edited file exceeds its extent");
    std::copy(bytes.begin(),bytes.end(),image.begin()+ReadLE(image,entry+40,8)*512);
    WriteLE(image,entry+48,bytes.size(),8);
  };
  replace(AdamSourceEntry(image,adam_dir,"DolDoc/DocGr.HC"),FileRead("Linux/Fixtures/DocGrEdited.HC"));
  replace(AdamSourceEntry(image,root,"Linux/ProbeFiles.LST"),"DocGrCalls\n"sv);
  struct CSourceEdit {
    const char *file,*name;
    std::string_view from,to;
  };
  static constexpr CSourceEdit sources[]{
    {"AMath.HC","DistSqrI64","dx*dx+dy*dy","dx*dx-dy*dy"},
    {"Training.HC","KeyMapKeyMStrPrint","i+=5;","i+=6;"},
    {"AMem.HC","TaskMemAlloced","return res;","return 909;"},
    {"TaskRep.HC","TaskRep","CPU%02X","CPU%03X"},
    {"AMathODE.HC","ODEsUpdate","ode_alloced_factor=0.75","ode_alloced_factor=0.67"}
  };
  for (const auto &edit:sources) {
    const auto entry=FindRedSeaEntry(image,adam_dir,edit.file);
    const auto size=ReadLE(image,entry+48,8);
    const auto begin=image.begin()+ReadLE(image,entry+40,8)*512;
    const auto end=begin+size;
    const auto at=std::search(begin,end,edit.from.begin(),edit.from.end());
    Check(at!=end && edit.from.size()==edit.to.size(),"Missing Adam edit site");
    std::copy(edit.to.begin(),edit.to.end(),at);
    if (edit.file=="TaskRep.HC"sv) {
      // A later file must call the user's code even when the ABI is unchanged.
      constexpr std::string_view calls=
          "\nI64 edit_math=DistSqrI64(0,0,5,3),edit_mem=TaskMemAlloced;\n"
          "I64 edit_doc=HashFind(\"ST_DOC_CMDS\",Fs->hash_table,HTT_DEFINE_STR)"
          "|sys_clip_doc(U64)|Bt(&sys_run_level,RLf_DOC);\n";
      Check(size+calls.size()<=CeilDiv(size,512)*512,"TaskRep test exceeds its extent");
      std::copy(calls.begin(),calls.end(),end);
      WriteLE(image,entry+48,size+calls.size(),8);
    } else if (edit.file=="AMathODE.HC"sv) {
      // AExts.HC declares winmgr before the ODE solver. ASnd, Menu
      // and Win have not yet installed their definitions.
      constexpr std::string_view globals=
          "\nI64 edit_early=HashFind(\"music\",Fs->hash_table,HTT_GLBL_VAR)"
          "|HashFind(\"sys_cur_submenu_entry\",Fs->hash_table,HTT_GLBL_VAR)"
          "|HashFind(\"winmgr\",Fs->hash_table,HTT_GLBL_VAR,2);\n"
          "CHash *edit_win=HashFind(\"winmgr\",Fs->hash_table,HTT_GLBL_VAR);\n"
          "CHash *edit_popup=HashFind(\"PopUpColor\",Fs->hash_table,HTT_FUN);\n";
      Check(size+globals.size()<=CeilDiv(size,512)*512,"ODE test exceeds its extent");
      std::copy(globals.begin(),globals.end(),end);
      WriteLE(image,entry+48,size+globals.size(),8);
    }
  }
  struct CEdit {
    const char *file,*list,*init,*other;
    std::string_view original,edited;
  };
  static constexpr CEdit edits[]{
    {"GrPalette.HC","ST_RAINBOW_10","PaletteSetStd","GrPaletteSet","BLACK","black"},
    {"SpriteBitMap.HC","ST_SPRITE_BITMAP_MENU","GrInit4","SpriteBitMapEd","Exit","Quit"},
    {"SpriteEd.HC","ST_SPRITE_ED_MENU","GrInit3","SpriteTransform",
      "Select/Unselect All","SELECT/unselect all"}};
  const auto gr=FindRedSeaEntry(image,adam_dir,"Gr");
  // Change the last byte, including files with a partial final machine word.
  static constexpr struct {
    const char *file,*name;
  } graphics[]{
    {"GrTextBase.HC","TextPrint"},{"GrDC.HC","Mat4x4MulXYZ"},
    {"GrMath.HC","Line"},{"GrBitMap.HC","GrBlot"},
    {"GrPrimatives.HC","GrBlot3"},{"GrComposites.HC","DrawStdMs"},
    {"SpriteNew.HC","SpriteSize"},{"GrSpritePlot.HC","Sprite3"},
    {"SpriteMesh.HC","MeshSave"},{"SpriteCode.HC","Code2Sprite"},
    {"SpriteSideBar.HC","SpriteSideBarPickNew"},{"SpriteMain.HC","SMLine"}
  };
  for (const auto &edit:graphics) {
    const auto entry=FindRedSeaEntry(image,ReadLE(image,gr+40,8),edit.file);
    const auto end=ReadLE(image,entry+40,8)*512+ReadLE(image,entry+48,8);
    Check(image.at(end-1)=='\n',"Missing newline in Adam graphics source");
    image[end-1]=' ';
  }
  for (const auto &edit:edits) {
    const auto entry=FindRedSeaEntry(image,ReadLE(image,gr+40,8),edit.file);
    const auto begin=image.begin()+ReadLE(image,entry+40,8)*512;
    const auto end=begin+ReadLE(image,entry+48,8);
    const auto text="\""+std::string(edit.original)+"\\0";
    const auto at=std::search(begin,end,text.begin(),text.end());
    Check(at!=end && edit.original.size()==edit.edited.size(),"Missing graphics list literal");
    std::copy(edit.edited.begin(),edit.edited.end(),at+1);
  }
  const auto *accel=std::getenv("FRAME_ACCEL");
  CMonitor vm(qemu,dvd.Write(image),dir,FrameMachine(accel),"512",false);
  vm.Connect(accel);
  const auto serial=dir/"serial.log";
  // After the editor starts, BootProbe runs the programs on the test DVD.
  // Check that phase independently of the edited graphics startup.
  vm.WaitSerial(serial,"UnholyOS: editor menu ");
  vm.ResetDeadline(60s);
  CheckProgramOutput(vm.Boot(serial),"/DocGrCalls.HC","Edited pickers F DONE\n",'1');
  vm.Hmp("stop");
  vm.ResetDeadline(60s);
  CacheBootRAM(vm,dir);
  const auto table=ReadPhysical<4>(vm,ReadPhysical<1>(vm,0x100300+offsetof(CTask,hash_table))[0]);
  Check(table[1]==1023 && table[3],"Missing Adam table after source edits");
  auto find=[&](std::string_view name,uint32_t kind) {
    auto address=ReadPhysical<1>(vm,table[3]+8*(BootSymbolHash(name)&table[1]))[0];
    for (size_t i=0;address && i<1024;++i) {
      const auto item=ReadPhysical<3>(vm,address);
      if ((item[2]&HTG_TYPE_MASK)==kind && ReadGuestName(vm,item[1])==name)
        return address;
      address=item[0];
    }
    throw std::runtime_error("Missing edited Adam symbol "+std::string(name));
  };
  auto check_body=[&](const char *name) {
    const auto fun=ReadPhysical<20>(vm,find(name,HTT_FUN));
    Check(fun[5] && fun[19] && fun[19]==ReadPhysical<1>(vm,fun[5]+8,'w')[0],
          ("Native binding replaced edited "+std::string(name)).c_str());
    return fun[19];
  };
  std::set<std::string> files{"/Adam/DolDoc/DocGr.HC"};
  for (const auto &edit:sources)
    files.insert(std::string("/Adam/")+edit.file);
  for (const auto &edit:graphics)
    files.insert(std::string("/Adam/Gr/")+edit.file);
  for (const auto &edit:edits)
    files.insert(std::string("/Adam/Gr/")+edit.file);
  const auto symbols=ReadBootSymbols(vm,nullptr,files);
  for (const auto &edit:sources) {
    const auto entry=check_body(edit.name);
    if (edit.name=="ODEsUpdate"sv)
      Check(ReadPhysical<1>(vm,symbols.exports.at("ode_update"))[0]==entry,
            "The window manager skipped the edited ODE solver");
  }
  auto value=[&](const char *name) {
    const auto data=ReadPhysical<1>(vm,find(name,HTT_GLBL_VAR)+offsetof(CHashGlblVar,data_addr));
    return ReadPhysical<1>(vm,data[0])[0];
  };
  Check(value("edit_math")==16 && value("edit_mem")==909,
        "A later Adam include did not call both edited functions");
  Check(!value("edit_doc"),"TaskRep saw DolDoc before MakeDoc");
  Check(value("edit_spacing")==11 && value("edit_popup")==find("PopUpColor",HTT_FUN),
        "DocGr lost the edited spacing or replaced the AExts function record");
  for (const auto *name:{"PopUpColor","PopUpColorLighting","PopUpTransform","DrawIt",
                         "DitherColor2","PopUpColorDither"})
    check_body(name);
  const auto decl=value("edit_win"),def=find("winmgr",HTT_GLBL_VAR);
  Check(!value("edit_early") && decl && decl!=def &&
        ReadPhysical<1>(vm,decl+offsetof(CHashGlblVar,data_addr))[0]==symbols.exports.at("winmgr") &&
        ReadPhysical<1>(vm,def+offsetof(CHashGlblVar,data_addr))[0]==symbols.exports.at("winmgr"),
        "Adam did not keep the AExts declaration ahead of the Win definition in load order");
  for (const auto &edit:graphics)
    check_body(edit.name);
  Check(check_body("DrawStdMs")==
            ReadPhysical<1>(vm,symbols.exports.at("gr")+offsetof(CGrGlbls,fp_draw_ms))[0] &&
        check_body("GrBlot")==ReadPhysical<1>(vm,symbols.exports.at("gr_blot_source"))[0] &&
        check_body("GrBlot3")==ReadPhysical<1>(vm,symbols.exports.at("gr_blot3_source"))[0],
        "Native graphics callbacks lost an edited HolyC body");
  for (const auto *name:{"GrPlot0","GrRect3","GRScrnCaptureRead","Sprite2Code",
                         "GrLine","GrFloodFill","DCDiff"})
    check_body(name);
  for (const auto &edit:edits) {
    const auto def=ReadPhysical<11>(vm,find(edit.list,HTT_DEFINE_STR));
    const auto literal=ReadPhysical<1>(vm,def[9])[0];
    Check(def[8]!=literal && ReadGuestName(vm,def[8])==edit.edited &&
              ReadGuestName(vm,literal)==edit.edited,"Edited graphics list did not run");
    check_body(edit.init);
    check_body(edit.other);
  }
  vm.Quit();
  std::cout<<"Adam kept edited math, training, memory, task, ODE, graphics and picker sources\n";
}

static void TestCompilerFailures(const char *qemu, const fs::path &iso,
                                  const fs::path &kernel,
                                  std::string_view group = {})
{
  const auto original = FileRead(iso);
  const auto media = VerifyMedia(iso, kernel, CBootPhase::Desktop, true);
  const auto directory = FindRedSeaEntry(original, media.root, "Compiler");
  const auto compiler_dir = ReadLE(original, directory + 40, 8);
  const auto module_entry = FindRedSeaEntry(original, compiler_dir, "Compiler.BIN");
  const auto opcode_entry = FindRedSeaEntry(original, compiler_dir, "OpCodes.DD");
  const auto module_start = ReadLE(original, module_entry + 40, 8) * 512;
  const auto opcode_start = ReadLE(original, opcode_entry + 40, 8) * 512;
  const auto adam_entry = FindRedSeaEntry(original, media.root, "Adam");
  const auto adam_dir = ReadLE(original, adam_entry + 40, 8);
  const auto taskrep_entry = FindRedSeaEntry(original, adam_dir, "TaskRep.HC");
  const auto taskrep_start = ReadLE(original, taskrep_entry + 40, 8) * 512;
  struct CCase
  {
    const char *name;
    std::string_view group;
    CBootPhase phase;
    std::string_view adam_source{};
  };
  constexpr CCase cases[]{
      {"missing-module", "module", CBootPhase::CompilerUnavailable},
      {"corrupt-module", "module", CBootPhase::CompilerInvalid},
      {"missing-export", "module", CBootPhase::CompilerMissingExport},
      {"missing-globals", "module", CBootPhase::CompilerMissingGlobals},
      {"missing-copy", "module", CBootPhase::CompilerMissingCopy},
      {"invalid-move", "module", CBootPhase::CompilerInvalidMove},
      {"old-menu-arguments","module",CBootPhase::CompilerOldMenu},
      {"old-document-record","module",CBootPhase::CompilerOldDocument},
      {"invalid-export", "module", CBootPhase::CompilerInvalidExport},
      {"unresolved-import", "module", CBootPhase::CompilerUnresolvedImport},
      {"unknown-document-import", "module", CBootPhase::CompilerUnknownDocImport},
      {"missing-opcodes", "opcodes", CBootPhase::OpcodeUnavailable},
      {"malformed-opcodes", "opcodes", CBootPhase::OpcodeInvalid},
      {"missing-adam-source", "adam-core", CBootPhase::AdamSourceFailed, "TaskRep.HC"},
      {"malformed-adam-source", "adam-core", CBootPhase::AdamSourceFailed, "TaskRep.HC"},
      {"wrong-tip-arguments", "adam-core", CBootPhase::AdamSourceFailed, "Training.HC"},
      {"invalid-ode-factor", "adam-core", CBootPhase::AdamSourceFailed, "AMathODE.HC"},
      {"missing-graphics-label", "adam-graphics-init", CBootPhase::AdamSourceFailed, "Gr/GrAsm.HC"},
      {"failed-sprite-lists", "adam-graphics-init", CBootPhase::AdamSourceFailed, "Gr/GrInitA.HC"},
      {"failed-graphics-init", "adam-graphics-init", CBootPhase::AdamSourceFailed, "Gr/GrInitB.HC"},
      {"malformed-graphics-math", "adam-graphics-init", CBootPhase::AdamSourceFailed, "Gr/GrMath.HC"},
      {"fixed-argument-print", "adam-graphics-init", CBootPhase::AdamSourceFailed, "Gr/GrBitMap.HC"},
      {"malformed-graphics-primitives", "adam-graphics-sprites", CBootPhase::AdamSourceFailed, "Gr/GrPrimatives.HC"},
      {"malformed-sprite-records", "adam-graphics-sprites", CBootPhase::AdamSourceFailed, "Gr/SpriteNew.HC"},
      {"malformed-sprite-plot", "adam-graphics-sprites", CBootPhase::AdamSourceFailed, "Gr/GrSpritePlot.HC"},
      {"malformed-sprite-mesh", "adam-graphics-sprites", CBootPhase::AdamSourceFailed, "Gr/SpriteMesh.HC"},
      {"malformed-sprite-bitmap", "adam-graphics-sprites", CBootPhase::AdamSourceFailed, "Gr/SpriteBitMap.HC"},
      {"malformed-sprite-code", "adam-graphics-editor", CBootPhase::AdamSourceFailed, "Gr/SpriteCode.HC"},
      {"malformed-sprite-sidebar", "adam-graphics-editor", CBootPhase::AdamSourceFailed, "Gr/SpriteSideBar.HC"},
      {"malformed-sprite-edit", "adam-graphics-editor", CBootPhase::AdamSourceFailed, "Gr/SpriteEd.HC"},
      {"malformed-sprite-main", "adam-graphics-editor", CBootPhase::AdamSourceFailed, "Gr/SpriteMain.HC"},
      {"malformed-doc-graphics", "adam-graphics-editor", CBootPhase::AdamSourceFailed, "DolDoc/DocGr.HC"},
      {"boot-without-native-adam-sources", "desktop", CBootPhase::Desktop}};
  // Keep the original commands for running either set on a single DVD.
  auto selected=[&](const CCase &test) {
    return group.empty() || test.group==group ||
           (group=="adam" && test.group.starts_with("adam-")) ||
           (group=="adam-graphics" && test.group.starts_with("adam-graphics-"));
  };
  Check(std::ranges::any_of(cases,selected),"Unknown compiler failure test group");
  char path[] = "/tmp/unholyos-compiler-failures-XXXXXX";
  Check(mkdtemp(path), "Cannot create compiler failure-test directory");
  const fs::path dir = path;
  try {
    CCompilerFailureDVD dvd(dir, original);
    if (group.empty() || group=="adam" || group=="adam-core") {
      TestWindowSetupFailure(qemu, dir, original, adam_dir, dvd);
      TestEditedAdamSources(qemu,dir,original,media.root,adam_dir,dvd);
      TestEditedLine(qemu,dir,original,adam_dir,dvd);
    }
    for (const auto &test : cases) {
      if (!selected(test))
        continue;
      auto image = original;
      if (test.phase==CBootPhase::Desktop) {
        const auto gr=FindRedSeaEntry(original,adam_dir,"Gr");
        const auto gr_dir=ReadLE(original,gr+40,8);
        for (auto entry:{FindRedSeaEntry(original,adam_dir,"ASnd.HC"),
                         FindRedSeaEntry(original,gr_dir,"GrEnd.HC"),
                         FindRedSeaEntry(original,gr_dir,"GrScrn.HC"),
                         FindRedSeaEntry(original,gr_dir,"ScrnCast.HC")})
          image[entry+2]='_';
      } else if (test.phase == CBootPhase::AdamSourceFailed) {
        if (std::string_view(test.name) == "missing-adam-source") {
          constexpr std::string_view name = "Unavailable.HC";
          std::fill(image.begin() + taskrep_entry + 2,
                    image.begin() + taskrep_entry + 40, 0);
          std::copy(name.begin(), name.end(), image.begin() + taskrep_entry + 2);
        } else if (test.adam_source == "Training.HC") {
          const auto entry = FindRedSeaEntry(original, adam_dir, "Training.HC");
          const auto begin =
              image.begin() + ReadLE(original, entry + 40, 8) * 512;
          const auto end = begin + ReadLE(original, entry + 48, 8);
          // Keep this copy compilable and change the callee's stack cleanup.
          constexpr std::string_view signature =
              "public U0 TipOfDay(U8 *tip_file=\"::/Doc/Tips.DD\"";
          constexpr std::string_view extra = ",I64 extra=0)\n{//";
          auto at = std::search(begin, end, signature.begin(), signature.end());
          Check(end - at >= int64_t(signature.size() + extra.size()),
                "Missing TipOfDay declaration");
          std::copy(extra.begin(), extra.end(), at + signature.size());
        } else if (test.adam_source == "AMathODE.HC") {
          const auto entry = FindRedSeaEntry(original, adam_dir, "AMathODE.HC");
          const auto begin = image.begin() + ReadLE(original, entry + 40, 8) * 512;
          const auto end = begin + ReadLE(original, entry + 48, 8);
          constexpr std::string_view definition = "F64 ode_alloced_factor";
          const auto type = std::search(begin, end, definition.begin(), definition.end());
          Check(type != end, "Missing source definition of the ODE time budget");
          *type = 'I';
        } else if (test.adam_source == "Gr/GrBitMap.HC") {
          // In the private DVD copy, keep all four declared arguments but
          // change who removes the argument list from the stack.
          const auto gr = FindRedSeaEntry(original, adam_dir, "Gr");
          const auto entry = FindRedSeaEntry(
              original, ReadLE(original, gr + 40, 8), "GrBitMap.HC");
          const auto begin =
              image.begin() + ReadLE(original, entry + 40, 8) * 512;
          const auto end = begin + ReadLE(original, entry + 48, 8);
          constexpr std::string_view signature =
              "public I64 GrVPrint(CDC *dc=gr.dc,I64 x,I64 y,U8 *fmt";
          const auto start =
              std::search(begin, end, signature.begin(), signature.end());
          Check(start != end, "Missing GrVPrint definition");
          const auto args = start + signature.size();
          const auto close = std::find(args, end, '}');
          constexpr std::string_view fixed = ") {return 0;";
          Check(close != end && size_t(close - args) >= fixed.size(),
                "Incomplete GrVPrint body");
          std::fill(args, close, ' ');
          std::copy(fixed.begin(), fixed.end(), args);
        } else if (test.adam_source=="Gr/GrAsm.HC") {
          // Fail after both assembler blocks have published their labels.
          const auto gr=FindRedSeaEntry(original,adam_dir,"Gr");
          const auto entry=FindRedSeaEntry(original,ReadLE(original,gr+40,8),"GrAsm.HC");
          const auto begin=image.begin()+ReadLE(original,entry+40,8)*512;
          const auto end=begin+ReadLE(original,entry+48,8);
          constexpr std::string_view alias="_extern _DC_BLOT_COLOR4";
          const auto pos=std::search(begin,end,alias.begin(),alias.end());
          Check(pos!=end,"Missing DCBlotColor4 declaration");
          pos[alias.size()-1]='5';
        } else if (test.adam_source=="Gr/GrInitA.HC" || test.adam_source=="Gr/GrInitB.HC") {
          const bool lists=test.adam_source=="Gr/GrInitA.HC";
          const auto gr = FindRedSeaEntry(original, adam_dir, "Gr");
          const auto gr_dir = ReadLE(original, gr + 40, 8);
          const auto entry=FindRedSeaEntry(original,gr_dir,lists ? "GrInitA.HC" : "GrInitB.HC");
          const auto start = ReadLE(original, entry + 40, 8) * 512;
          const auto size = ReadLE(original, entry + 48, 8);
          const std::string_view tail=lists ? "}\nGrInit1;" : "}\n\nGrInit2;";
          const std::string failure="  throw('AdamGr');\n"+std::string(tail)+"\n";
          const auto begin = image.begin() + start;
          const auto end = begin + size;
          const auto pos = std::search(begin, end, tail.begin(), tail.end());
          const auto new_size = pos - begin + failure.size();
          Check(pos != end, "Missing end of the graphics initializer");
          Check(new_size <= CeilDiv(size, 512) * 512,
                "No room after the graphics initializer in its disk extent");
          std::copy(failure.begin(), failure.end(), pos);
          WriteLE(image, entry + 48, new_size, 8);
        } else {
          // Preserve the extent and the earlier successful source files.
          constexpr std::string_view malformed = "U0 AdamBad( {";
          auto start = taskrep_start;
          if (test.adam_source.find('/')!=std::string_view::npos) {
            const auto entry=AdamSourceEntry(original,adam_dir,test.adam_source);
            start = ReadLE(original, entry + 40, 8) * 512;
          }
          std::copy(malformed.begin(), malformed.end(), image.begin() + start);
          image[start + malformed.size()] = 0;
        }
      } else if (test.phase == CBootPhase::CompilerUnavailable ||
          test.phase == CBootPhase::OpcodeUnavailable) {
        const auto entry = test.phase == CBootPhase::CompilerUnavailable
                               ? module_entry : opcode_entry;
        constexpr std::string_view name = "Unavailable.BIN";
        std::fill(image.begin() + entry + 2, image.begin() + entry + 40, 0);
        std::copy(name.begin(), name.end(), image.begin() + entry + 2);
      } else if (test.phase == CBootPhase::OpcodeInvalid) {
        image[opcode_start] = ';';
        image[opcode_start + 1] = 0;
      } else {
        const auto module = CompilerVariant(media.compiler, test.phase);
        Check(module.size() == media.compiler.size(),
              "Compiler failure mutation changed the file extent");
        std::copy(module.begin(), module.end(), image.begin() + module_start);
      }
      const auto &variant = dvd.Write(image);
      std::cout << "Compiler failure case: " << test.name << '\n';
      TestBoot(qemu, variant, kernel, "pc", "512", 0x12378086, true, false,
                false, test.phase, &image, test.adam_source,
                std::string_view(test.name)=="malformed-adam-source" ?
                  "FL:T:/Adam/TaskRep.HC,2" : test.adam_source=="DolDoc/DocGr.HC" ?
                  "FL:T:/Adam/DolDoc/DocGr.HC,2" : "");
    }
    dvd.Report();
  } catch (...) {
    std::error_code ignored;
    fs::remove_all(dir, ignored);
    throw;
  }
  fs::remove_all(dir);
}

static void VerifyDatabaseRecords(const Bytes &disk)
{
  constexpr size_t fat = 2080 * 512, data = 3102 * 512, cluster_bytes = 1024;
  constexpr uint32_t eoc = 0x0FFFFFF8;
  constexpr std::string_view alias = "DATABASEDEM";
  Check(disk.size() == 68699136, "Wrong database disk geometry");
  auto offset = [](uint32_t cluster) {
    Check(cluster >= 2 && cluster < 65538, "Invalid database cluster");
    return data + cluster * cluster_bytes;
  };
  auto next = [&](uint32_t cluster) {
    return uint32_t(ReadLE(disk, fat + cluster * 4, 4)) & 0x0FFFFFFF;
  };
  uint32_t first = 0;
  std::set<uint32_t> visited;
  for (uint32_t c = 2; c < eoc && !first; c = next(c)) {
    size_t begin = offset(c);
    Check(visited.insert(c).second, "Database root chain loops");
    for (size_t p = begin; p < begin + cluster_bytes; p += 32) {
      if (!disk[p]) break;
      if (disk[p] == 0xE5 || (disk[p + 11] & 0x18) ||
          !std::equal(alias.begin(), alias.end(), disk.begin() + p))
        continue;
      Check(ReadLE(disk, p + 28, 4) == 100 * 512,
            "Wrong on-disk database size");
      first = uint32_t(ReadLE(disk, p + 20, 2) << 16 |
                       ReadLE(disk, p + 26, 2));
      break;
    }
  }
  Check(first != 0, "Missing on-disk database entry");
  Bytes actual;
  visited.clear();
  uint32_t c = first;
  for (size_t i = 0; i < 50; ++i) {
    size_t begin = offset(c);
    Check(visited.insert(c).second, "Database allocation chain loops");
    actual.insert(actual.end(), disk.begin() + begin,
                  disk.begin() + begin + cluster_bytes);
    c = next(c);
  }
  Check(c >= eoc, "Database allocation chain has wrong length");
  Bytes expected(100 * 512, 0);
  auto record = [&](size_t n, std::string_view name, std::string_view address) {
    std::copy(name.begin(), name.end(), expected.begin() + n * 512);
    std::copy(address.begin(), address.end(), expected.begin() + n * 512 + 32);
  };
  record(7, "Ada", "13 Pine");
  record(8, "Bob", "45 Elm");
  Check(actual == expected, "Database record bytes differ from saved forms");
}

#include "TestTextDesktop.hpp"

static void TestKernelCfgBoot(const char *qemu,const fs::path &iso,
                              const fs::path &disk,std::string_view profile,
                              const char *memory,const fs::path &dir)
{
  bool text=profile=="text",alt=profile=="alt",explicit_ide=profile=="ide-explicit";
  bool auto_ide=profile=="ide-auto" || explicit_ide;
  Check(text || alt || auto_ide || profile=="default","Unknown kernel configuration profile");
  fs::create_directories(dir);
  auto serial=dir/"serial.log";
  const auto *accel=std::getenv("FRAME_ACCEL");
  CMonitor vm(qemu,iso,dir,FrameMachine(accel),memory,false,disk);
  vm.Connect(accel);
  vm.ResetDeadline(90s);
  auto output=vm.Boot(serial);
  VerifyNativeBootStorage(output);
  auto require=[&](std::string_view marker) {
    if (output.find(marker)==std::string::npos)
      throw std::runtime_error("Missing kernel configuration evidence: "+
                               std::string(marker));
  };
  require("UnholyOS: kernel cfg checks 0x00000000000000ff");
  require(text?"VGA 0x0000000000000000, rows 0x0000000000000019":
               "VGA 0x0000000000000001, rows 0x000000000000003c");
  if (auto_ide) {
    require("mem flag/value 0x0000000000000001/0x00000000000000a5");
    require("heap flag/value 0x0000000000000001/0x0000000000000000");
    require("boot 0x0000000000000055, HD 0x0000000000000044, mounted HD 0x0000000000000001");
    require("home U:/Account, cache request 0x0000000000008000, cache bytes 0x0000000000007600");
    require("IDE auto count 0x0000000000000002, first DVD 0x0000000000000055, "
            "boot command port 0x0000000000000170");
    require(explicit_ide?"boot control port 0x0000000000000374, boot unit 0x0000000000000000, "
                         "shared control port 0x0000000000000000":
                         "boot control port 0x0000000000000000, boot unit 0x0000000000000000, "
                         "shared control port 0x0000000000000374");
    if (explicit_ide)
      require("next DVD command port 0x0000000000000170, control port 0x0000000000000000, "
              "unit 0x0000000000000000");
  } else if (alt) {
    require("mem flag/value 0x0000000000000001/0x000000000000006b");
    require("heap flag/value 0x0000000000000001/0x00000000000000a5");
    require("var flag/value 0x0000000000000001/0x000000000000003c");
    require("var bytes 0x000000003c3c3c3c");
    require("boot 0x0000000000000055, HD 0x0000000000000044, mounted HD 0x0000000000000001");
    require("home U:/Account, cache request 0x0000000000008000, cache bytes 0x0000000000007600");
  } else if (text) {
    require("mem flag/value 0x0000000000000001/0x0000000000000000");
    require("heap flag/value 0x0000000000000001/0x0000000000000000");
    require("var flag/value 0x0000000000000001/0x0000000000000000");
    require("var bytes 0x0000000000000000");
    require("boot 0x0000000000000056, HD 0x0000000000000044, mounted HD 0x0000000000000000");
    require("home V:/Home, cache request 0x0000000000000000, cache bytes 0x0000000000000000");
    require("raw screen 0x0000000000000000");
    VerifyTextDesktop(vm,dir,"V:/Home>");
  } else {
    require("mem flag/value 0x0000000000000000/0x0000000000000000");
    require("heap flag/value 0x0000000000000000/0x0000000000000000");
    require("var flag/value 0x0000000000000000/0x0000000000000000");
    require("boot 0x0000000000000054, HD 0x0000000000000043, mounted HD 0x0000000000000001");
    require("home T:/Home");
    const std::regex cache(
        R"(cache request (0x[0-9a-f]+), cache bytes 0x[0-9a-f]+, cache pool (0x[0-9a-f]+))");
    std::smatch match;
    Check(std::regex_search(output,match,cache),"Missing default cache report");
    const auto request=std::stoull(match[1].str(),nullptr,16);
    const auto pool=std::stoull(match[2].str(),nullptr,16);
    constexpr uint64_t min=0x80000,max=0x8000000,limit=0x80000000;
    Check(pool && request==(pool>=limit?max:min+(max-min)*pool/limit),
          "Default cache request did not scale with the available pool");
  }
  require("UnholyOS: text base ");
  require("UnholyOS: finished /Linux/ProbeProject.HC, checks 0x0000000000000001");
  Check(output.find("Could not start the user task")==std::string::npos,
        "Adam startup failed");
  vm.ResetDeadline(10s);
  vm.Quit();
  std::cout << "Kernel configuration " << profile << ", " << memory
            << " MiB: passed\n" << output;
}

static int TestStartupBoot(const char *qemu, const char *iso, const char *kernel,
                           const char *memory)
{
  try {
    const std::string_view size = memory;
    Check(size == "512" || size == "3072" || size == "4608",
          "Startup test memory must be 512, 3072, or 4608 MiB");
    TestBoot(qemu, iso, kernel, "pc", memory, 0x12378086, true, false, true);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}

static constexpr const char *boot_cases[]{"480", "512", "3072", "4608", "no-hpet", "secondary-slave", "q35"};

static void RunBootCase(const char *qemu, const char *iso, const char *kernel,
                        std::string_view name)
{
  if (name=="480") {
    char path[]="/tmp/unholyos-low-memory-XXXXXX";
    Check(mkdtemp(path),"Cannot create the low memory boot directory");
    fs::path dir=path;
    CMonitor vm(qemu,iso,dir,"pc","480",false);
    vm.Connect();
    const auto output=vm.WaitSerial(dir/"serial.log","Loading Compiler\n");
    VerifyKernelMessages(output,true,false);
    vm.Quit();
    std::cout<<"480 MiB boot printed the warning and continued to the compiler\n";
  } else if (name == "q35")
    TestBoot(qemu, iso, kernel, "q35", "512", 0x29C08086, true, false, false,
             CBootPhase::CompilerUnavailable);
  else if (name == "no-hpet")
    TestBoot(qemu, iso, kernel, "pc,hpet=off", "512", 0x12378086, false);
  else if (name == "secondary-slave")
    TestBoot(qemu, iso, kernel, "pc", "512", 0x12378086, true, true);
  else {
    Check(name == "512" || name == "3072" || name == "4608", "Unknown boot case");
    TestBoot(qemu, iso, kernel, "pc", name.data(), 0x12378086, true);
  }
}
