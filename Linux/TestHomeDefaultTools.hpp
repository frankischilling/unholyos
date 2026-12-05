#pragma once

static void VerifyHomeDefaultTools(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload("Linux/Fixtures/HomeDefaultToolsProbe.HC", true);
  else
    test.cmd(R"(ExeFile2("::/HomeDefaultToolsProbe.HC");0;)");
  const std::pair<const char *, const char *> probes[]{
      {"HomeFindProbe;", "Home find 6 2 3 1 2 1 1 1"},
      {"HomeKeyProbe;", "Home keys 1F"},
      {"HomeDocProbe;", "Home doc 7F"}};
  std::ofstream trace(test.dir / "home-default-tools.txt");
  for (const auto &[cmd, expected] : probes) {
    test.cmd(cmd);
    test.wait_text(expected);
    trace << expected << '\n';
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
