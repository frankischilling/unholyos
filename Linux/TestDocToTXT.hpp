#pragma once

static int TestDocToTXT(int argc, char **argv, bool reference)
{
  char path[] = "/tmp/unholyos-doc-to-txt-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  const CTextProbe probe{"doc-to-txt", "/DocToTXTProbe.HC", "", "DTX ",
                         "DTX done",   "DTX done FF\n",     {}, true};
  try {
    fs::create_directories(dir);
    if (!reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocToTXTProbe.HC",
                            "DocToTXTProbe.HC");
    CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false,
                reference);
    vm.Connect();
    DriveCharacterGraphics(
        vm, dir, reference ? "" : vm.Boot(dir / "serial.log"), reference, false,
        false, false, false, false, false, false, false, {&probe, 1});
    vm.Quit();
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
