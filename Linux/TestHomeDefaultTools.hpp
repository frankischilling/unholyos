#pragma once

static void VerifyHomeDefaultTools(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload("Linux/Fixtures/HomeDefaultToolsProbe.HC", true);
  else
    test.cmd(R"(ExeFile2("::/HomeDefaultToolsProbe.HC");0;)");
  // HomeWrappers installs F, R, FD and RD after Adam starts. The stock
  // DVD also needs Terry A. Davis's optional bitmap utility.
  if (test.reference) {
    test.upload("Linux/Fixtures/DocLinkSources/Adam/Opt/Utils/FileBMP.HC",true);
    test.upload("Linux/Fixtures/FlagCallers.HC",true);
  } else
    test.cmd(R"(ExeFile2("::/FlagCallers.HC");0;)");
  constexpr auto flags="Flag callers 3FFFFFFFFFFFFF 3FFFFFFFFFFFFF 3FFFFFFFFFFFFF 7FFFFFFF DONE";
  constexpr auto drives="Drive callers FFFFFF FFFFFF FFFFFF DONE";
  constexpr auto names="Flag names FFFF DONE";
  test.wait_text(flags);
  test.wait_text(drives);
  test.wait_text(names);
  test.cmd("I64 HomeHi(){return 42;}");
  test.cmd("U8 hi_buf[4];");
  test.cmd(R"(U8 *hi_end=HiMemCpy(hi_buf,"abc",4);)");
  struct CProbe
  {
    const char *cmd, *expected;
    unsigned attempts;
  };
  const CProbe probes[]{
      {"HomeBootProbe;", "Home boot paths 1", 180},
      {R"("Hi %d %d\n",HiCall(NULL),HiCall(&HomeHi);)", "Hi 0 42", 180},
      {R"("Copy %s %d\n",hi_buf,hi_end-hi_buf;)", "Copy abc 4", 180},
      {"HomeFindProbe;", "Home find 6 2 3 1 2 1 1 1", 180},
      {"HomeKeyProbe;", "Home keys 1F", 180},
      {"HomeDocProbe;", "Home doc 7F", 1500},
      {"HomeMemoryProbe;", "Home memory report 1", 180}};
  std::ofstream trace(test.dir / "home-default-tools.txt");
  trace<<flags<<'\n'<<drives<<'\n'<<names<<'\n';
  for (const auto &probe : probes) {
    test.cmd(probe.cmd);
    test.wait(
        [&](const auto &cells) {
          return test.visible(cells).find(probe.expected) != std::string::npos;
        },
        probe.expected, probe.attempts);
    trace << probe.expected << '\n';
  }
  test.key("alt-a");
  test.wait_text("AutoComplete is in StandBy");
  test.key("alt-shift-a");
  test.wait(
      [&](const auto &cells) {
        return test.visible(cells).find("AutoComplete is in StandBy") ==
               std::string::npos;
      },
      "Alt+Shift+A did not close AutoComplete");
  trace << "Alt+A opened AutoComplete and Alt+Shift+A closed it\n";

  test.cmd(
      R"("HOMEWIN %X %X %X\n",&Fs->win_left,&Fs->win_right,&Fs->win_top;)");
  const auto window = test.addresses("HOMEWIN ", {32, 8, 8})[0];
  auto window_key = [&](const char *key, auto matches) {
    std::array<uint64_t, 4> bounds{};
    test.key(key);
    test.wait(
        [&](const auto &) {
          bounds = ReadPhysical<4>(test.vm, window);
          return matches(bounds);
        },
        key);
    trace << key;
    for (auto coordinate : bounds)
      trace << ' ' << coordinate;
    trace << '\n';
  };
  window_key("alt-m", [](const auto &w) {
    return w[0] == 0 && w[1] >= 78 && w[2] == 1 && w[3] >= 58;
  });
  window_key("alt-h", [](const auto &w) {
    return w[1] - w[0] > 70 && w[3] - w[2] < 40;
  });
  window_key("alt-v", [](const auto &w) {
    return w[1] - w[0] < 50 && w[3] - w[2] > 50;
  });
  std::cout << "Verified Home search and replace, keyboard device, and DolDoc "
               "actions\n";
}
