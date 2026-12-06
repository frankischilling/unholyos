#pragma once

static int TestDocPlainToggle(int argc, char **argv, bool reference)
{
  char path[] = "/tmp/unholyos-doc-plain-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  const CTextProbe probes[]{
      {"doc-plain-toggle", "/DocPlainToggleProbe.HC", "", "Plain Toggle ",
       "Plain Toggle", "Plain Toggle 1F\n", {}, true},
      {"doc-format-keys", "/DocFormatKeyProbe.HC", "", "Format Keys ",
       "Format Keys", "Format Keys FF\n", {}, true},
      {"doc-line-tree-keys", "/DocLineTreeKeyProbe.HC", "", "Line Tree Keys ",
       "Line Tree Keys", "Line Tree Keys 7F\n", {}, true},
      {"doc-pagination", "/DocPaginationProbe.HC", "", "Page Keys ",
       "Page Keys", "Page Keys 3FF\n", {}, true},
      {"doc-window-keys", "/DocWindowKeyProbe.HC", "", "Window Keys ",
       "Window Keys", "Window Keys 1F\n", {}, true},
      {"doc-delete-keys", "/DocDeleteKeyProbe.HC", "", "Delete Keys ",
       "Delete Keys", "Delete Keys 3FF DONE\n", {}, true},
      {"doc-cursor-nodes", "/DocCursorNodeProbe.HC", "", "Cursor Nodes ",
       "Cursor Nodes", "Cursor Nodes 7F DONE\n", {}, true},
      {"doc-insert-nodes", "/DocInsertNodeProbe.HC", "", "Typed Entries ",
       "Typed Entries", "Typed Entries 7 DONE\n", {}, true},
      {"doc-special-text", "/DocSpecialTextProbe.HC", "", "Special Keys ",
       "Special Keys", "Special Keys FF DONE\n", {}, true},
      {"doc-data-keys", "/DocDataKeyProbe.HC", "", "Data Keys ",
       "Data Keys", "Data Keys 7F DONE\n", {}, true},
      {"doc-form-parity", "/DocFormParityProbe.HC", "", "Form Parity ",
       "Form Parity", "Form Parity 3FF DONE\n", {}, true},
      {"doc-form-zero-width", "/DocFormZeroWidthProbe.HC", "", "Form Zero Width ",
       "Form Zero Width", "Form Zero Width 1F DONE\n", {}, true},
      {"doc-layout-bounds", "/DocLayoutBoundsProbe.HC", "", "Layout Bounds ",
       "Layout Bounds", "Layout Bounds F DONE\n", {}, true}};
  try {
    fs::create_directories(dir);
    if (!reference)
      for (const auto &probe : probes)
        VerifyHostModuleMedia(argv[3], std::string("Linux/Fixtures") + probe.source,
                              probe.source + 1);
    CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, {}, false, reference);
    vm.Connect();
    DriveCharacterGraphics(
        vm, dir, reference ? "" : vm.Boot(dir / "serial.log"), reference, false,
        false, false, false, false, false, false, false, probes, {},
        0x20000000, {}, CStockStartup::None, CDesktopTest::DocPlainToggle);
    vm.Quit();
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
