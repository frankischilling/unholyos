#pragma once

static int TestEditorSave(int argc, char **argv)
{
  char path[] = "/tmp/unholyos-editor-save-XXXXXX";
  if (argc == 5 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 6 ? fs::absolute(argv[5]) : fs::path(path);
  try {
    fs::create_directories(dir);
    const auto *accel=std::getenv("FRAME_ACCEL");
    CMonitor vm(argv[2],argv[3],dir,FrameMachine(accel),"512",false,argv[4]);
    vm.Connect(accel);
    const auto boot = vm.Boot(dir / "serial.log");
    CCharacterGraphicsTest test{vm, dir, boot, false, false, false, false,
        false, false, false, false, false, {}, {}, 0x20000000, {},
        CStockStartup::None, CDesktopTest::DocRunKey};
    test.WaitDesktop("T:/Home>");
    test.cmd(R"(WinMax;AutoComplete(0);Cd("C:/");DocClear(,1);)");
    test.wait_text("C:/>");
    test.cmd(R"("Before save %d\n",FileFind("Test.HC");)");
    test.wait_text("Before save 0");
    test.cmd(R"(Ed("Test.HC");)");
    test.wait_text("Line:0001");
    test.type(R"("Editor save marker\n";)");
    test.wait_text("Editor save marker");
    test.key("ctrl-s");
    test.key("shift-esc");
    const auto screen = test.visible(test.wait([&](const auto &cells) {
      const auto text = test.visible(cells);
      return text.find("C:/>") != text.npos &&
             text.find("Line:0001") == text.npos;
    }, "The editor did not return to the C drive prompt"));
    test.snapshot("editor-return");
    test.cmd(R"(U8 *saved=FileRead("C:/Test.HC");)");
    test.cmd(R"("Saved %d silent %d\n",saved && StrFind("Editor save marker",saved),IsSilent;Free(saved);)");
    test.wait_text("Saved 1 silent 0");
    std::cout << "Ctrl-S wrote a new relative file on C: and restored the prompt\n";
    Check(screen.find("File not found:") == screen.npos,
          ("Opening a new editor file printed a missing-file diagnostic\n" + screen).c_str());
    vm.Quit();
    if (argc == 5)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}

static int TestDocRunKey(int argc, char **argv, bool reference)
{
  char path[] = "/tmp/unholyos-doc-run-key-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    fs::create_directories(dir);
    if (!reference) {
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocRunKeyProbe.HC",
                            "DocRunKeyProbe.HC");
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocSaveKeyProbe.HC",
                            "DocSaveKeyProbe.HC");
    }
    const auto *accel=reference ? nullptr : std::getenv("FRAME_ACCEL");
    CMonitor vm(argv[2],argv[3],dir,FrameMachine(accel),"512",false,{},false,reference);
    vm.Connect(accel);
    DriveCharacterGraphics(
        vm, dir, reference ? "" : vm.Boot(dir / "serial.log"), reference,
        false, false, false, false, false, false, false, false, {}, {},
        0x20000000, {}, CStockStartup::None, CDesktopTest::DocRunKey);
    vm.Quit();
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
