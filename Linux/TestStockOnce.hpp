#pragma once

static int TestSymbolMedia(const char *qemu,const fs::path &iso,const fs::path &dir)
try {
  fs::create_directories(dir);
  CMonitor vm(qemu,iso,dir,"pc","1024",false);
  vm.ResetDeadline(90s);
  vm.Connect();
  const auto serial=dir/"serial.log";
  const auto startup=vm.Boot(serial);
  if (startup.find("Table End\n")==startup.npos)
    vm.WaitSerial(serial,"Table End\n",startup.find(BOOT_MARKER)+BOOT_MARKER.size());
  vm.Quit();
  return 0;
} catch (const std::exception &e) {
  std::cerr<<"Symbol table boot failed: "<<e.what()<<'\n';
  return 1;
}

static int TestStockOnce(int argc,char **argv,std::string_view mode)
{
  char path[] = "/tmp/unholyos-stock-once-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    VerifyHostModuleMedia(argv[3], "Once.HC", "Once.HC");
    VerifyHostModuleMedia(argv[3], "Misc/OSInstall.HC", "OSInstall.HC", "Misc");
    VerifyHostModuleMedia(argv[3], "Linux/Fixtures/InputTrainingProbe.HC",
                          "InputTrainingProbe.HC");
    VerifyHostModuleMedia(argv[3], "Linux/Fixtures/FileEditorProbe.HC",
                          "FileEditorProbe.HC");
    VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DictionaryProbe.HC",
                          "DictionaryProbe.HC");
    for (auto file : {"Tips.DD", "Customize.DD", "HelpIndex.DD", "AboutTempleOS.DD",
                      "Welcome.DD", "DemoIndex.DD", "CmdLineOverview.DD", "Credits.DD"})
      VerifyHostModuleMedia(argv[3], fs::path("Doc") / file, file, "Doc");
    VerifyTourFiles(argv[3]);
    for (const auto &[stock, phase] :
         {std::pair{CStockStartup::Decline, "decline"},
          std::pair{CStockStartup::Tour, "tour"},
          std::pair{CStockStartup::Install, "install"}}) {
      if (mode!="--stock-once" && !mode.ends_with(phase))
        continue;
      const auto run = dir / phase;
      fs::create_directories(run);
      const auto *accel=std::getenv("FRAME_ACCEL");
      CMonitor vm(argv[2], argv[3], run, FrameMachine(accel), "512", false);
      vm.Connect(accel);
      DriveCharacterGraphics(vm, run, vm.Boot(run / "serial.log"), false,
                             false, false, false, false, false, false,
                             false, false, {}, {}, 0x20000000, {}, stock);
      vm.Quit();
    }
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}

static int TestStockDesktop(int argc, char **argv, bool reference, CDesktopTest desktop)
{
  if (argc != 4 && argc != 5)
    return 1;
  char path[] = "/tmp/unholyos-stock-desktop-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    fs::create_directories(dir);
    const auto *accel=reference?nullptr:std::getenv("FRAME_ACCEL");
    CMonitor vm(argv[2], argv[3], dir, FrameMachine(accel), "512", false, {}, false, reference);
    vm.Connect(accel);
    const auto boot = reference ? "" : vm.Boot(dir / "serial.log");
    DriveCharacterGraphics(vm, dir, boot, reference, false, false, false,
                           false, false, false, false, false, {}, {},
                           0x20000000, {}, CStockStartup::None,
                           desktop);
    vm.Quit();
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}

static CDesktopTest StockDesktopMode(std::string_view mode)
{
  if (mode.ends_with("-reference"))
    mode.remove_suffix(sizeof("-reference") - 1);
  if (mode == "--tour-help")
    return CDesktopTest::TourHelp;
  if (mode == "--tour-basics")
    return CDesktopTest::TourBasics;
  if (mode == "--tour-links")
    return CDesktopTest::TourLinks;
  if (mode == "--doc-widget-content")
    return CDesktopTest::DocWidgetContent;
  if (mode == "--doc-widget-controls")
    return CDesktopTest::DocWidgetControls;
  if (mode == "--sprite-resource-actions")
    return CDesktopTest::SpriteResourceActions;
  if (mode == "--personal-menu")
    return CDesktopTest::PersonalMenu;
  if (mode == "--file-manager")
    return CDesktopTest::FileManager;
  return CDesktopTest::None;
}
