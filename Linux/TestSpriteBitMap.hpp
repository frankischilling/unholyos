#pragma once

inline void CCharacterGraphicsTest::RunSpriteBitMap()
{
  cmd("WinMax;AutoComplete(0);DocClear(,1);");
  if (reference) {
    upload("Linux/Fixtures/SpriteBitMapProbe.HC", true);
    upload("Linux/Fixtures/SpriteBitMapOpsProbe.HC", true);
    upload("Linux/Fixtures/SpriteBitMapCancelProbe.HC", true);
  } else {
    cmd(R"hc(ExeFile2("::/SpriteBitMapProbe.HC");0;)hc");
    cmd(R"hc(ExeFile2("::/SpriteBitMapOpsProbe.HC");0;)hc");
    cmd(R"hc(ExeFile2("::/SpriteBitMapCancelProbe.HC");0;)hc");
  }
  cmd(R"hc("BMPTR %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)hc");
  const auto mouse = addresses("BMPTR ", {16, 1, 1});
  cmd(R"hc("BMXY %X %X %X\n",&bm_x,&bm_y,&sys_focus_task;)hc");
  const auto anchor = addresses("BMXY ", {8, 8, 8});
  const auto owner = ReadPhysical<1>(vm, anchor[2])[0];
  Check(in_memory(owner, sizeof(CTask)), "Missing sprite bitmap task");
  const auto choose = [&](std::string_view label) {
    click_cell(visible(wait_text(label)).find(label), mouse);
  };
  const auto bitmap = [&](std::string_view label) {
    click_sprite_menu("Sprite BitMap Menu", label, mouse);
  };
  // Undo and Trim reopen the same menu. The old pixels can outlive the
  // popup, and the next task can reuse its address.
  const auto menu_task = [&](uint64_t previous) {
    uint64_t number = 0;
    wait(
        [&](const Cells &cells) {
          if (visible(cells).find("Sprite BitMap Menu") == std::string::npos)
            return false;
          const auto popup = ReadPhysical<1>(vm, owner + offsetof(CTask, popup_task))[0];
          if (!in_memory(popup, sizeof(CTask)) ||
              ReadPhysical<1>(vm, anchor[2])[0] != popup)
            return false;
          number = ReadPhysical<1>(vm, popup + offsetof(CTask, task_num))[0];
          return number != previous;
        },
        "The sprite bitmap menu did not regain focus");
    return number;
  };
  const auto reopen_menu = [&](std::string_view label) {
    const auto previous = menu_task(UINT64_MAX);
    bitmap(label);
    menu_task(previous);
  };
  const auto mode = [&](std::string_view label) {
    wait(
        [&](const Cells &) {
          if (ReadPhysical<1>(vm, anchor[2])[0] != owner ||
              ReadPhysical<1>(vm, owner + offsetof(CTask, popup_task))[0])
            return false;
          const auto data =
              ReadPhysical<4>(vm, owner + offsetof(CTask, task_title));
          const std::string_view title(
              reinterpret_cast<const char *>(data.data()), sizeof(data));
          return title.starts_with(label) && title[label.size()] == '\0';
        },
        ("The bitmap tool did not take mouse input for " + std::string(label)).c_str());
  };

  vm.ResetDeadline(220s);
  cmd("SpriteBitMapProbe;");
  wait_text("Sprite bitmap probe");
  key("ctrl-r");
  wait_text("Sprite Main Menu");
  auto x0 = int64_t(ReadPhysical<1>(vm, anchor[0])[0]);
  auto y0 = int64_t(ReadPhysical<1>(vm, anchor[1])[0]);
  const auto click = [&](int64_t x, int64_t y, bool right = false) {
    move_pointer(x0 + x, y0 + y, mouse, 0);
    pointer_button(true, mouse, right);
    pointer_button(false, mouse, right);
  };
  const auto drag = [&](int64_t x1, int64_t y1, int64_t x2, int64_t y2) {
    move_pointer(x0 + x1, y0 + y1, mouse, 0);
    pointer_button(true, mouse);
    move_pointer(x0 + x2, y0 + y2, mouse, 0);
    pointer_button(false, mouse);
  };
  const auto reopen = [&] {
    click(25, 24, true);
    wait_text("Sprite BitMap Menu");
  };
  click_sprite_menu("Sprite Main Menu", "+] Convert to BitMap or Edit BitMap", mouse);
  wait_text("Background Color");
  choose("WHITE");
  wait_text("Use These Extents");
  choose("Drag-Out New Extents");
  mode("BitMap");
  drag(24, 23, 8, 9);
  bitmap("Color");
  choose("BLUE");
  bitmap("Point");
  mode("Point");
  click(23, 22);
  reopen();
  reopen_menu("Undo");
  bitmap("Rect");
  mode("Rect");
  drag(13, 11, 15, 13);
  reopen();
  bitmap("Copy to Clip");
  mode("Copy");
  drag(12, 10, 16, 14);
  bitmap("Paste Transparent Clip");
  mode("Paste Transparent");
  click(18, 16);
  reopen();
  reopen_menu("Trim to Extents");
  bitmap("Exit  Sprite");
  const auto capture_sprite = [&](const char *name) {
    wait(
        [&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find("Sprite BitMap Menu") == std::string::npos &&
                 screen.find("Sprite Main Menu") == std::string::npos &&
                 ReadPhysical<1>(vm, anchor[2])[0] == owner &&
                 !ReadPhysical<1>(vm, owner + offsetof(CTask, popup_task))[0];
        },
        "The sprite editor did not close");
    key("esc");
    const auto result = addresses("BMOUT ", {1, 8, 1});
    const auto size = ReadPhysical<1>(vm, result[1])[0];
    Check(size && size < 1024 && in_memory(result[0], size),
          "Invalid sprite bitmap data");
    const auto path = dir / name;
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(result[0]) + R"(,"size":)" + std::to_string(size) +
               R"(,"filename":")" + path.string() + R"("}})");
    return FileRead(path);
  };
  const auto bytes = capture_sprite("sprite-bitmap.bin");
  constexpr size_t width = 9, height = 9, stride = 16, header = 17;
  Check(bytes.size() == header + stride * height + 1 && bytes[0] == 23 &&
            ReadLE(bytes, 1, 4) == 13 && ReadLE(bytes, 5, 4) == 11 &&
            ReadLE(bytes, 9, 4) == width && ReadLE(bytes, 13, 4) == height &&
            bytes.back() == 0,
        "Converted bitmap has incorrect origin, size, or format");
  for (size_t y = 0; y < height; ++y)
    for (size_t x = 0; x < stride; ++x) {
      const auto expected = x >= width                               ? 0xFF
                            : (x < 3 && y < 3) || (x >= 6 && y >= 6) ? 1
                            : x == 1 && y == 4                       ? 4
                                                                     : 15;
      Check(bytes[header + y * stride + x] == expected,
            "Converted bitmap pixels differ");
    }
  std::cout << "Converted, edited, and trimmed a sprite bitmap\n";

  vm.ResetDeadline(160s);
  cmd("DocClear(,1);SpriteBitMapProbe(1);");
  wait_text("Sprite bitmap probe");
  key("ctrl-r");
  wait_text("Sprite Main Menu");
  x0 = int64_t(ReadPhysical<1>(vm, anchor[0])[0]);
  y0 = int64_t(ReadPhysical<1>(vm, anchor[1])[0]);
  choose("(10,10):3W,2H");
  click_sprite_menu("Sprite Main Menu", "+] Convert to BitMap or Edit BitMap", mouse);
  wait_text("Background Color");
  choose("WHITE");
  choose("Use These Extents");
  bitmap("Point");
  mode("Point");
  click(12, 11);
  reopen();
  bitmap("Abort Sprite");
  wait_text("Convert to BitMap or Edit BitMap");
  click_sprite_menu("Sprite Main Menu", "Exit  Sprite", mouse);
  const auto replaced = capture_sprite("sprite-bitmap-abort.bin");
  constexpr size_t replacement_point = header + 8 * 4;
  Check(replaced.size() == replacement_point + 10 && replaced[0] == 23 &&
            ReadLE(replaced, 1, 4) == 10 && ReadLE(replaced, 5, 4) == 10 &&
            ReadLE(replaced, 9, 4) == 5 && ReadLE(replaced, 13, 4) == 4 &&
            replaced[replacement_point] == 8 &&
            ReadLE(replaced, replacement_point + 1, 4) == 14 &&
            ReadLE(replaced, replacement_point + 5, 4) == 13 &&
            replaced.back() == 0,
        "Bitmap replacement did not preserve the following point");
  constexpr uint8_t pixels[] = {
      2, 4, 15, 15, 15, 0, 0, 0,
      1, 15, 3, 15, 15, 0, 0, 0,
      15, 15, 15, 15, 15, 0, 0, 0,
      15, 15, 15, 15, 15, 0, 0, 0};
  Check(std::equal(std::begin(pixels), std::end(pixels),
                   replaced.begin() + header),
        "Aborting bitmap edits did not restore the converted pixels");
  cmd("Free(bm_body);bm_body=NULL;");
  std::cout << "Replaced a selected bitmap and discarded its edits\n";

  vm.ResetDeadline(160s);
  cmd("DocClear(,1);SpriteBitMapOpsProbe;");
  wait_text("Bitmap operations 7");
  cmd("SpriteTrimRows;");
  wait_text("Trim rows 630 35 35");
  cmd("SpriteCropRows;");
  wait_text("Crop rows 356 DONE");
  std::cout << "The bitmap editor passed 700 trims and 356 crops with padding checks\n";

  cmd("SpriteBitMapDirectProbe;");
  reopen_menu("Trim to Extents");
  bitmap("+] Sprite Main Menu");
  wait_text("Bitmap direct 1");
  std::cout << "The direct bitmap menu trimmed its image and restored the entry flags\n";

  vm.ResetDeadline(160s);
  cmd("DocClear(,1);SpriteBitMapCancelProbe;");
  reopen_menu("Trim to Extents");
  bitmap("Line");
  mode("Line");
  key("shift-esc");
  wait_text("Trim cancel -1 13 24 14 25");
  wait_text("Trim image 1 1 4 1");
  cmd("6*7;");
  wait_text("ans=0x0000002A=42");
  std::cout << "Shift-Esc returned the trimmed image and bounds to the caller\n";
}
