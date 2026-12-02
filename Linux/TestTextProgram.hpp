#pragma once

static int TestTextProgram(int argc, char **argv, bool reference,
                           const CTextProbe &probe)
{
  char path[] = "/tmp/unholyos-text-program-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    fs::create_directories(dir);
    if (!reference)
      VerifyHostModuleMedia(argv[3],
                            std::string("Linux/Fixtures") + probe.source,
                            probe.source + 1);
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
