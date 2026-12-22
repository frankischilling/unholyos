#include "TestBootMedia.hpp"
#include "TestQemuMonitor.hpp"
#include "TestKernelBoot.hpp"
#include "TestBootHeap.hpp"
#include "TestVgaGames.hpp"

#include "TestStrings.hpp"
#include "TestFileBackedRedSea.hpp"
#include "TestCharacterGraphics.hpp"
#include "TestDocGraphics.hpp"
#include "TestDocClipboard.hpp"
#include "TestDocMacro.hpp"
#include "TestDocFind.hpp"
#include "TestDocUndo.hpp"
#include "TestDesktopSession.hpp"
#include "TestDebuggerSession.hpp"
#include "TestFileManager.hpp"
#include "TestGuestPrograms.hpp"
#include "TestGraphicsDemos.hpp"

#include "TestCompilerOutput.hpp"
#include "TestATAPartitions.hpp"
#include "TestRedSeaFormat.hpp"
#include "TestATAWhole.hpp"
#include "TestATAWrite.hpp"
#include "TestATAReport.hpp"
#include "TestDskPrt.hpp"
#include "TestMount.hpp"
#include "TestHDBoot.hpp"
#include "TestBootRAM.hpp"
#include "TestHDInstall.hpp"
#include "TestMHDInstall.hpp"
#include "TestUserTerminal.hpp"
#include "TestGuestFiles.hpp"
#include "TestInputDevices.hpp"
#include "TestBootCases.hpp"
#include "TestOriginalInstall.hpp"
#include "TestOriginalKernelProject.hpp"
#include "TestAccountDeferredInstall.hpp"
#include "TestOriginalDistro.hpp"
#include "TestDVDDescriptor.hpp"
#include "TestISO9660Writer.hpp"
#include "TestBootUsage.hpp"
#include "TestTextProgram.hpp"
#include "TestDocPlainToggle.hpp"
#include "TestDocRunKey.hpp"
#include "TestFileDiff.hpp"
#include "TestStockOnce.hpp"
#include "TestWindowDrag.hpp"
#include "TestKernelMP.hpp"
#include "TestStaffMode.hpp"
#include <cstdlib>
int main(int argc, char **argv)
{
  std::string_view mode = argc > 1 ? argv[1] : "";
  CTestTiming timing{Clock::now(), mode, std::getenv("CI") != nullptr};
  if (IsNativeBuildMode(argc,mode)) return TestNativeBuild(argc,argv,mode);
  if (IsFat32ProbeMode(argc,mode)) return TestFat32Probe(argc,argv,mode);
  if (argc==6 && mode=="--original-kernel-project")
    return TestOriginalKernelProject(argv[2],argv[3],argv[4],fs::absolute(argv[5]));
  if (argc==5 && mode=="--account-deferred-install")
    return TestAccountDeferredInstall(argv[2],argv[3],fs::absolute(argv[4]));
  if (argc==6 && mode=="--original-distro")
    return TestOriginalDistro(argv[2],argv[3],argv[4],fs::absolute(argv[5]));
  if (argc==5 && mode=="--original-install-wizard")
    return TestOriginalInstall(argv[2],argv[3],fs::absolute(argv[4]));
  if (argc==7 && mode=="--dvd-loader-boundary") return TestDVDLoaderBoundary(argv);
  if (argc==6 && mode=="--iso9660-writer") return TestISO9660Writer(argv[2],argv[3],fs::absolute(argv[4]),argv[5]);
  if (argc==6 && (mode=="--dvd-supplementary" || mode=="--dvd-supplementary-reference"))
    return TestDVDSupplementary(argv[2],argv[3],fs::absolute(argv[4]),argv[5],
                                mode.ends_with("-reference"));
  if ((argc==5 || argc==6) &&
      (mode=="--dvd-volume-descriptor" || mode=="--dvd-volume-descriptor-reference"))
    return TestDVDDescriptor(argv[2],argv[3],fs::absolute(argv[4]),
                             mode.ends_with("-reference"),argc==6 ? argv[5] : "BEA01");
  if (argc==6 && mode=="--dont-probe")
    return TestDontProbe(argv[2],argv[3],argv[4],fs::absolute(argv[5]));
  if ((argc==4 || argc==5) && (mode=="--fat32-entries" || mode=="--fat32-entries-reference"))
    return TestTextProgram(argc,argv,mode.ends_with("-reference"),std::span(fat_cluster_probes).first(2));
  if ((argc==4 || argc==5) && (mode=="--class-returns" || mode=="--class-returns-reference"))
    return TestClassReturns(argc,argv,mode.ends_with("-reference"));
  if ((argc==4 || argc==5) && (mode=="--inline-asm-registers" || mode=="--inline-asm-registers-reference"))
    return TestInlineAsmRegisters(argc,argv,mode.ends_with("-reference"));
  if ((argc==4 || argc==5) && mode.ends_with("-update-reference"))
    for (auto *probe:{&immediate_update_probe,&operand_update_probe,&indexed_update_probe,&move_update_probe})
      if (mode=="--"+std::string(probe->name)+"-reference")
        return TestUpdateReference(argc,argv,*probe);
  if (argc==6 && (mode=="--catalog" || mode=="--catalog-reference"))
    return TestDistroBoot(argv[2],argv[3],fs::absolute(argv[4]),false,
                          mode.ends_with("-reference"),mode,"1",argv[5]);
  if (argc==6 && IsDistroBootCpuMode(mode))
    return TestDistroBoot(argv[2],argv[3],fs::absolute(argv[4]),false,
                          mode.ends_with("-reference"),mode,argv[5]);
  if (argc==5 && IsWindowDragMode(mode))
    return TestWindowDrag(argv[2],argv[3],fs::absolute(argv[4]),mode);
  if (argc==6 && (mode=="--kernel-mp" || mode=="--kernel-mp-reference"))
    return TestKernelMP(argv[2],argv[3],argv[4],fs::absolute(argv[5]),
                        mode.ends_with("-reference"));
  if (argc==5 && (mode=="--staff-mode" || mode=="--staff-mode-reference" ||
                  mode=="--staff-mode-boot"))
    return TestStaffMode(argv[2],argv[3],fs::absolute(argv[4]),
                         mode.ends_with("-reference"),mode=="--staff-mode-boot");
  if (IsSpriteDrawingMode(mode))
    return TestSpriteDrawing(argc, argv, mode.ends_with("-reference"));
  if (argc == 5 && IsDistroBootMode(mode))
    return TestDistroBoot(argv[2], argv[3], fs::absolute(argv[4]),
                          DistroHardDrive(mode),
                          mode.ends_with("-reference"),mode,
                          mode=="--multicore-load" || mode=="--ostest-disk" || mode.starts_with("--ostest-multicore") ?
                              "4" : mode.starts_with("--light-table") ? "2" : "1");
  if ((argc==4 || argc==5) && (mode=="--file-diff" || mode=="--file-diff-reference"))
    return TestFileDiff(argc,argv,mode.ends_with("-reference"));
  if ((argc == 4 || argc == 5) &&
      (mode == "--doc-to-txt" || mode == "--doc-to-txt-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"),
                           {"doc-to-txt",
                            "/DocToTXTProbe.HC",
                            "",
                            "DTX ",
                            "DTX done",
                            "DTX done FF\n",
                            {},
                            true});
  if ((argc == 4 || argc == 5) && mode == "--dvd-installer-source") {
    try {
      for (auto name : {"BootDVD.HC", "BootDVDIns.HC", "DskISORedSea.HC"})
        VerifyHostModuleMedia(argv[3], fs::path("Adam/Opt/Boot") / name,
                              name, "Adam/Opt/Boot");
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n';
      return 1;
    }
    return TestTextProgram(argc, argv, false,
                           {"dvd-installer-source", "/DVDInstallerProbe.HC", "",
                            "DVD installer ", "DONE", "DVD installer 7F DONE\n",
                            {}, true});
  }
  if ((argc == 4 || argc == 5) &&
      (mode == "--store-order" || mode == "--store-order-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"),
                           {"store-order", "/StoreOrderProbe.HC", "",
                            "Store order ", "Store order ", "Store order 11 22 22 11\n",
                            {}, true});
  if ((argc == 4 || argc == 5) &&
      (mode == "--asm-directives" || mode == "--asm-directives-reference" || mode == "--asm-grammar" || mode == "--asm-grammar-reference"))
    return mode.starts_with("--asm-grammar") ? TestAsmGrammar(argc, argv, mode.ends_with("-reference"))
      : TestTextProgram(argc, argv, mode.ends_with("-reference"), asm_directive_probe);
  if ((argc == 4 || argc == 5) &&
      (mode == "--asm-float" || mode == "--asm-float-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"), asm_float_probe);
  if ((argc == 4 || argc == 5) &&
      (mode == "--asm-calls" || mode == "--asm-calls-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"), asm_call_probe);
  if ((argc == 4 || argc == 5) &&
      (mode == "--rip-address" || mode == "--rip-address-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"), rip_address_probe);
  if ((argc == 4 || argc == 5) &&
      (mode == "--doc-print" || mode == "--doc-print-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"), doc_print_probe);
  if (argc==4 || argc==5)
    if (const auto *probe=SingleFileProbe(mode))
      return TestSingleFile(argc,argv,mode.ends_with("-reference"),*probe);
  if ((argc==4 || argc==5) && (mode=="--doc-recalc-entries" || mode=="--doc-recalc-entries-reference"))
    return TestDocRecalcEntries(argc, argv, mode.ends_with("-reference"));
  if (mode == "--kernel-c" || mode == "--kernel-c-reference")
    return TestKernelC(argc, argv, mode.ends_with("-reference"));
  if ((argc == 4 || argc == 5) &&
      (mode == "--compiler-trace" || mode == "--compiler-trace-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"), compiler_trace_probe);
  if ((argc == 4 || argc == 5) &&
      (mode == "--compiler-pass-trace" || mode == "--compiler-pass-trace-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"), compiler_pass_trace_probe);
  if ((argc == 4 || argc == 5) &&
      (mode == "--stream-doc" || mode == "--stream-doc-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"),
                           {"stream-doc", "/StreamDocProbe.HC", "", "StreamDoc ", "DONE",
                            "StreamDoc 42 1 DONE\n", {}, true});
  if ((argc == 4 || argc == 5) && mode == "--stream-doc-aot")
    return TestTextProgram(argc, argv, false,
                           {"stream-doc-aot", "/StreamDocBuild.HC", "",
                            "StreamDoc AOT compile ", "StreamDoc AOT load ",
                            "StreamDoc AOT compile 0\nStreamDoc 42 1 DONE\n"
                            "StreamDoc AOT load 1\n", {}, true});
  if ((argc == 4 || argc == 5) && mode == "--aot-local-extern")
    return TestTextProgram(argc, argv, false,
                           {"aot-local-extern", "/AOTLocalExternBuild.HC", "",
                            "Local extern compile ", "DONE",
                            "Local extern compile 0 0\nLocal extern 3 DONE\n", {}, true});
  if ((argc == 4 || argc == 5) && mode == "--aot-zero-globals")
    return TestTextProgram(argc, argv, false,
                           {"aot-zero-globals", "/AOTZeroGlobalBuild.HC", "",
                            "AOT zero globals compile ", "AOT zero globals load ",
                            "AOT zero globals compile 0\nAOT zero globals 7 DONE\n"
                            "AOT zero globals load 1\n", {}, true});
  if ((argc == 4 || argc == 5) &&
      (mode == "--opaque-blot" || mode == "--opaque-blot-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"), blot_probes);
  if ((argc == 4 || argc == 5) &&
      (mode == "--window-coverage" || mode == "--window-coverage-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"),
                           {"coverage", "/WindowCoverageProbe.HC", "",
                            "Window coverage errors", "Window coverage errors",
                            "Window coverage errors 0\n", {}, true});
  if ((argc == 4 || argc == 5) &&
      (mode == "--doc-plain-toggle" || mode == "--doc-plain-toggle-reference"))
    return TestDocPlainToggle(argc, argv, mode.ends_with("-reference"));
  if (argc == 4 || argc == 5) {
    if (const auto *probe = TextProgramProbe(mode))
      return TestTextProgram(argc, argv, mode.ends_with("-reference"), *probe);
  }
  if ((argc == 4 || argc == 5) &&
      (mode == "--source-directives" || mode == "--source-directives-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"),
                           source_directives_probe);
  if ((argc == 4 || argc == 5) && IsLexQueryProbe(mode))
    return TestLexQueryProbe(argc, argv, mode);
  if ((argc == 4 || argc == 5) &&
      (mode == "--lex-expression" || mode == "--lex-expression-reference" ||
       mode == "--fixed-array-init" || mode == "--fixed-array-init-reference"))
    return TestTextProgram(argc, argv, mode.ends_with("-reference"),
                           mode.starts_with("--lex-expression") ? lex_expression_probe : fixed_array_init_probe);
  if (mode == "--editor-save" && (argc == 5 || argc == 6)) return TestEditorSave(argc, argv);
  if ((argc == 4 || argc == 5) && (mode == "--doc-run-key" || mode == "--doc-run-key-reference"))
    return TestDocRunKey(argc, argv, mode.ends_with("-reference"));
  if (argc==5 && (mode=="--hard-drive" || mode.starts_with("--boot-ram-")))
    return mode=="--hard-drive"?TestHDBoot(argv[2],argv[3],fs::absolute(argv[4])):TestBootRAM(argv,mode);
  if (argc==8 && mode=="--partition-boot-install")
    return TestHDInstall(argv[2],argv[3],argv[4],argv[5],argv[6],fs::absolute(argv[7]));
  if (argc==6 && mode=="--master-boot-install")
    return TestMHDInstall(argv[2],argv[3],argv[4],fs::absolute(argv[5]));
  if ((argc==4 || argc==5) && (mode=="--mount" || mode=="--mount-reference" ||
                             mode=="--mount-whole" || mode=="--mount-partition"))
    return TestMount(argc,argv,mode);
  if ((argc==4 || argc==5) && (mode=="--ata-report" || mode=="--ata-report-reference"))
    return TestATAReport(argc,argv,mode.ends_with("-reference"));
  if ((argc==4 || argc==5) && (mode=="--ata-lba48" || mode=="--ata-native-max-reference"))
    return TestATALBA48(argc,argv,mode.ends_with("-reference"));
  if ((argc==4 || argc==5) &&
      (mode=="--dsk-prt" || mode=="--dsk-prt-reference" || mode=="--dsk-prt-source"))
    return TestDskPrt(argc,argv,mode);
  if ((argc==4 || argc==5) &&
      (mode=="--ata-whole-device" || mode=="--ata-whole-device-reference"))
    return TestATAWhole(argc,argv,mode.ends_with("-reference"));
  if ((argc==5 || argc==6) &&
      (mode=="--ata-partitions" || mode=="--ata-partitions-reference"))
    return TestATAPartitions(argc,argv,mode.ends_with("-reference"));
  if ((argc==6 && mode=="--redsea-format") ||
      ((argc==6 || argc==7) && mode=="--redsea-format-reference"))
    return TestRedSeaFormat(argv[2],argv[3],argv[4],fs::absolute(argv[5]),
                            mode.ends_with("-reference"),argc==7?argv[6]:"T:/Home>");
  if ((argc == 4 || argc == 5) &&
      (mode == "--doc-clipboard" || mode == "--doc-clipboard-reference"))
    return TestDocClipboard(argc, argv, mode.ends_with("-reference"));
  if (argc == 6 && mode == "--boot-startup")
    return TestStartupBoot(argv[2], argv[3], argv[4], argv[5]);
  if ((argc == 4 || argc == 5) && mode == "--stock-once")
    return TestStockOnce(argc, argv);
  if (const auto desktop = StockDesktopMode(mode); desktop != CDesktopTest::None)
    return TestStockDesktop(argc, argv, mode.ends_with("-reference"), desktop);
  if ((argc == 4 || argc == 5) &&
      (mode == "--reboot" || mode == "--reboot-reference" ||
       mode == "--reboot-smp" || mode == "--reboot-smp-reference")) {
    const bool reference = mode.ends_with("-reference");
    const char *cpus = mode.starts_with("--reboot-smp") ? "4" : "1";
    char path[] = "/tmp/unholyos-reboot-XXXXXX";
    if (argc == 4 && !mkdtemp(path))
      return 1;
    const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
    try {
      fs::create_directories(dir);
      std::ofstream resets(dir / "reset-events.jsonl");
      Check(resets.good(), "Cannot open the QEMU reset log");
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false,
                  reference, true, {}, cpus);
      vm.Connect();
      const auto serial = dir / "serial.log";
      size_t offset = 0;
      for (auto action : {CDesktopTest::RebootCall, CDesktopTest::RebootKey,
                          CDesktopTest::RebootPrompt}) {
        vm.ResetDeadline(45s);
        auto boot = reference ? std::string{} : vm.Boot(serial, offset);
        if (!reference)
          offset = fs::file_size(serial);
        DriveCharacterGraphics(vm, dir, boot, reference,
                               false, false, false, false, false, false, false, false,
                               {}, {}, 0x20000000, {}, CStockStartup::None, action);
        if (action != CDesktopTest::RebootPrompt) {
          vm.ResetDeadline(12s);
          resets << vm.WaitGuestReset() << '\n';
          resets.flush();
          Check(resets.good(), "Cannot write the QEMU reset log");
        }
      }
      vm.Quit();
      resets.close();
      std::cout << "Reboot and Ctrl-Alt-Delete returned to the prompt with "
                << cpus << " vCPU(s)\n";
      if (argc == 4)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if ((argc == 5 || argc == 6) &&
      (mode == "--multiproc" || mode == "--multiproc-reference")) {
    const bool reference = mode.ends_with("-reference");
    char path[] = "/tmp/unholyos-multiproc-XXXXXX";
    if (argc == 5 && !mkdtemp(path))
      return 1;
    const auto dir = argc == 6 ? fs::absolute(argv[5]) : fs::path(path);
    try {
      const std::string count = argv[4];
      size_t parsed;
      const auto cpus = std::stoul(count, &parsed);
      Check(parsed == count.size() && cpus >= 1 && cpus <= 128,
            "Invalid QEMU CPU count");
      fs::create_directories(dir);
      if (!reference) {
        for (auto probe : {"MultiProcProbe.HC", "MultiProcIPIProbe.HC",
                           "MultiProcRestartProbe.HC", "ProfilerMPProbe.HC",
                           "PITTimerProbe.HC", "MPHashProbe.HC"})
          VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / probe, probe);
        for (const char *demo : {"Lock.HC", "Interrupts.HC"})
          VerifyHostModuleMedia(argv[3], fs::path("Demo/MultiCore") / demo, demo, "Demo/MultiCore");
      }
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false,
                  reference, false, {}, count.c_str());
      vm.Connect();
      DriveCharacterGraphics(vm, dir, reference ? "" : vm.Boot(dir / "serial.log"),
                             reference, false, false, false, false, false,
                             false, false, false, {}, {}, 0x20000000, {},
                             CStockStartup::None, CDesktopTest::MultiProc);
      vm.Quit();
      Check(ReadText(dir / "multicore-count.txt") == std::to_string(cpus) + "\n",
            "The guest started a different number of CPUs than QEMU supplied");
      if (argc == 5)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if ((argc == 4 || argc == 5) &&
      (mode == "--sprite-mesh" || mode == "--sprite-mesh-reference" ||
       mode == "--sprite-curves" || mode == "--sprite-curves-reference" ||
       mode == "--sprite-text" || mode == "--sprite-text-reference" ||
       mode == "--sprite-geometry" || mode == "--sprite-geometry-reference" ||
       mode == "--sprite-interpolation" ||
       mode == "--sprite-interpolation-reference" ||
       mode == "--doc-sprite-hit" || mode == "--doc-sprite-hit-reference" ||
       mode == "--doc-sprite-mesh" || mode == "--doc-sprite-mesh-reference" ||
       mode == "--grab-mouse" || mode == "--grab-mouse-reference" ||
       mode == "--sprite-code" || mode == "--sprite-code-reference")) {
    const bool reference = mode.ends_with("-reference");
    const bool curves = mode.starts_with("--sprite-curves");
    const bool sprite_text = mode.starts_with("--sprite-text");
    const bool geometry = mode.starts_with("--sprite-geometry");
    const bool interpolation = mode.starts_with("--sprite-interpolation");
    const bool doc_sprite_hit = mode.starts_with("--doc-sprite-hit");
    const bool doc_sprite_mesh = mode.starts_with("--doc-sprite-mesh");
    const bool grab_mouse = mode.starts_with("--grab-mouse");
    const bool sprite_code = mode.starts_with("--sprite-code");
    const char *probe = sprite_code ? "SpriteCodeProbe.HC"
                        : grab_mouse ? "GrabMouseProbe.HC"
                        : doc_sprite_mesh ? "DocSpriteMeshProbe.HC"
                        : doc_sprite_hit ? "DocSpriteHitProbe.HC"
                        : interpolation ? "SpriteInterpolationProbe.HC"
                        : geometry    ? "SpriteGeometryProbe.HC"
                        : sprite_text ? "SpriteTextProbe.HC"
                        : curves      ? "SpriteCurvesProbe.HC"
                                      : "SpriteMeshProbe.HC";
    char path[] = "/tmp/unholyos-sprite-XXXXXX";
    if (argc == 4 && !mkdtemp(path))
      return 1;
    const auto dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
    try {
      fs::create_directories(dir);
      if (!reference)
        VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / probe,
                              probe);
      if (!reference && sprite_text)
        VerifyHostModuleMedia(argv[3],"Linux/Fixtures/GrCompositeProbe.HC","GrCompositeProbe.HC");
      if (!reference && sprite_code) {
        VerifyHostModuleMedia(argv[3], "Demo/Graphics/SpriteText.HC",
                              "SpriteText.HC", "Demo/Graphics");
        for (const char *name:{"SpriteParseProbe.HC","SpriteTextEditProbe.HC",
                               "SpriteMenuProbe.HC","SpriteEdDirectProbe.HC",
                               "SpriteMainDirectProbe.HC"})
          VerifyHostModuleMedia(argv[3],fs::path("Linux/Fixtures")/name,name);
      }
      if (!reference && geometry)
        VerifyHostModuleMedia(argv[3], "Demo/Graphics/Extents.HC", "Extents.HC",
                              "Demo/Graphics");
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false,
                  reference);
      vm.Connect();
      DriveCharacterGraphics(
          vm, dir, reference ? "" : vm.Boot(dir / "serial.log"), reference,
          false, false, false, false, false, false, false, false, {}, {},
          0x20000000, {}, CStockStartup::None,
          sprite_code ? CDesktopTest::SpriteCode
          : grab_mouse ? CDesktopTest::GrabMouse
          : doc_sprite_mesh ? CDesktopTest::DocSpriteMesh
          : doc_sprite_hit ? CDesktopTest::DocSpriteHit
          : interpolation ? CDesktopTest::SpriteInterpolation
          : geometry    ? CDesktopTest::SpriteGeometry
          : sprite_text ? CDesktopTest::SpriteText
          : curves    ? CDesktopTest::SpriteCurves
                      : CDesktopTest::SpriteMesh);
      vm.Quit();
      if (argc == 4)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if ((argc == 4 || argc == 5) &&
      (mode == "--doc-tree" || mode == "--doc-tree-reference" ||
       mode == "--doc-tree-aot" || mode == "--registry" ||
       mode == "--registry-reference" || mode == "--once" ||
       mode == "--once-reference" || mode == "--popup-menus" ||
       mode == "--popup-menus-reference" || mode == "--ins-reg" ||
       mode == "--ins-reg-reference" || mode == "--startup-exec" ||
       mode == "--startup-exec-reference" || mode == "--training-input-reference" ||
       mode == "--file-editor-reference" || mode == "--key-map" ||
       mode == "--key-map-reference" || mode == "--dictionary-reference" ||
       mode == "--god-input" || mode == "--god-input-reference" ||
       mode == "--god-vocabulary" || mode == "--god-vocabulary-reference" ||
       mode == "--god-song" || mode == "--god-song-reference" ||
       mode == "--god-bible" || mode == "--god-bible-reference" ||
       mode == "--god-doodle" || mode == "--god-doodle-reference" ||
       mode == "--help-idx" || mode == "--help-idx-reference" ||
       mode == "--source-map" || mode == "--source-map-reference" ||
       mode == "--extern-frames" || mode == "--extern-frames-reference" ||
       mode == "--stack-frames" || mode == "--stack-frames-reference" ||
       mode == "--float-update" || mode == "--float-update-reference" ||
       mode == "--native-source-map" || mode == "--native-source-map-reference" ||
       mode == "--raw-vga" || mode == "--raw-vga-reference" ||
       mode == "--raw-reports" || mode == "--raw-reports-reference" ||
       mode == "--debugger" || mode == "--debugger-reference" ||
       mode == "--unhandled-exception" || mode == "--unhandled-exception-reference" ||
       mode == "--task-shortcuts" || mode == "--task-shortcuts-reference" ||
       mode == "--keyboard-shortcuts" || mode == "--keyboard-shortcuts-reference" ||
       mode == "--keyboard-callbacks" || mode == "--keyboard-callbacks-reference" ||
       mode == "--extended-ascii" || mode == "--extended-ascii-reference" ||
       mode == "--mouse-grid" || mode == "--mouse-grid-reference" ||
       mode == "--host-disc" || mode == "--host-disc-reference" ||
       mode == "--doc-graphics" || mode == "--doc-graphics-reference" ||
       mode == "--doc-highlight" || mode == "--doc-highlight-reference" ||
       mode == "--doc-macro" || mode == "--doc-macro-reference" ||
       mode == "--doc-find" || mode == "--doc-find-reference" ||
       mode == "--find-wizard" || mode == "--find-wizard-reference" ||
       mode == "--doc-renum-asm" || mode == "--doc-renum-asm-reference" ||
       mode == "--doc-undo" || mode == "--doc-undo-reference" ||
       mode == "--doc-border-labels" || mode == "--doc-border-labels-reference" ||
       mode == "--doc-border-title" || mode == "--doc-border-title-reference" ||
       mode == "--terminal-file-menu" || mode == "--terminal-file-menu-reference" ||
       mode == "--screencast-video" || mode == "--screencast-video-reference" ||
       mode == "--user-terminal" || mode == "--user-terminal-reference" ||
       mode == "--progress" || mode == "--progress-reference")) {
    const bool reference = mode.ends_with("-reference");
    const bool aot = mode.ends_with("-aot");
    const bool registry = mode.starts_with("--registry");
    const bool once = mode.starts_with("--once");
    const bool popup = mode.starts_with("--popup-menus");
    const bool ins_reg = mode.starts_with("--ins-reg");
    const bool startup_exec = mode.starts_with("--startup-exec");
    const bool key_map = mode.starts_with("--key-map");
    const bool god_input = mode.starts_with("--god-input");
    const bool god_vocabulary = mode.starts_with("--god-vocabulary");
    const bool god_song = mode.starts_with("--god-song");
    const bool god_bible = mode.starts_with("--god-bible");
    const bool god_doodle = mode.starts_with("--god-doodle");
    const bool help_idx = mode.starts_with("--help-idx");
    const auto map_probes=SourceMapProbes(mode);
    const bool native_source_map = mode.starts_with("--native-source-map");
    const bool raw_vga = mode.starts_with("--raw-vga");
    const bool raw_reports = mode.starts_with("--raw-reports");
    const bool unhandled = mode.starts_with("--unhandled-exception");
    const bool debugger = mode.starts_with("--debugger");
    const bool task_shortcuts = mode.starts_with("--task-shortcuts");
    const bool keyboard_shortcuts = mode.starts_with("--keyboard-shortcuts");
    const bool keyboard_callbacks = mode.starts_with("--keyboard-callbacks");
    const bool extended_ascii = mode.starts_with("--extended-ascii");
    const bool mouse_grid = mode.starts_with("--mouse-grid");
    const bool host_disc = mode.starts_with("--host-disc");
    const bool doc_graphics = mode.starts_with("--doc-graphics");
    const bool doc_highlight = mode.starts_with("--doc-highlight");
    const bool doc_macro = mode.starts_with("--doc-macro");
    const bool doc_find = mode.starts_with("--doc-find");
    const bool find_wizard = mode.starts_with("--find-wizard");
    const bool doc_renum_asm = mode.starts_with("--doc-renum-asm");
    const bool doc_undo = mode.starts_with("--doc-undo");
    const bool doc_border_labels = mode.starts_with("--doc-border-labels");
    const bool doc_border_title = mode.starts_with("--doc-border-title");
    const bool terminal_file_menu = mode.starts_with("--terminal-file-menu");
    const bool screencast = mode.starts_with("--screencast-video");
    const bool user_terminal = mode.starts_with("--user-terminal");
    const bool progress = mode.starts_with("--progress");
    char path[] = "/tmp/unholyos-document-XXXXXX";
    if (argc == 4 && !mkdtemp(path))
      return 1;
    const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
    try {
      fs::create_directories(dir);
      if (!reference && doc_find) {
        for (const char *name:{"DocFindProbe.HC","DocFilterProbe.HC"})
          VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures/")+name,name);
      } else if (!reference && find_wizard) {
        VerifyHostModuleMedia(argv[3], "Adam/AExts.HC", "AExts.HC", "Adam");
      } else if (!reference && doc_renum_asm) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocRenumAsmProbe.HC",
                              "DocRenumAsmProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocCodeToolsProbe.HC",
                              "DocCodeToolsProbe.HC");
      } else if (!reference && doc_undo) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocUndoProbe.HC",
                              "DocUndoProbe.HC");
      } else if (!reference && progress) {
        VerifyHostModuleMedia(argv[3], "Demo/Progress.HC", "Progress.HC", "Demo");
      } else if (!reference && doc_graphics) {
        VerifyHostModuleMedia(argv[3], "Demo/Graphics/Doodle.HC", "Doodle.HC", "Demo/Graphics");
      } else if (!reference && screencast) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/WallPaperProbe.HC",
                              "WallPaperProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ScreenCastVideoProbe.HC",
                              "ScreenCastVideoProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ScreenCastClockProbe.HC",
                              "ScreenCastClockProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ScreenCastAudioProbe.HC",
                              "ScreenCastAudioProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ScreenCastDiffProbe.HC",
                              "ScreenCastDiffProbe.HC");
      } else if (!reference && popup) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/PopupProbe.HC",
                              "PopupProbe.HC");
        VerifyHostModuleMedia(argv[3], "Demo/DolDoc/MenuBttn.HC",
                              "MenuBttn.HC", "Demo/DolDoc");
      } else if (!reference && ins_reg) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/InsRegProbe.HC",
                              "InsRegProbe.HC");
      } else if (!reference && startup_exec) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/StartupExecProbe.HC",
                              "StartupExecProbe.HC");
      } else if (!reference && god_vocabulary) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/GodVocabularyProbe.HC",
                              "GodVocabularyProbe.HC");
      } else if (!reference && raw_vga) {
        for (const auto &probe : raw_vga_probes)
          VerifyHostModuleMedia(argv[3], std::string("Linux/Fixtures") + probe.source,
                                probe.source + 1);
      } else if (!reference && raw_reports) {
        for (const auto &probe : raw_report_probes)
          VerifyHostModuleMedia(argv[3], std::string("Linux/Fixtures") + probe.source,
                                probe.source + 1);
      } else if (!reference && native_source_map) {
        VerifyHostModuleMedia(argv[3],"Linux/Fixtures/FunctionSizeProbe.HC","FunctionSizeProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/UnholyCPPMapProbe.HC",
                              "UnholyCPPMapProbe.HC");
        VerifyHostModuleMedia(argv[3], "Kernel/KernelA.UHPP", "KernelA.UHPP", "Kernel");
        VerifyHostModuleMedia(argv[3], "Kernel/KernelA.inc", "KernelA.inc", "Kernel");
        VerifyHostModuleMedia(argv[3], "Kernel/Mem/MAllocFree.UCPP", "MAllocFree.UCPP",
                              "Kernel/Mem");
        VerifyHostModuleMedia(argv[3], "Compiler/CMain.UCPP", "CMain.UCPP", "Compiler");
      } else if (!reference && !map_probes.empty()) {
        for (const auto &probe : map_probes)
          VerifyHostModuleMedia(argv[3], std::string("Linux/Fixtures") + probe.source,
                                probe.source + 1);
      } else if (!reference && help_idx) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/HelpIdxProbe.HC",
                              "HelpIdxProbe.HC");
        VerifyHostModuleMedia(argv[3], "Doc/HelpSystem.DD", "HelpSystem.DD", "Doc");
      } else if (!reference && god_doodle) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/GodDoodleProbe.HC",
                              "GodDoodleProbe.HC");
      } else if (!reference && god_bible) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/GodBibleProbe.HC",
                              "GodBibleProbe.HC");
      } else if (!reference && god_song) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/GodSongProbe.HC",
                              "GodSongProbe.HC");
      } else if (!reference && god_input) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/GodInputProbe.HC",
                              "GodInputProbe.HC");
        VerifyHostModuleMedia(argv[3], "Adam/God/HSNotes.DD", "HSNotes.DD",
                              "Adam/God");
      } else if (!reference && key_map) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/KeyMapProbe.HC",
                              "KeyMapProbe.HC");
      } else if (!reference && once) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/OnceProbe.HC",
                              "OnceProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/OnceHome.HC",
                              "Once.HC", "Home");
      } else if (!reference && registry) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/RegistryProbe.HC",
                              "RegistryProbe.HC");
        VerifyHostModuleMedia(argv[3], "Demo/RegistryDemo.HC",
                              "RegistryDemo.HC", "Demo");
      } else if (!reference && !debugger && !unhandled && !task_shortcuts &&
                 !user_terminal && !keyboard_shortcuts && !keyboard_callbacks &&
                 !extended_ascii && !mouse_grid && !screencast && !host_disc &&
                 !doc_highlight && !doc_macro && !doc_find && !doc_renum_asm && !doc_border_labels &&
                 !doc_border_title && !terminal_file_menu) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocTreeProbe.HC",
                              "DocTreeProbe.HC");
        if (aot)
          VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocTreeAOTProbe.HC",
                                "DocTreeAOTProbe.HC");
      }
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false, reference);
      vm.Connect();
      std::span<const CTextProbe> probes = doc_tree_probes;
      if (registry)
        probes = reference ? registry_reference_probes : registry_probes;
      else if (once)
        probes = once_probes;
      else if (popup)
        probes = popup_probes;
      else if (ins_reg)
        probes = ins_reg_probes;
      else if (startup_exec)
        probes = startup_exec_probes;
      else if (mode == "--training-input-reference")
        probes = training_input_probes;
      else if (mode == "--file-editor-reference")
        probes = file_editor_probes;
      else if (key_map)
        probes = key_map_probes;
      else if (god_input)
        probes = god_input_probes;
      else if (god_vocabulary)
        probes = god_vocabulary_probes;
      else if (god_song)
        probes = god_song_probes;
      else if (god_bible)
        probes = god_bible_probes;
      else if (god_doodle)
        probes = god_doodle_probes;
      else if (help_idx)
        probes = help_idx_probes;
      else if (raw_vga)
        probes = raw_vga_probes;
      else if (raw_reports)
        probes = raw_report_probes;
      else if (!map_probes.empty())
        probes=map_probes;
      else if (native_source_map || debugger || unhandled || task_shortcuts ||
               user_terminal || keyboard_shortcuts || keyboard_callbacks ||
               extended_ascii || mouse_grid || screencast || host_disc || doc_graphics ||
               doc_highlight || doc_macro || doc_find || doc_renum_asm || doc_undo ||
               doc_border_labels || doc_border_title || terminal_file_menu)
        probes = {};
      else if (mode == "--dictionary-reference")
        probes = dictionary_probes;
      else if (aot)
        probes = doc_tree_aot_probes;
      DriveCharacterGraphics(vm, dir, reference ? "" : vm.Boot(dir / "serial.log"),
                             reference, false, false, false, false, false,
                             false, false, false, probes, {}, 0x20000000,
                             once && !reference ? "Once startup 2A 2 2" : "",
                             CStockStartup::None,
                             keyboard_shortcuts ? CDesktopTest::KeyboardShortcuts :
                             keyboard_callbacks ? CDesktopTest::KeyboardCallbacks :
                             extended_ascii ? CDesktopTest::ExtendedASCII :
                             mouse_grid ? CDesktopTest::MouseGrid :
                             host_disc ? CDesktopTest::HostDisc :
                             doc_graphics ? CDesktopTest::DocGraphics :
                             doc_highlight ? CDesktopTest::DocHighlight :
                             doc_macro ? CDesktopTest::DocMacro :
                             doc_find ? CDesktopTest::DocFind :
                             find_wizard ? CDesktopTest::FindWizard :
                             doc_renum_asm ? CDesktopTest::DocRenumAsm :
                             doc_undo ? CDesktopTest::DocUndo :
                             doc_border_labels ? CDesktopTest::DocBorderLabels :
                             doc_border_title ? CDesktopTest::DocBorderTitle :
                             terminal_file_menu ? CDesktopTest::TerminalFileMenu :
                             screencast ? CDesktopTest::ScreenCastVideo :
                             user_terminal ? CDesktopTest::UserTerminal :
                             task_shortcuts ? CDesktopTest::TaskShortcuts :
                             unhandled ? CDesktopTest::UnhandledException :
                             debugger ? CDesktopTest::Debugger :
                             progress ? CDesktopTest::Progress :
                             native_source_map ? CDesktopTest::NativeSourceMap :
                                                 CDesktopTest::None);
      vm.Quit();
      if (argc == 4)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if ((argc==4 || argc==5) && (mode=="--cpu-workers" || mode=="--cpu-workers-reference"))
    return TestCPUWorkers(argc,argv,mode.ends_with("-reference"));
  if ((argc == 4 || argc == 5) &&
      (mode == "--adam-startup" || mode == "--adam-startup-reference" ||
       mode == "--gr-text-composition" || mode == "--gr-text-composition-reference" ||
       mode == "--gr-math-defaults" || mode == "--gr-math-defaults-reference" ||
       mode == "--endian" || mode == "--endian-reference" ||
       mode == "--dev-info" || mode == "--dev-info-reference" ||
       mode == "--dev-info-source" || mode == "--dev-info-source-reference" ||
       mode == "--pci-bios" || mode == "--pci-bios-reference" ||
       mode == "--cpu-rep" || mode == "--cpu-rep-reference")) {
    const bool reference = mode.ends_with("-reference");
    std::span<const CTextProbe> probes = adam_startup_probes;
    const bool source_report = mode.starts_with("--dev-info-source");
    if (source_report) probes = dev_info_source_probes;
    else if (mode.starts_with("--gr-text-composition")) probes = gr_text_composition_probes;
    else if (mode.starts_with("--gr-math-defaults")) probes = gr_math_default_probes;
    else if (mode.starts_with("--dev-info"))
      probes = dev_info_probes;
    else if (mode.starts_with("--pci-bios"))
      probes = pci_bios_probes;
    else if (mode.starts_with("--cpu-rep")) probes = cpu_rep_probes;
    else if (mode.starts_with("--endian"))
      probes = endian_probes;
    char path[] = "/tmp/unholyos-adam-startup-XXXXXX";
    if (argc == 4 && !mkdtemp(path))
      return 1;
    const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
    try {
      if (mode == "--adam-startup") {
        VerifyHostModuleMedia(argv[3],"Adam/AExts.HC","AExts.HC","Adam");
        VerifyHostModuleMedia(argv[3],"Adam/Training.HC","Training.HC","Adam");
        VerifyHostModuleMedia(argv[3],"Adam/AMathODE.HC","AMathODE.HC","Adam");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrInitA.HC","GrInitA.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/Gr.HH","Gr.HH","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrExt.HC","GrExt.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrGlbls.HC","GrGlbls.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrTextBase.HC","GrTextBase.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrAsm.HC","GrAsm.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrPalette.HC","GrPalette.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrDC.HC","GrDC.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrInitB.HC","GrInitB.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrMath.HC","GrMath.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrScrn.HC","GrScrn.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Adam/Gr/GrBitMap.HC","GrBitMap.HC","Adam/Gr");
        VerifyHostModuleMedia(argv[3],"Doc/Tips.DD","Tips.DD","Doc");
      }
      fs::create_directories(dir);
      if (mode == "--dev-info-source") {
        VerifyHostModuleMedia(argv[3], "Adam/DevInfo.HC", "DevInfo.HC", "Adam");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DevInfoProbe.HC", "DevInfoProbe.HC");
      }
      if (!reference)
        for (const auto &probe : probes)
          VerifyHostModuleMedia(argv[3], std::string("Linux/Fixtures") + probe.source,
                                probe.source + 1);
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false, reference);
      vm.Connect();
      const CModuleFile report_files[]{
          {"Adam/DevInfo.HC", "Adam/DevInfo.HC", "dev-info-source"},
          {"Linux/Fixtures/DevInfoProbe.HC", "DevInfoProbe.HC", "dev-info-probe"}};
      const auto boot=reference ? "" : vm.Boot(dir / "serial.log");
      if (mode=="--adam-startup") {
        const auto &layout=gr_text_composition_probes[1];
        CheckProgramOutput(boot,layout.source,layout.expected,'1');
        CheckProgramOutput(boot,"/GrLayoutProbe.BIN.Z",layout.expected,'1');
      }
      DriveCharacterGraphics(vm,dir,boot,
                             reference, false, false, false, false, false,
                             false, false, false, probes,
                             reference && source_report ? std::span(report_files) :
                                                          std::span<const CModuleFile>{});
      vm.Quit();
      if (argc == 4)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if (argc==8 && std::string_view(argv[1])=="--kernel-cfg") {
    try {
      TestKernelCfgBoot(argv[2],argv[3],argv[4],argv[5],argv[6],
                        fs::absolute(argv[7]));
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n';
      return 1;
    }
  }
  if (argc==5 && (mode=="--text-desktop" || mode=="--text-desktop-reference"))
    return TestTextDesktop(argv[2],argv[3],fs::absolute(argv[4]),mode.ends_with("-reference"));
  if ((argc == 5 || argc == 6) && mode == "--compiler-failures") {
    try {
      TestCompilerFailures(argv[2], argv[3], argv[4], argc == 6 ? argv[5] : "");
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n';
      return 1;
    }
  }
  if (((argc == 5 || argc == 6) &&
       (std::string_view(argv[1]) == "--host-module" ||
        std::string_view(argv[1]) == "--host-module-reference" ||
        std::string_view(argv[1]) == "--native-import")) ||
      ((argc == 6 || argc == 7) &&
       (std::string_view(argv[1]) == "--native-import-reference" ||
        std::string_view(argv[1]) == "--late-import" ||
        std::string_view(argv[1]) == "--late-import-reference" ||
        std::string_view(argv[1]) == "--load-api" ||
        std::string_view(argv[1]) == "--load-api-reference" ||
        std::string_view(argv[1]) == "--load-pass2" ||
        std::string_view(argv[1]) == "--load-pass2-reference"))) {
    const bool reference = std::string_view(argv[1]).ends_with("-reference");
    const bool native_import =
        std::string_view(argv[1]).starts_with("--native-import");
    const bool late_import =
        std::string_view(argv[1]).starts_with("--late-import");
    const bool load_api = std::string_view(argv[1]).starts_with("--load-api");
    const bool load_pass2 =
        std::string_view(argv[1]).starts_with("--load-pass2");
    const bool holyc_source = load_api || load_pass2;
    const bool has_provider = late_import || holyc_source;
    const int capture_arg =
        has_provider || (native_import && reference) ? 6 : 5;
    const char *name = load_pass2      ? "load-pass2"
                       : load_api      ? "load-api"
                       : late_import   ? "late-import"
                       : native_import ? "native-import"
                                       : "host-module";
    const char *guest_name = load_api ? "LoadApiConsumer.BIN"
                             : late_import || load_pass2
                                 ? "LateImportConsumer.BIN"
                             : native_import ? "NativeImportProbe.BIN"
                                             : "HostModuleProbe.BIN";
    std::span<const CTextProbe> probes = host_module_probes;
    if (native_import)
      probes = native_import_probes;
    else if (late_import)
      probes = late_import_probes;
    else if (load_api)
      probes = load_api_probes;
    else if (load_pass2)
      probes = load_pass2_probes;
    char path[] = "/tmp/unholyos-host-module-XXXXXX";
    if (argc == capture_arg && !mkdtemp(path))
      return 1;
    const fs::path dir =
        argc > capture_arg ? fs::absolute(argv[capture_arg]) : fs::path(path);
    try {
      fs::create_directories(dir);
      if (!reference) {
        VerifyHostModuleMedia(argv[3], argv[4], guest_name);
        if (native_import)
          for (auto name : {"CallABIProbe.HC", "PortHashABIProbe.HC", "D3VectorProbe.HC",
                            "KernelFieldProbe.HC", "BitTableProbe.HC", "HashListProbe.HC",
                            "HashSizeProbe.HC", "HashLogicalProbe.HC", "MemoryLabelProbe.HC", "APEntryProbe.HC"})
            VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / name, name);
        if (has_provider)
          VerifyHostModuleMedia(argv[3], argv[5], "LateImportProvider.BIN");
        if (holyc_source)
          VerifyHostModuleMedia(
              argv[3], std::string("Linux/Fixtures") + probes[0].source,
              probes[0].source + 1);
      }
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false,
                  reference);
      vm.Connect();
      if (reference) {
        const CModuleFile modules[]{
            {fs::absolute(argv[4]), guest_name,
             load_pass2    ? "load-pass2-consumer"
             : load_api    ? "load-api-consumer"
             : late_import ? "late-import-consumer"
                           : name},
            {native_import || has_provider ? fs::absolute(argv[5]) : fs::path{},
             has_provider ? "LateImportProvider.BIN"
                          : "NativeImportReference.BIN",
             load_pass2    ? "load-pass2-provider"
             : load_api    ? "load-api-provider"
             : late_import ? "late-import-provider"
                           : "native-import-reference"}};
        DriveCharacterGraphics(
            vm, dir, "", true, false, false, false, false, false, false, false,
            false, probes,
            std::span(modules, native_import || has_provider ? 2 : 1));
      } else {
        const auto serial = vm.Boot(dir / "serial.log");
        if (native_import) {
          Check(serial.find("UnholyOS: call ABI checks passed\r\n") !=
                    std::string::npos,
                "HolyC call ABI checks failed");
          Check(serial.find("UnholyOS: port and hash ABI checks passed\r\n") !=
                    std::string::npos,
                "HolyC port and hash ABI checks failed");
          Check(serial.find("Kernel field ABI FF DONE\n") != std::string::npos,
                "HolyC kernel field ABI checks failed");
          Check(serial.find("Bit table ABI 7 DONE\n") != std::string::npos,
                "HolyC bit table ABI checks failed");
          Check(serial.find("Hash list ABI 3F DONE\n") != std::string::npos,
                "HolyC hash list ABI checks failed");
          Check(serial.find("Hash size 1F DONE\nHash sort 1 DONE\n") != std::string::npos,
                "HolyC hash table size or sort checks failed");
          Check(serial.find("Hash logical F DONE\n") != std::string::npos,
                "HolyC hash entry size checks failed");
          Check(serial.find("Memory label ABI 1F DONE\n") != std::string::npos,
                "HolyC memory label ABI checks failed");
          Check(serial.find("AP entry ABI 3 DONE\n") != std::string::npos,
                "HolyC AP entry ABI checks failed");
          const auto d3_source = serial.find("D3 ABI FFF DONE\n");
          const auto d3_aot = serial.find("UnholyOS: executing /D3VectorProbe.BIN.Z\r\n");
          Check(d3_source != std::string::npos && d3_aot != std::string::npos &&
                    d3_source < d3_aot &&
                    serial.find("D3 ABI FFF DONE\n", d3_aot) != std::string::npos,
                "HolyC vector results differ in source or loaded AOT code");
        }
        const auto first = serial.find(probes[0].first);
        const auto finish =
            std::string(probes[0].finish) + (holyc_source ? "\n" : "\r\n");
        const auto last = serial.find(finish, first);
        Check(first != std::string::npos && last != std::string::npos,
              "Missing native host module report");
        if (holyc_source) {
          const auto media = serial.find(
              load_pass2 ? "UnholyOS: LoadPass2 input bytes verified\r\n"
                         : "UnholyOS: Load API input bytes verified\r\n");
          const auto source = std::string(probes[0].source);
          const auto begin =
              serial.find("UnholyOS: executing " + source + "\r\n");
          const auto end = serial.find("UnholyOS: finished " + source +
                                       ", checks 0x0000000000000001\r\n");
          Check(media != std::string::npos && begin != std::string::npos &&
                    end != std::string::npos && media < begin &&
                    begin < first && last < end,
                "Loader source did not complete after exact input staging");
        }
        auto output = serial.substr(first, last + finish.size() - first);
        std::erase(output, '\r');
        std::ofstream file(dir / (std::string(name) + "-native.txt"));
        file << output;
        file.close();
        Check(bool(file), "Could not record native host module output");
        std::cout << output;
        Check(output == probes[0].expected,
              "Native host module results differ");
      }
      vm.Quit();
      if (argc == capture_arg)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << ReadText(dir / "serial.log") << error.what() << '\n'
                << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if ((argc == 5 || argc == 6) &&
      (mode == "--dictionary-install" || mode == "--dictionary-install-reference" ||
       mode == "--dictionary-retry" || mode == "--dictionary-write-failure")) {
    const bool reference = mode.ends_with("-reference");
    const bool write_failure = mode == "--dictionary-write-failure";
    char path[] = "/tmp/unholyos-dictionary-install-XXXXXX";
    if (argc == 5 && !mkdtemp(path))
      return 1;
    const auto dir = argc == 6 ? fs::absolute(argv[5]) : fs::path(path);
    try {
      fs::create_directories(dir);
      const auto original = FileRead(argv[4]);
      const auto disk = dir / "owned.img";
      fs::copy_file(argv[4], disk);
      fs::path fault;
      if (write_failure || mode == "--dictionary-retry") {
        // This fixture puts ACDefs.DATA at LBA 27078. Fail 8.9 MB into its write.
        constexpr uint64_t definitions_lba = 27078, written_sectors = 8948736 / 512;
        fault = dir / "ata-error.conf";
        WriteQemuDiskFault(fault, "write_aio", definitions_lba + written_sectors,
                           !write_failure);
      }
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, disk, true, reference,
                  false, fault);
      vm.Connect();
      DriveCharacterGraphics(vm, dir, reference ? "" : vm.Boot(dir / "serial.log"),
                             reference, false, false, false, false, false,
                             false, false, false, {}, {}, 0x20000000, {},
                             CStockStartup::None, write_failure
                                 ? CDesktopTest::DictionaryWriteFailure
                                 : CDesktopTest::DictionaryInstall);
      vm.Quit();
      const auto written = FileRead(disk);
      constexpr size_t fat1 = 2080 * 512, fat2 = 2593 * 512, fat_bytes = 513 * 512;
      Check(written.size() == original.size() && written != original,
            "The dictionary did not reach the scratch disk");
      Check(written.size() >= fat2 + fat_bytes &&
                std::equal(written.begin() + fat1, written.begin() + fat2,
                           written.begin() + fat2),
            "The dictionary disk FAT mirrors differ");
      if (write_failure) {
        Check(std::equal(written.begin() + fat1, written.begin() + fat2 + fat_bytes,
                         original.begin() + fat1),
              "The failed dictionary write left allocated clusters");
        std::cout << "Both FAT copies match the original after the failed dictionary write\n";
      }
      Check(FileRead(argv[4]) == original, "The dictionary disk fixture was modified");
      if (argc == 5)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if ((argc == 5 || argc == 6) &&
      (mode == "--dictionary-generator" || mode == "--dictionary-generator-check" ||
       mode == "--dictionary-generator-reference" || mode == "--dictionary-generator-reference-check" ||
       mode == "--dictionary-generator-holyc" || mode == "--dictionary-generator-holyc-check")) {
    const bool reference = mode.starts_with("--dictionary-generator-reference");
    char path[] = "/tmp/unholyos-dictionary-generator-XXXXXX";
    if (argc == 5 && !mkdtemp(path))
      return 1;
    const auto dir = argc == 6 ? fs::absolute(argv[5]) : fs::path(path);
    try {
      fs::create_directories(dir);
      CMonitor vm(argv[2], argv[3], dir, "pc", "1536", false, argv[4], false, reference);
      vm.Connect();
      const auto test = mode.starts_with("--dictionary-generator-holyc")
                            ? CDesktopTest::DictionaryGeneratorHolyC
                            : CDesktopTest::DictionaryGenerator;
      DriveCharacterGraphics(vm, dir, reference ? "" : vm.Boot(dir / "serial.log"),
                             reference, false, false, false, false, false,
                             false, false, false, {}, {}, 0x60000000, {},
                             CStockStartup::None, test);
      vm.Quit();
      if (mode.ends_with("-check")) {
        // Captured from the unmodified generator on the pinned TempleOS DVD.
        const auto terminal = ReadText(dir / "generator-terminal.txt");
        Check(terminal.find("Largest Entry :63") != std::string::npos &&
                  terminal.find("Word Count    :5") != std::string::npos,
              "The dictionary generator diagnostics differ from TempleOS");
        const struct {
          const char *name;
          size_t size;
          uint64_t hash;
        } expected[]{
            {"DICTIONARY2.DD", 475, 0x700e401cd58283eaULL},
            {"ACDefs.DATA", 233, 0x23620a3dec91e945ULL},
            {"ACWords.DATA", 40, 0xd1bbb700dc38302bULL}};
        for (const auto &file : expected) {
          const auto bytes = FileRead(dir / file.name);
          uint64_t hash = 14695981039346656037ULL;
          for (auto ch : bytes)
            hash = (hash ^ ch) * 1099511628211ULL;
          if (bytes.size() != file.size || hash != file.hash)
            throw std::runtime_error(std::string(file.name) + " differs from TempleOS");
        }
        std::cout << "All three dictionary generator fixture outputs match TempleOS\n";
      }
      if (argc == 5)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if ((argc == 4 || argc == 5) &&
      (mode == "--menu-diagnostic" || mode == "--menu-diagnostic-reference" ||
       mode == "--compiler-diagnostic" || mode == "--compiler-diagnostic-reference" ||
       mode == "--extern-import-option" || mode == "--extern-import-option-reference" ||
       mode == "--aot-data-heap" || mode == "--aot-data-heap-reference" ||
       mode == "--aot-heap-static-init" || mode == "--aot-heap-static-init-reference" ||
       mode == "--array-cast" || mode == "--array-cast-reference" ||
       mode == "--top-statements" || mode == "--top-statements-reference" ||
       mode == "--mixed-chain" || mode == "--mixed-chain-reference" ||
       mode == "--compiler-warning" || mode == "--compiler-warning-reference" ||
       mode == "--compiler-parser-warning" || mode == "--compiler-parser-warning-reference"))
    return TestCompilerDiagnostics(argc, argv, mode);
  if ((argc==5 || argc==6) &&
      (std::string_view(argv[1])=="--database-persistent" ||
       std::string_view(argv[1])=="--database-persistent-reference")) {
    const bool reference=std::string_view(argv[1]).ends_with("-reference");
    char path[]="/tmp/unholyos-database-disk-XXXXXX";
    if (argc==5 && !mkdtemp(path)) return 1;
    fs::path dir=argc==6?fs::absolute(argv[5]):fs::path(path),disk=dir/"owned.img";
    try {
      fs::create_directories(dir);
      auto original=FileRead(argv[4]);
      constexpr size_t fat1=2080*512,fat2=2593*512,fat_bytes=513*512;
      Check(original.size()==68699136,"Wrong database FAT32 fixture geometry");
      fs::copy_file(argv[4],disk);
      auto expected=original;
      for (unsigned pass=0;pass<2;pass++) {
        auto run=dir/(pass?"reboot":"write");
        fs::create_directory(run);
        CMonitor vm(argv[2],argv[3],run,"pc","512",false,disk,true,reference);
        vm.Connect();
        DriveDataBase(vm,run,reference?"":vm.Boot(run/"serial.log"),reference,false,true,pass!=0);
        vm.Quit();
        auto actual=FileRead(disk);
        Check(actual.size()==original.size(),"Database disk size changed");
        Check(std::equal(actual.begin()+fat1,actual.begin()+fat1+fat_bytes,
                         actual.begin()+fat2),"Database FAT mirrors differ");
        Check(std::equal(actual.begin(),actual.begin()+2049*512,original.begin()),
              "Database changed the MBR or boot sector");
        VerifyDatabaseRecords(actual);
        if (pass) Check(actual==expected,"Reading the saved database changed disk bytes");
        else {
          Check(actual!=original,"Database did not reach the disk");
          expected=std::move(actual);
        }
      }
      Check(FileRead(argv[4])==original,"Original database disk was modified");
      std::cout<<"Verified original DataBase.HC persistent records and cold reboot\n";
      if (argc==5) fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
      return 1;
    }
  }
  if ((argc==5 || argc==6) &&
      (std::string_view(argv[1])=="--fat32-image" ||
       std::string_view(argv[1])=="--fat32-image-reference")) {
    bool reference=std::string_view(argv[1]).ends_with("-reference");
    char path[]="/tmp/unholyos-fat32-image-XXXXXX";
    if (argc==5 && !mkdtemp(path)) return 1;
    fs::path dir=argc==6?fs::absolute(argv[5]):fs::path(path);
    try {
      fs::create_directories(dir);
      auto original=FileRead(argv[4]);
      auto disk=dir/"owned.img";
      fs::copy_file(argv[4],disk);
      if (!reference)
        VerifyHostModuleMedia(argv[3],"Linux/Fixtures/Fat32ImageProbe.HC",
                              "Fat32ImageProbe.HC");
      for (unsigned pass=0;pass<2;pass++) {
        auto run=dir/(pass?"reboot":"write");
        fs::create_directory(run);
        CMonitor vm(argv[2],argv[3],run,"pc","512",false,disk,true,reference);
        vm.Connect();
        if (reference)
          DriveCharacterGraphics(vm,run,"",true,false,false,false,false,false,
                                 false,false,false,
                                 std::span<const CTextProbe>(fat32_image_probes).subspan(pass,1));
        else
          CheckBootSourceProbe(vm.Boot(run/"serial.log"),fat32_image_probes[pass],run);
        vm.Quit();
        Check(FileRead(disk)!=original,"FAT32 image did not reach disk");
      }
      Check(FileRead(argv[4])==original,"Original FAT32 image was modified");
      if (argc==5) fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
      return 1;
    }
  }
  if ((argc==5 || argc==6) &&
      (mode=="--fat32-cluster" || mode=="--fat32-cluster-reference" ||
       mode=="--fat32-long-slot" || mode=="--fat32-long-slot-reference" ||
       mode=="--fat32-run-retry" || mode=="--fat32-run-retry-reference" ||
       mode=="--drive-init" || mode=="--drive-init-reference" ||
       mode=="--fat32-cluster-protect" || mode=="--fat32-cluster-protect-reference" ||
       mode=="--fat-sector-cache" || mode=="--fat-sector-cache-reference" ||
       mode=="--disk-check" || mode=="--disk-check-reference" ||
       mode=="--disk-check-source")) {
    bool reference=mode.ends_with("-reference");
    bool sector_cache=mode.starts_with("--fat-sector-cache");
    bool disk_check=mode.starts_with("--disk-check");
    bool disk_check_source=mode=="--disk-check-source";
    std::span<const CTextProbe> probes=sector_cache
        ? std::span<const CTextProbe>(fat_sector_cache_probes)
        : mode.starts_with("--fat32-run-retry") ? std::span(&fat_retry_probe,1)
        : mode.starts_with("--fat32-long-slot") ? std::span(&fat_long_slot_probe,1)
        : disk_check_source ? std::span(disk_check_probes).first(1)
        : disk_check ? std::span<const CTextProbe>(disk_check_probes)
        : mode.starts_with("--drive-init") ? std::span<const CTextProbe>(drive_init_probes)
                     : mode.starts_with("--fat32-cluster-protect") ? std::span<const CTextProbe>(fat_cluster_protect_probes)
                     : std::span<const CTextProbe>(fat_cluster_probes);
    char path[]="/tmp/unholyos-fat32-cluster-XXXXXX";
    if (argc==5 && !mkdtemp(path)) return 1;
    fs::path dir=argc==6 ? fs::absolute(argv[5]) : fs::path(path);
    try {
      fs::create_directories(dir);
      const auto original=FileRead(argv[4]);
      if (disk_check_source) {
        VerifyHostModuleMedia(argv[3], "Adam/ABlkDev/DskChk.HC", "DskChk.HC", "Adam/ABlkDev");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DskChkProbe.HC", "DskChkProbe.HC",
                              "Linux/Fixtures");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DskChkSourceProbe.HC", "DskChkProbe.HC");
      } else if (!reference)
        for (const auto &probe:probes)
          VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures")+probe.source,
                                probe.source+1);
      CMonitor vm(argv[2],argv[3],dir,"pc","512",false,argv[4],false,reference);
      vm.Connect();
      if (reference)
        DriveCharacterGraphics(vm,dir,"",true,false,false,false,false,false,
                               false,false,false,sector_cache ? probes.first(probes.size()-fat_sector_native_count) : probes);
      else {
        auto boot=vm.Boot(dir/"serial.log");
        for (const auto &probe:probes)
          CheckBootSourceProbe(boot,probe,dir);
      }
      vm.Quit();
      Check(FileRead(argv[4])==original,"Original FAT32 snapshot was modified");
      if (argc==5) fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if (argc==5 && (std::string_view(argv[1])=="--fat32-write" ||
                  std::string_view(argv[1])=="--fat32-stream" ||
                  std::string_view(argv[1])=="--fat32-tree" ||
                  std::string_view(argv[1])=="--fat32-format")) {
    bool format=std::string_view(argv[1])=="--fat32-format";
    bool stream=std::string_view(argv[1])=="--fat32-stream";
    bool tree=std::string_view(argv[1])=="--fat32-tree";
    char path[]="/tmp/unholyos-fat32-write-XXXXXX";
    if (!mkdtemp(path)) return 1;
    fs::path dir=path,disk=dir/"owned.img";
    try {
      auto original=FileRead(argv[4]);
      size_t fat1=2080*512,fat2=(format?3113:2593)*512,
             fat_bytes=(format?1033:513)*512;
      Check(original.size()==68699136,"Wrong writable FAT32 geometry");
      fs::copy_file(argv[4],disk);
      auto expected=original;
      for (unsigned pass=0;pass<2;pass++) {
        auto run=dir/(pass?"reboot":"write");
        fs::create_directory(run);
        CMonitor vm(argv[2],argv[3],run,"pc","512",false,disk,true);
        vm.Connect();
        if (format) vm.ResetDeadline(180s);
        auto output=vm.Boot(run/"serial.log");
        if (tree)
          CheckProgramOutput(output,"/Fat32TreeProbe.HC",
              pass?"FAT32 persisted tree\nFAT32 tree probe 3F\n":
                   "Make Directory:C:/OPS\nMake Directory:C:/OPS/SUB\n"
                   "Make Directory:C:/OPS/SUB/DEEP\nMake Directory:C:/OPS/EMPTY\n"
                   "Make Directory:C:/PICK\nCopying C:/OPS/A.TXT to C:/PICK/A.TXT\n"
                   "Copying C:/PICK/A.TXT to C:/PICK/R.TXT\nDel A.TXT\n"
                   "Make Directory:C:/CLONE/EMPTY\nMake Directory:C:/CLONE/SUB\n"
                   "Make Directory:C:/CLONE/SUB/DEEP\n"
                   "Copying C:/OPS/SUB/DEEP/D.TXT to C:/CLONE/SUB/DEEP/D.TXT\n"
                   "Copying C:/OPS/SUB/E.BIN.Z to C:/CLONE/SUB/E.BIN.Z\n"
                   "Copying C:/OPS/SUB/C.TXT to C:/CLONE/SUB/C.TXT\n"
                   "Copying C:/OPS/B.BIN to C:/CLONE/B.BIN\n"
                   "Copying C:/OPS/A.TXT to C:/CLONE/A.TXT\n"
                   "Make Directory:C:/TXT/EMPTY\nMake Directory:C:/TXT/SUB\n"
                   "Make Directory:C:/TXT/SUB/DEEP\n"
                   "Copying C:/OPS/SUB/DEEP/D.TXT to C:/TXT/SUB/DEEP/D.TXT\n"
                   "Copying C:/OPS/SUB/C.TXT to C:/TXT/SUB/C.TXT\n"
                   "Copying C:/OPS/A.TXT to C:/TXT/A.TXT\n"
                   "Del D.TXT\nDel C.TXT\nDel DEEP\nDel E.BIN.Z\nDel EMPTY\n"
                   "Del SUB\nDel B.BIN\nDel CLONE\nDel D.TXT\nDel DEEP\n"
                   "Del C.TXT\nDel EMPTY\nDel SUB\nDel A.TXT\nDel TXT\n"
                   "Del R.TXT\nDel PICK\nDel D.TXT\nDel DEEP\nDel C.TXT\n"
                   "Del E.BIN.Z\nDel SUB\nDel EMPTY\nDel A.TXT\nDel B.BIN\nDel OPS\n"
                   "FAT32 tree mutation FF\nFAT32 tree probe 3F\n",'1');
        else if (format)
          CheckProgramOutput(output,"/Fat32FormatProbe.HC",
            pass?"FAT32 persisted format\nFAT32 format probe 0F\n":
                 "FAT32 format mutation 3F\nFAT32 format probe 0F\n",'1');
        else if (stream)
          VerifyFAT32StreamOutput(output,pass!=0);
        else CheckProgramOutput(output,"/Fat32WriteProbe.HC",
            pass?"FAT32 persisted files\nFAT32 file probe FF\n":
                 "Make Directory:C:/Work\nMake Directory:C:/Work/Grow\n"
                 "Make Directory:C:/Work/Empty\nFAT32 mutation 3F\nFAT32 file probe FF\n",'1');
        if (format && pass) VerifyFormatRefusal(vm,run,output);
        vm.Quit();
        auto actual=FileRead(disk);
        Check(actual.size()==original.size(),"FAT32 image size changed");
        Check(std::equal(actual.begin()+fat1,actual.begin()+fat1+fat_bytes,
                         actual.begin()+fat2),"FAT32 mirrors differ");
        if (tree) {
          for (size_t c=0;c<fat_bytes/4;c++) {
            auto link=ReadLE(original,fat1+c*4,4);
            if (c==19) link=21;
            if (c==20 || c==22) link=0x0FFFFFFF;
            if (c==21) link=22;
            Check(ReadLE(actual,fat1+c*4,4)==link,
                  "FAT32 tree leaked clusters or changed existing chains");
          }
        }
        if (format) {
          auto mbr=original;
          mbr[446]=0x80;
          mbr[450]=0x0B;
          Check(std::equal(actual.begin(),actual.begin()+2048*512,mbr.begin()),
                "Format changed sectors outside the partition");
          auto boot=actual.data()+2048*512;
          Check(boot[0]==0xEB && boot[1]==0x58 && boot[2]==0x90 &&
                std::string_view(reinterpret_cast<const char *>(boot+3),8)=="MSWIN4.1" &&
                boot[13]==1 &&
                boot[16]==2 && boot[510]==0x55 && boot[511]==0xAA,
                "Incorrect formatted boot sector");
          // Root and the new file use clusters 2 and 3. Full format zeros
          // every remaining data sector, not merely the sentinel sector.
          Check(std::all_of(actual.begin()+4148*512,actual.end(),
                           [](uint8_t b){return !b;}),"Full format left stale data");
        } else Check(std::equal(actual.begin(),actual.begin()+2049*512,original.begin()),
                     "FAT32 changed MBR or boot sector");
        if (pass) Check(actual==expected,"Read-only reboot changed FAT32 bytes");
        else {
          Check(actual!=original,"FAT32 mutations did not reach disk");
          expected=std::move(actual);
        }
      }
      Check(FileRead(argv[4])==original,"Original FAT32 fixture was modified");
      std::cout<<(tree?"Verified FAT32 fragmented stream, recursive file trees and reclamation\n":
                         format?"Verified FAT32 quick/full format, partition bounds and cold reboot\n":
                         stream?"Verified FAT32 buffered streams, growth, copy and cold reboot\n":
                         "Verified FAT32 file and directory mutations, mirrored FATs and cold reboot\n");
      fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr<<ReadText(dir/"write/serial.log")<<ReadText(dir/"reboot/serial.log")
               <<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
      return 1;
    }
  }
  if (argc == 6 && mode == "--file-bmp-reference") {
    const auto dir=fs::absolute(argv[5]);
    try {
      fs::create_directories(dir);
      const CModuleFile source[]{
          {fs::absolute(argv[4]),"FileBMP.HC","file-bmp-reference-source"}};
      CMonitor vm(argv[2],argv[3],dir,"pc","512",false,{},false,true);
      vm.Connect();
      DriveCharacterGraphics(vm,dir,"",true,false,false,false,false,
                             false,false,false,false,
                             file_bmp_probes,source);
      vm.Quit();
      return 0;
    } catch (const std::exception &error) {
      std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
      return 1;
    }
  }
  if (argc == 6 && mode == "--snd-file-reference") {
    const auto dir = fs::absolute(argv[5]);
    try {
      fs::create_directories(dir);
      const auto source = fs::absolute(argv[4]);
      const fs::path fixtures = "Linux/Fixtures";
      const CModuleFile files[]{
          {source / "SndMath.HC", "SndMath.HC", "snd-math"},
          {source / "SndFile.HC", "SndFile.HC", "snd-file"},
          {fs::absolute(fixtures / "SndWaveRef.HC"), "SndWaveRef.HC", "snd-wave-header"},
          {fs::absolute(fixtures / "SndFileRef.HC"), "SndFileRef.HC", "snd-file-header"},
          {fs::absolute(fixtures / "SndFileProbe.HC"), "SndFileProbe.HC", "snd-file-probe"},
          {fs::absolute(fixtures / "SndPhaseProbe.HC"), "SndPhaseProbe.HC", "snd-phase-probe"},
      };
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false, true);
      vm.Connect();
      DriveCharacterGraphics(vm, dir, "", true, false, false, false, false,
                             false, false, false, false,
                             snd_file_probes, files);
      vm.Quit();
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if (argc == 6 && mode == "--snd-wave-reference") {
    const auto dir = fs::absolute(argv[5]);
    try {
      fs::create_directories(dir);
      const CModuleFile files[]{
          {fs::absolute(argv[4]), "SndMath.HC", "snd-math"},
          {fs::absolute("Linux/Fixtures/SndWaveRef.HC"), "SndWaveRef.HC", "snd-wave-header"},
          {fs::absolute("Linux/Fixtures/SndWaveProbe.HC"), "SndWaveProbe.HC", "snd-wave-probe"},
          {fs::absolute("Linux/Fixtures/SndMixTime.HC"), "SndMixTime.HC", "snd-mix"},
          {fs::absolute("Linux/Fixtures/SndRoundingProbe.HC"), "SndRoundingProbe.HC", "snd-round"},
      };
      CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false, true);
      vm.Connect();
      DriveCharacterGraphics(vm, dir, "", true, false, false, false, false,
                             false, false, false, false,
                             snd_wave_probes, files);
      vm.Quit();
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if ((argc == 4 || argc == 5) &&
      (std::string_view(argv[1]) == "--character-graphics" ||
       std::string_view(argv[1]) == "--character-graphics-reference" ||
       std::string_view(argv[1]) == "--music" ||
       std::string_view(argv[1]) == "--music-reference" ||
       std::string_view(argv[1]) == "--doc-song" ||
       std::string_view(argv[1]) == "--doc-song-reference" ||
       std::string_view(argv[1]) == "--music-precision" ||
       std::string_view(argv[1]) == "--music-precision-reference" ||
       std::string_view(argv[1]) == "--waveform" ||
       std::string_view(argv[1]) == "--waveform-reference" ||
       std::string_view(argv[1]) == "--snd-wave" ||
       std::string_view(argv[1]) == "--snd-file" ||
       std::string_view(argv[1]) == "--sound-effects" ||
       std::string_view(argv[1]) == "--sound-effects-reference" ||
       std::string_view(argv[1]) == "--strings" ||
       std::string_view(argv[1]) == "--strings-reference" ||
       std::string_view(argv[1]) == "--compiler-defines" ||
       std::string_view(argv[1]) == "--compiler-defines-reference" ||
       std::string_view(argv[1]) == "--string-defines" ||
       std::string_view(argv[1]) == "--string-defines-reference" ||
       std::string_view(argv[1]) == "--system-defines" ||
       std::string_view(argv[1]) == "--system-defines-reference" ||
       std::string_view(argv[1]) == "--color-conversions" ||
       std::string_view(argv[1]) == "--color-conversions-reference" ||
       std::string_view(argv[1]) == "--format-missing-args" ||
       std::string_view(argv[1]) == "--format-missing-args-reference" ||
       std::string_view(argv[1]) == "--internal-types" ||
       std::string_view(argv[1]) == "--internal-types-reference" ||
       std::string_view(argv[1]) == "--class-records" ||
       std::string_view(argv[1]) == "--class-records-reference" ||
       std::string_view(argv[1]) == "--memory-dump" ||
       std::string_view(argv[1]) == "--memory-dump-reference" ||
       std::string_view(argv[1]) == "--bit-field" ||
       std::string_view(argv[1]) == "--bit-field-reference" ||
       std::string_view(argv[1]) == "--function-records" ||
       std::string_view(argv[1]) == "--function-records-reference" ||
       mode == "--function-pointer-casts-reference" ||
       std::string_view(argv[1]) == "--var-init-runtime-reference" ||
       std::string_view(argv[1]) == "--function-records-layout" ||
       std::string_view(argv[1]) == "--function-records-layout-reference" ||
       std::string_view(argv[1]) == "--list-utilities" ||
       std::string_view(argv[1]) == "--list-utilities-reference" ||
       std::string_view(argv[1]) == "--frame-ptr" ||
       std::string_view(argv[1]) == "--frame-ptr-reference" ||
       std::string_view(argv[1]) == "--optimizer" ||
       std::string_view(argv[1]) == "--optimizer-reference" ||
       std::string_view(argv[1]) == "--optimizer-aot" ||
       std::string_view(argv[1]) == "--register-allocation" ||
       std::string_view(argv[1]) == "--register-allocation-reference" ||
       std::string_view(argv[1]) == "--register-allocation-aot" ||
       std::string_view(argv[1]) == "--address-fold" ||
       std::string_view(argv[1]) == "--address-fold-reference" ||
       std::string_view(argv[1]) == "--address-fold-aot" ||
       std::string_view(argv[1]) == "--backend" ||
       std::string_view(argv[1]) == "--backend-reference" ||
       std::string_view(argv[1]) == "--backend-aot" ||
       std::string_view(argv[1]) == "--divide-fault" ||
       std::string_view(argv[1]) == "--divide-fault-reference" ||
       std::string_view(argv[1]) == "--divide-fault-aot" ||
       std::string_view(argv[1]) == "--divide-fault-aot-reference" ||
       std::string_view(argv[1]) == "--adam-math" ||
       std::string_view(argv[1]) == "--adam-math-reference" ||
       std::string_view(argv[1]) == "--adam-math-aot" ||
       std::string_view(argv[1]) == "--adam-mem" ||
       std::string_view(argv[1]) == "--adam-mem-reference" ||
       std::string_view(argv[1]) == "--adam-mem-aot" ||
       std::string_view(argv[1]) == "--adam-mem-large" ||
       std::string_view(argv[1]) == "--adam-mem-large-reference" ||
       std::string_view(argv[1]) == "--adam-mem-large-aot" ||
       std::string_view(argv[1]) == "--adam-task" ||
       std::string_view(argv[1]) == "--adam-task-reference" ||
       std::string_view(argv[1]) == "--adam-task-aot" ||
       std::string_view(argv[1]) == "--uasm" ||
       std::string_view(argv[1]) == "--uasm-order" ||
       std::string_view(argv[1]) == "--uasm-order-reference" ||
       std::string_view(argv[1]) == "--uasm-listing" ||
       std::string_view(argv[1]) == "--uasm-listing-reference" ||
       std::string_view(argv[1]) == "--uasm-operand" ||
       std::string_view(argv[1]) == "--uasm-operand-reference" ||
       std::string_view(argv[1]) == "--uasm-funrep" ||
       std::string_view(argv[1]) == "--uasm-funrep-reference" ||
       std::string_view(argv[1]) == "--uasm-reference" ||
       std::string_view(argv[1]) == "--uasm-aot" ||
       mode == "--storage-services" || mode == "--storage-services-reference" ||
       mode == "--tree-errors" || mode == "--tree-errors-reference" ||
       std::string_view(argv[1]) == "--file-bmp" ||
       mode == "--doc-callbacks" || mode == "--doc-callbacks-reference" ||
       mode == "--doc-callbacks-aot" ||
       mode == "--task-output" || mode == "--task-output-reference" ||
       mode == "--hash-lookup" || mode == "--hash-lookup-reference" ||
       mode == "--processor-services" || mode == "--processor-services-reference" ||
       mode=="--task-wait" || mode=="--task-wait-reference" ||
       mode=="--task-wait-smp" || mode=="--task-wait-smp-reference" ||
       mode=="--cluster-entry" || mode=="--cluster-entry-reference" ||
       mode=="--disk-cache" || mode=="--disk-cache-reference" ||
       mode=="--disk-cache-smp" || mode=="--disk-cache-smp-reference" ||
       std::string_view(argv[1]) == "--storage-lifecycle" ||
       mode == "--storage-lifecycle-reference" || mode == "--drive-path-exception" || mode == "--drive-path-exception-reference" ||
       mode == "--file-write-path" || mode == "--file-write-path-reference" || mode == "--whole-file-read" || mode == "--whole-file-read-reference" || mode == "--whole-file-extent" || mode == "--whole-file-extent-reference" ||
       std::string_view(argv[1]) == "--file-backed-redsea" ||
       std::string_view(argv[1]) == "--file-backed-redsea-reference" ||
       std::string_view(argv[1]) == "--nested-redsea" ||
       std::string_view(argv[1]) == "--nested-redsea-reference" ||
       std::string_view(argv[1]) == "--optical-image" ||
       std::string_view(argv[1]) == "--assert-warning" ||
       std::string_view(argv[1]) == "--assert-warning-reference" ||
       std::string_view(argv[1]) == "--tic-tac-toe" ||
       std::string_view(argv[1]) == "--tic-tac-toe-reference" ||
       std::string_view(argv[1]) == "--break" ||
       std::string_view(argv[1]) == "--break-reference" ||
       std::string_view(argv[1]) == "--screen-capture" ||
       std::string_view(argv[1]) == "--screen-capture-reference" ||
       std::string_view(argv[1]) == "--spline" ||
       std::string_view(argv[1]) == "--spline-reference" ||
       std::string_view(argv[1]) == "--flood-fill-reference" ||
       std::string_view(argv[1]) == "--math-helpers" ||
       std::string_view(argv[1]) == "--math-helpers-reference" ||
       std::string_view(argv[1]) == "--sprite-flood-reference" ||
       std::string_view(argv[1]) == "--blot" ||
       std::string_view(argv[1]) == "--blot-reference" ||
       std::string_view(argv[1]) == "--database" ||
       std::string_view(argv[1]) == "--database-reference" ||
       std::string_view(argv[1]) == "--form")) {
    bool character = std::string_view(argv[1]).starts_with("--character-graphics");
    bool music_precision = std::string_view(argv[1]).starts_with("--music-precision");
    bool doc_song = std::string_view(argv[1]).starts_with("--doc-song");
    bool waveform = std::string_view(argv[1]).starts_with("--waveform");
    bool sound_effects = std::string_view(argv[1]).starts_with("--sound-effects");
    bool music_demo = std::string_view(argv[1]).starts_with("--music") && !music_precision;
    bool tic = std::string_view(argv[1]).starts_with("--tic-tac-toe");
    bool breaks = std::string_view(argv[1]).starts_with("--break");
    bool screen_capture = std::string_view(argv[1]).starts_with("--screen-capture");
    bool spline = std::string_view(argv[1]).starts_with("--spline");
    bool flood_fill = std::string_view(argv[1]).starts_with("--flood-fill");
    bool sprite_flood = std::string_view(argv[1]).starts_with("--sprite-flood");
    bool blot = std::string_view(argv[1]).starts_with("--blot");
    bool math = std::string_view(argv[1]).starts_with("--math-helpers");
    bool assert_warning =
        std::string_view(argv[1]).starts_with("--assert-warning");
    bool compiler_defines_probe =
        std::string_view(argv[1]).starts_with("--compiler-defines");
    bool string_defines_probe =
        std::string_view(argv[1]).starts_with("--string-defines");
    bool system_defines_probe =
        std::string_view(argv[1]).starts_with("--system-defines");
    bool color_conversions_probe =
        std::string_view(argv[1]).starts_with("--color-conversions");
    bool format_missing_args_probe =
        std::string_view(argv[1]).starts_with("--format-missing-args");
    bool internal_types_probe =
        std::string_view(argv[1]).starts_with("--internal-types");
    bool class_records_probe =
        std::string_view(argv[1]).starts_with("--class-records");
    bool memory_dump_probe = std::string_view(argv[1]).starts_with("--memory-dump");
    bool bit_field_probe = std::string_view(argv[1]).starts_with("--bit-field");
    bool function_records_probe =
        std::string_view(argv[1]) == "--function-records" ||
        std::string_view(argv[1]) == "--function-records-reference";
    bool function_records_layout_probe =
        std::string_view(argv[1]).starts_with("--function-records-layout");
    bool list_utilities_probe =
        std::string_view(argv[1]).starts_with("--list-utilities");
    bool frame_ptr = std::string_view(argv[1]).starts_with("--frame-ptr");
    bool optimizer_probe = std::string_view(argv[1]).starts_with("--optimizer");
    bool optimizer_aot = std::string_view(argv[1]) == "--optimizer-aot";
    bool register_allocation_probe =
        std::string_view(argv[1]).starts_with("--register-allocation");
    bool register_allocation_aot =
        std::string_view(argv[1]) == "--register-allocation-aot";
    bool address_fold_probe=std::string_view(argv[1]).starts_with("--address-fold");
    bool address_fold_aot=std::string_view(argv[1])=="--address-fold-aot";
    bool backend_probe=std::string_view(argv[1]).starts_with("--backend");
    bool backend_aot=std::string_view(argv[1])=="--backend-aot";
    const bool divide_fault = std::string_view(argv[1]).starts_with("--divide-fault");
    const bool divide_fault_aot = std::string_view(argv[1]).starts_with("--divide-fault-aot");
    bool adam_math_probe=std::string_view(argv[1]).starts_with("--adam-math");
    bool adam_math_aot=std::string_view(argv[1])=="--adam-math-aot";
    bool adam_mem_probe=std::string_view(argv[1]).starts_with("--adam-mem");
    bool adam_mem_aot=adam_mem_probe && std::string_view(argv[1]).ends_with("-aot");
    bool adam_mem_large=std::string_view(argv[1]).starts_with("--adam-mem-large");
    bool adam_task_probe=std::string_view(argv[1]).starts_with("--adam-task");
    bool adam_task_aot=std::string_view(argv[1])=="--adam-task-aot";
    bool uasm_probe=std::string_view(argv[1]).starts_with("--uasm");
    bool uasm_aot=std::string_view(argv[1])=="--uasm-aot";
    bool uasm_order=std::string_view(argv[1]).starts_with("--uasm-order");
    bool uasm_listing=std::string_view(argv[1]).starts_with("--uasm-listing");
    bool uasm_operand=std::string_view(argv[1]).starts_with("--uasm-operand");
    bool uasm_funrep=std::string_view(argv[1]).starts_with("--uasm-funrep");
    bool storage_services_probe = mode.starts_with("--storage-services") ||
        mode.starts_with("--tree-errors");
    bool cluster_entry_probe =
        std::string_view(argv[1]).starts_with("--cluster-entry");
    bool disk_cache_probe =
        std::string_view(argv[1]).starts_with("--disk-cache");
    bool storage_lifecycle_probe =
        mode.starts_with("--storage-lifecycle") || mode.starts_with("--file-write-path") || mode.starts_with("--whole-file-read") || mode.starts_with("--whole-file-extent") || mode.starts_with("--drive-path-exception");
    bool file_backed_redsea_probe =
        std::string_view(argv[1]).starts_with("--file-backed-redsea");
    bool nested_redsea_probe =
        std::string_view(argv[1]).starts_with("--nested-redsea");
    bool optical_image_probe = std::string_view(argv[1]) == "--optical-image";
    const bool source_probe = compiler_defines_probe || string_defines_probe ||
                              system_defines_probe || color_conversions_probe ||
                              format_missing_args_probe || class_records_probe ||
                              list_utilities_probe || storage_services_probe || mode=="--file-bmp" ||
                              cluster_entry_probe || disk_cache_probe || storage_lifecycle_probe ||
                              file_backed_redsea_probe || nested_redsea_probe || optical_image_probe || optimizer_probe || register_allocation_probe || address_fold_probe || backend_probe || divide_fault || uasm_probe || adam_math_probe || adam_mem_probe || adam_task_probe;
    std::span<const CTextProbe> text_probes;
    const bool doc_callbacks=mode.starts_with("--doc-callbacks");
    const bool task_probe=mode.starts_with("--task-output") || mode.starts_with("--task-wait");
    if (math)
      text_probes = math_probes;
    else if (music_precision)
      text_probes = music_precision_probes;
    else if (doc_song)
      text_probes = doc_song_probes;
    else if (waveform)
      text_probes = waveform_probes;
    else if (mode == "--snd-wave")
      text_probes = snd_wave_probes;
    else if (mode == "--snd-file")
      text_probes = snd_file_probes;
    else if (sound_effects)
      text_probes = sound_effects_probes;
    else if (std::string_view(argv[1]).starts_with("--strings"))
      text_probes = string_probes;
    else if (assert_warning)
      text_probes = assert_warning_probes;
    else if (compiler_defines_probe)
      text_probes = compiler_defines_probes;
    else if (string_defines_probe)
      text_probes = string_defines_probes;
    else if (system_defines_probe)
      text_probes = system_defines_probes;
    else if (color_conversions_probe)
      text_probes = color_conversions_probes;
    else if (format_missing_args_probe)
      text_probes = format_missing_args_probes;
    else if (internal_types_probe)
      text_probes = internal_types_probes;
    else if (class_records_probe)
      text_probes = class_records_probes;
    else if (memory_dump_probe)
      text_probes = memory_dump_probes;
    else if (bit_field_probe)
      text_probes = bit_field_probes;
    else if (function_records_probe)
      text_probes = function_records_probes;
    else if (mode == "--function-pointer-casts-reference")
      text_probes = std::span(&direct_cast_reject_probe,1);
    else if (function_records_layout_probe)
      text_probes = function_records_layout_probes;
    else if (list_utilities_probe)
      text_probes = list_utilities_probes;
    else if (mode.starts_with("--hash-lookup"))
      text_probes = hash_lookup_probes;
    else if (mode == "--processor-services-reference")
      text_probes = processor_services_reference_probes;
    else if (mode == "--processor-services")
      text_probes = processor_services_probes;
    else if (frame_ptr)
      text_probes = frame_ptr_probes;
    else if (optimizer_probe)
      text_probes = optimizer_aot ? std::span<const CTextProbe>(optimizer_aot_probes)
                                 : std::span<const CTextProbe>(optimizer_probes);
    else if (register_allocation_probe)
      text_probes = register_allocation_aot
          ? std::span<const CTextProbe>(register_allocation_aot_probes)
          : std::span<const CTextProbe>(register_allocation_probes);
    else if (address_fold_probe)
      text_probes=address_fold_aot
          ? std::span<const CTextProbe>(address_fold_aot_probes)
          : std::span<const CTextProbe>(address_fold_probes);
    else if (divide_fault)
      text_probes = {divide_fault_aot ? &div_fault_aot_probe : &div_fault_probe, 1};
    else if (backend_probe)
      text_probes=backend_aot?std::span<const CTextProbe>(backend_aot_probes):
                             std::span<const CTextProbe>(backend_probes);
    else if (adam_math_probe)
      text_probes=adam_math_aot?std::span<const CTextProbe>(adam_math_aot_probes):
                               std::span<const CTextProbe>(adam_math_probes);
    else if (adam_mem_probe)
      text_probes=adam_mem_aot?std::span<const CTextProbe>(adam_mem_aot_probes):
                              std::span<const CTextProbe>(adam_mem_probes);
    else if (adam_task_probe)
      text_probes=adam_task_aot?std::span<const CTextProbe>(adam_task_aot_probes):
                               std::span<const CTextProbe>(adam_task_probes);
    else if (uasm_order)
      text_probes=std::span<const CTextProbe>(&uasm_order_probe,1);
    else if (uasm_listing)
      text_probes=std::span<const CTextProbe>(&uasm_listing_probe,1);
    else if (uasm_operand)
      text_probes=std::span<const CTextProbe>(&uasm_operand_probe,1);
    else if (uasm_funrep)
      text_probes=uasm_funrep_probes;
    else if (uasm_probe)
      text_probes=uasm_aot?std::span<const CTextProbe>(uasm_aot_probes):
                          std::span<const CTextProbe>(uasm_probes);
    else if (storage_services_probe)
      text_probes = mode.starts_with("--tree-errors") ?
          std::span(&tree_error_probe,1) : std::span<const CTextProbe>(storage_services_probes);
    else if (mode == "--file-bmp")
      text_probes = file_bmp_probes;
    else if (doc_callbacks)
      text_probes = mode.ends_with("-aot") ? std::span<const CTextProbe>(&doc_callbacks_aot_probe,1)
                                         : std::span<const CTextProbe>(doc_callbacks_probes);
    else if (task_probe)
      text_probes=mode.starts_with("--task-output") ? std::span<const CTextProbe>(task_output_probes)
          : mode.starts_with("--task-wait-smp") ? std::span<const CTextProbe>(task_queue_smp) : task_wait_probes;
    else if (cluster_entry_probe)
      text_probes = cluster_entry_probes;
    else if (disk_cache_probe)
      text_probes = mode.starts_with("--disk-cache-smp") ? disk_cache_smp_probes : disk_cache_probes;
    else if (storage_lifecycle_probe)
      text_probes = mode.starts_with("--drive-path-exception") ? std::span(&drive_path_exception_probe,1) :
          mode.starts_with("--file-write-path") ? std::span(&file_write_path_probe,1) :
          mode.starts_with("--whole-file-read") ? std::span(storage_lifecycle_probes+2,1) : mode.starts_with("--whole-file-extent") ? std::span(storage_lifecycle_probes+3,1) : std::span<const CTextProbe>(storage_lifecycle_probes);
    else if (file_backed_redsea_probe)
      text_probes = file_backed_redsea_probes;
    else if (nested_redsea_probe)
      text_probes = nested_redsea_probes;
    else if (optical_image_probe)
      text_probes = optical_image_probes;
    bool reference = std::string_view(argv[1]).ends_with("-reference");
    if (cluster_entry_probe && reference)
      text_probes=text_probes.first(std::size(cluster_entry_probes)-1);
    if (storage_lifecycle_probe && reference && mode.starts_with("--storage-lifecycle"))
      text_probes=text_probes.first(std::size(storage_lifecycle_probes)-2);
    if (file_backed_redsea_probe && reference)
      text_probes=text_probes.first(2);
    if (nested_redsea_probe && reference)
      text_probes=text_probes.first(3);
    if (register_allocation_probe && reference)
      text_probes=text_probes.first(3);
    if (address_fold_probe && reference)
      text_probes=text_probes.first(std::size(address_fold_probes)-2);
    if (backend_probe && reference)
      text_probes=text_probes.first(7);
    if (uasm_probe && reference && !uasm_funrep)
      text_probes=text_probes.first(mode=="--uasm-reference"?5:1);
    char path[] = "/tmp/unholyos-interactive-XXXXXX";
    if (argc == 4 && !mkdtemp(path))
      return 1;
    fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
    try {
      fs::create_directories(dir);
      if (doc_callbacks && !reference) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocCallbacksBuild.HC", "DocCallbacksBuild.HC");
        for (const auto &probe : doc_callbacks_probes)
          VerifyHostModuleMedia(argv[3], std::string("Linux/Fixtures") + probe.source, probe.source + 1);
      }
      if (task_probe && !reference)
        for (const auto &probe:text_probes)
          VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures")+probe.source,probe.source+1);
      if (character && !reference)
        VerifyHostModuleMedia(argv[3],"Linux/Fixtures/CharPanObserver.HC",
                              "CharPanObserver.HC");
      if (doc_song && !reference)
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocSongProbe.HC",
                              "DocSongProbe.HC");
      if (frame_ptr && !reference)
        for (const auto &probe:frame_ptr_probes)
          VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures")+probe.source,
                                probe.source+1);
      if (function_records_probe && !reference) {
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/FunctionPtrCastRejectProbe.HC",
                              "FunctionPtrCastRejectProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/FunctionPtrCastProbe.HC",
                              "FunctionPtrCastProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ParameterSeparatorProbe.HC",
                              "ParameterSeparatorProbe.HC");
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/VarInitRuntimeProbe.HC",
                              "VarInitRuntimeProbe.HC");
      }
      if (sound_effects && !reference)
        for (const auto &probe:sound_effects_probes)
          VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures")+probe.source,
                                probe.source+1);
      if (waveform && !reference)
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/WaveformProbe.HC",
                              "WaveformProbe.HC");
      if (mode=="--snd-wave" || mode=="--snd-file")
        for (const auto &probe:text_probes)
          VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures")+probe.source,
                                probe.source+1);
      if (bit_field_probe && !reference)
        VerifyHostModuleMedia(argv[3], "Linux/Fixtures/BitFieldProbe.HC",
                              "BitFieldProbe.HC");
      if ((source_probe || internal_types_probe || memory_dump_probe ||
           function_records_probe || function_records_layout_probe) &&
          !reference) {
        const auto sources = function_records_probe ? text_probes.first(1) : text_probes;
        for (const auto &probe:sources)
          VerifyHostModuleMedia(argv[3],
                                std::string("Linux/Fixtures") + probe.source,
                                probe.source + 1);
        if (optimizer_aot)
          VerifyHostModuleMedia(argv[3], "Linux/Fixtures/OptimizerProbe.HC",
                                "OptimizerProbe.HC");
        if (register_allocation_aot)
          VerifyHostModuleMedia(argv[3],
                                "Linux/Fixtures/RegisterAllocationProbe.HC",
                                "RegisterAllocationProbe.HC");
        if (address_fold_aot)
          for (auto name:{"AddressFoldProbe.HC","PointerOrderProbe.HC","FloatPointerOrderProbe.HC",
                          "MixedPointerProbe.HC","IntegerPointerProbe.HC"})
            VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures/")+name,name);
        if (backend_aot)
          for (auto *name:{"BackendProbe.HC","IntrinsicProbe.HC","OperandPairProbe.HC","FoldedPairProbe.HC",
                           "DeltaFlagProbe.HC","BitArgumentProbe.HC","UnaryInputProbe.HC","LiteralIntrinsicProbe.HC",
                           "FloatStackProbe.HC","LogicalValueProbe.HC","CompareValueProbe.HC",
                           "DivideValueProbe.HC","PointerStoreProbe.HC"})
            VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures/")+name,name);
        if (backend_aot || divide_fault_aot)
          VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DivFaultProbe.HC",
                                "DivFaultProbe.HC");
        if (adam_math_aot)
          VerifyHostModuleMedia(argv[3],"Linux/Fixtures/AdamMathProbe.HC",
                                "AdamMathProbe.HC");
        if (adam_math_probe)
          VerifyHostModuleMedia(argv[3],"Adam/AMath.HC","AMath.HC","Adam");
        if (adam_mem_aot)
          VerifyHostModuleMedia(argv[3],"Linux/Fixtures/AdamMemProbe.HC",
                                "AdamMemProbe.HC");
        if (adam_mem_probe)
          VerifyHostModuleMedia(argv[3],"Adam/AMem.HC","AMem.HC","Adam");
        if (adam_task_probe) {
          VerifyHostModuleMedia(argv[3],"Adam/AMem.HC","AMem.HC","Adam");
          VerifyHostModuleMedia(argv[3],"Adam/TaskRep.HC","TaskRep.HC","Adam");
        }
        if (adam_task_aot)
          VerifyHostModuleMedia(argv[3],"Linux/Fixtures/AdamTaskProbe.HC",
                                "AdamTaskProbe.HC");
        if (uasm_aot)
          for (auto file : {"UAsmProbe.HC","CompilerTablesProbe.HC"})
            VerifyHostModuleMedia(argv[3],fs::path("Linux/Fixtures")/file,file);
      }
      const bool large_memory = class_records_probe || function_records_probe ||
                                function_records_layout_probe || adam_mem_large ||
                                mode == "--var-init-runtime-reference";
      const char *memory = large_memory ? "3072" : "512";
      CMonitor vm(argv[2], argv[3], dir, "pc", memory, false, {}, false,
                  reference,false,{},mode.starts_with("--disk-cache-smp") || mode.starts_with("--task-wait-smp")?"4":"1");
      vm.Connect();
      if (mode=="--processor-services" || mode=="--function-records")
        vm.ResetDeadline(mode=="--processor-services"?210s:90s);
      if (!text_probes.empty() && !reference && !bit_field_probe &&
          !function_records_layout_probe && !memory_dump_probe && !doc_song &&
          !doc_callbacks && !task_probe) {
        auto output = assert_warning
                          ? vm.WaitSerial(dir / "serial.log",
                                          "UnholyOS: finished "
                                          "/AssertWarningProbe.BIN.Z, checks "
                                          "0x0000000000000001\r\n")
                          : vm.WaitSerial(dir/"serial.log",BOOT_MARKER,0,
                                          mode=="--processor-services"?30s:0s);
        if (source_probe) {
          for (const auto &probe:text_probes)
            CheckBootSourceProbe(output, probe, dir);
          if (class_records_probe)
            CheckClassRecordRecovery(output);
        } else if (function_records_probe) {
          for (const auto &probe : text_probes)
            CheckBootSourceProbe(output, probe, dir);
          const char *paths[]{text_probes[0].source, text_probes[1].source,
                              text_probes[2].source, text_probes[3].source};
          CheckBootProbeOrder(output, paths);
          CheckFunctionModules(vm,dir,output);
          Check(output.find("UnholyOS: AOT default exports\r\n") != std::string::npos,
                "AOT function or global without public modifier was not exported");
          std::cout << "Function records matched in source and loaded AOT code\n";
        } else {
          RecordTextProbes(output, text_probes, dir);
          if (assert_warning) {
            CheckAssertWarning(output);
            std::cout
                << "False assertion warned in source and AOT compilation; "
                   "both executions completed\n";
          } else {
            CheckTextProbes(output, text_probes);
            if (internal_types_probe) {
              const char *paths[]{text_probes[0].source, text_probes[0].module};
              CheckBootProbeOrder(output, paths);
              CaptureGuestFile(vm, dir, output, "InternalTypesProbe.BIN.Z");
            }
            std::cout << "Text probe sources and compiled modules matched\n";
          }
        }
      } else if (internal_types_probe && reference) {
        const CModuleFile source[]{
            {fs::absolute("Linux/Fixtures/InternalTypesProbe.HC"),
             "InternalTypesProbe.HC", "internal-types-source"}};
        DriveCharacterGraphics(vm, dir, "", true, false, false, false, false,
                               false, false, false, false,
                               internal_types_reference_probes, source);
      } else if (class_records_probe && reference) {
        const CModuleFile source[]{
            {fs::absolute("Linux/Fixtures/ClassDeclProbe.HC"),
             "ClassDeclProbe.HC", "class-declaration-source"},
            {fs::absolute("Linux/Fixtures/ClassScalarWidthsProbe.HC"),
             "ClassScalarWidthsProbe.HC", "class-scalar-source"}};
        DriveCharacterGraphics(vm, dir, "", true, false, false, false, false,
                               false, false, false, false, text_probes, source,
                               0xC0000000ULL);
      } else if (divide_fault_aot && reference) {
        const CModuleFile source[]{
            {fs::absolute("Linux/Fixtures/DivFaultProbe.HC"),
             "DivFaultProbe.HC", "divide-fault-source"}};
        DriveCharacterGraphics(vm, dir, "", true, false, false, false, false,
                               false, false, false, false, text_probes, source);
      } else if ((function_records_probe && reference) ||
                 mode == "--var-init-runtime-reference") {
        const CModuleFile source[]{
            {fs::absolute("Linux/Fixtures/FunctionRecordsProbe.HC"),
             "FunctionRecordsProbe.HC", "function-records-source"},
            {fs::absolute("Linux/Fixtures/VarInitRuntimeProbe.HC"),
             "VarInitRuntimeProbe.HC", "runtime-initializers-source"}};
        const bool runtime_initializers = mode == "--var-init-runtime-reference";
        text_probes = runtime_initializers
            ? std::span<const CTextProbe>(var_init_runtime_reference_probes)
            : std::span<const CTextProbe>(function_records_reference_probes);
        DriveCharacterGraphics(vm, dir, "", true, false, false, false, false,
                               false, false, false, false, text_probes,
                               {&source[runtime_initializers], 1}, 0xC0000000ULL);
      } else if (character || tic || breaks || screen_capture || spline ||
                 flood_fill || blot || sprite_flood || music_demo ||
                 !text_probes.empty())
        DriveCharacterGraphics(
            vm, dir, reference ? "" : vm.Boot(dir / "serial.log"), reference,
            tic, breaks, screen_capture, spline, flood_fill, blot, sprite_flood,
            music_demo, text_probes, {},
            large_memory ? 0xC0000000ULL : 0x20000000ULL);
      else
        DriveDataBase(vm, dir, reference ? "" : vm.Boot(dir / "serial.log"), reference,
                      std::string_view(argv[1]) == "--form");
      vm.Command(R"({"execute":"quit"})");
      if (argc == 4)
        fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
      return 1;
    }
  }
  if (argc==5 && (mode=="--ata-write" || mode=="--ata-retry-read" ||
                  mode=="--ata-retry-write"))
    return TestATAWrite(argv,mode);
  if (argc==6 && std::string_view(argv[1])=="--fat32") {
    char path[]="/tmp/unholyos-fat32-XXXXXX";
    if (!mkdtemp(path)) return 1;
    fs::path dir=path;
    try {
      bool invalid=std::string_view(argv[5])=="invalid";
      CMonitor vm(argv[2],argv[3],dir,"pc","512",false,argv[4]);
      vm.Connect();
      auto output=vm.Boot(dir/"serial.log");
      if (invalid) {
        Check(output.find("executing /Fat32ReadProbe.HC")==std::string::npos,
              "Malformed FAT32 drive was mounted");
        CheckProgramOutput(output,"/Fat32RejectProbe.HC",
                           "FAT32 invalid geometry rejected\n",'1');
      } else {
        CheckProgramOutput(output,"/Fat32ReadProbe.HC",
            "fat geometry 2 2048 132130 2 2 2080 3102\n"
            "fat metadata FRAG.BIN 5 2501 20 02/29/24 12:34:56\n"
            "fat entry SUB 1024\n"
            "fat entry LongNameExample.txt 333\n"
            "FAT32 read probe 1FFF\n",'1');
        Check(TextProbeOutput(output,fat_reject_probe,fat_reject_probe.source)==fat_reject_probe.expected,
              "FAT32 protection or malformed chain handling differed");
      }
      vm.Command(R"({"execute":"quit"})");
      std::cout<<(invalid?"Verified FAT32 invalid geometry refusal\n":
                            "Verified FAT32 read, chain validation and write refusal\n");
      fs::remove_all(dir);
      return 0;
    } catch (const std::exception &error) {
      std::cerr<<ReadText(dir/"serial.log")<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
      return 1;
    }
  }
  if ((argc == 4 || argc == 5) &&
      (mode == "--digits" || mode == "--user-task" ||
       mode == "--home-startup" || mode == "--home-startup-root" ||
       mode == "--home-startup-override"))
    return TestUserTask(argc, argv, mode);
  const bool single_boot = argc == 6 && mode == "--boot-case";
  if (argc != 4 && argc != 5 && !single_boot) {
    PrintBootUsage(argv[0]);
    return 2;
  }
  try {
    if (single_boot || (argc == 5 && mode == "--q35-no-compiler")) {
      RunBootCase(argv[2], argv[3], argv[4], single_boot ? argv[5] : "q35");
      return 0;
    }
    for (const char *name : boot_cases)
      RunBootCase(argv[1], argv[2], argv[3], name);
    if (argc == 5)
      for (const char *memory : {"512", "3072", "4608"})
        TestBoot(argv[1], argv[4], argv[3], "pc", memory, 0x12378086, true,
                 false, true);
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
