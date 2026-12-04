#pragma once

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
    CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false, reference);
    vm.Connect();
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
