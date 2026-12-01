#pragma once

inline void CCharacterGraphicsTest::RunSpriteMesh(bool multicore)
{
  cmd("WinMax;AutoComplete(0);DocClear(,1);");
  cmd(R"hc("MCPU %d\n",mp_cnt;)hc");
  wait_text(multicore ? "MCPU 2" : "MCPU 1");
  if (reference)
    upload("Linux/Fixtures/SpriteMeshEditorProbe.HC", true);
  else
    cmd(R"hc(ExeFile2("::/SpriteMeshEditorProbe.HC");0;)hc");
  if (reference) {
    for (const auto *type : {"CMeshEdVertex", "CMeshEdTri", "CMeshFrame"}) {
      cmd(std::string(R"("Mesh size %d\n",sizeof()") + type + ");");
      const std::regex pattern("Mesh size ([0-9]+)");
      std::string evidence;
      std::smatch match;
      wait(
          [&](const Cells &cells) {
            evidence = visible(cells);
            return std::regex_search(evidence, match, pattern);
          },
          "Could not measure the reference mesh record");
      std::cout << type << ' ' << match[1].str() << '\n';
      cmd("DocClear(,1);");
    }
  }
  cmd(R"hc("MMP %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)hc");
  const auto mouse = addresses("MMP ", {16, 1, 1});
  cmd(R"hc("MFT %X %X %X\n",&sys_focus_task,&sys_focus_task,&sys_focus_task;)hc");
  const auto focus = addresses("MFT ")[0];
  const auto owner = ReadPhysical<1>(vm, focus)[0];
  Check(in_memory(owner, sizeof(CTask)), "Missing sprite mesh task");
  const auto choose = [&](std::string_view label) {
    click_cell(visible(wait_text(label)).find(label), mouse);
  };
  const auto wait_for_editor = [&] {
    const auto draw_slot = owner + offsetof(CTask, draw_it);
    const auto popup_slot = owner + offsetof(CTask, popup_task);
    try {
      wait(
          [&](const Cells &) {
            return ReadPhysical<1>(vm, focus)[0] == owner &&
                   !ReadPhysical<1>(vm, popup_slot)[0] &&
                   ReadPhysical<1>(vm, draw_slot)[0];
          },
          "The mesh editor did not open");
    } catch (const std::exception &) {
      std::cerr << std::hex << "Task " << owner << " focus "
                << ReadPhysical<1>(vm, focus)[0] << " popup "
                << ReadPhysical<1>(vm, popup_slot)[0] << " draw "
                << ReadPhysical<1>(vm, draw_slot)[0] << std::dec << '\n';
      throw;
    }
  };

  const auto save = [&](const char *file) {
    key("esc");
    wait_text("Create or Edit 3D Mesh");
    choose("Exit  Sprite");
    wait(
        [&](const Cells &cells) {
          return visible(cells).find("Sprite Main Menu") == std::string::npos &&
                 ReadPhysical<1>(vm, focus)[0] == owner &&
                 !ReadPhysical<1>(vm, owner + offsetof(CTask, popup_task))[0];
        },
        "The sprite editor did not close");
    key("esc");
    const auto result = addresses("MOUT ", {1, 8, 1});
    const auto size = ReadPhysical<1>(vm, result[1])[0];
    Check(size && size < 1024 && in_memory(result[0], size),
          "Invalid sprite mesh data");
    const auto path = dir / file;
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(result[0]) + R"(,"size":)" +
               std::to_string(size) + R"(,"filename":")" + path.string() +
               R"("}})");
    return FileRead(path);
  };

  vm.ResetDeadline(160s);
  cmd("SpriteMeshEditorProbe;");
  wait_text("Sprite mesh probe");
  key("ctrl-r");
  wait_text("Sprite Main Menu");
  choose("Mesh 3V,1T");
  choose("Create or Edit 3D Mesh");
  wait_text("Jump cursor Z");
  choose("OKAY");
  wait_for_editor();
  key("1");
  key("5");
  key("shift-r");
  const auto bytes = save("sprite-mesh.bin");
  Check(bytes.size() == 71 && bytes[0] == 24 && bytes[61] == 8 &&
            bytes.back() == 0,
        "Mesh edit did not preserve the next sprite element");
  constexpr int32_t fields[]{3,  1,  10, -5, 0, 10, -15, 0,
                             20, -5, 0,  4,  0, 2,  1};
  for (size_t i = 0; i < std::size(fields); ++i)
    Check(ReadLE(bytes, 1 + i * 4, 4) == uint32_t(fields[i]),
          "The transformed mesh coordinates or triangles differ");
  Check(ReadLE(bytes, 62, 4) == 1 && ReadLE(bytes, 66, 4) == 1,
        "The point following the mesh moved");
  std::cout << "Edited a selected mesh and preserved the next sprite element\n";

  vm.ResetDeadline(160s);
  cmd("DocClear(,1);SpriteMeshEditorProbe(1);");
  wait_text("Sprite mesh probe");
  key("ctrl-r");
  wait_text("Sprite Main Menu");
  choose("Create or Edit Shiftable 3D Mesh");
  auto prompt = visible(wait_text("rest of the sprite?"));
  click_cell(prompt.rfind("YES"), mouse);
  wait_text("Jump cursor Z");
  choose("OKAY");
  wait_for_editor();

  const auto box = ReadPhysical<8>(vm, owner + offsetof(CTask, pix_left));
  const auto screen_axis = [](int64_t origin, int64_t size, int64_t scroll) {
    const auto center = size / 2 - scroll;
    return origin + scroll + center - center % 5;
  };
  const auto cx = screen_axis(box[0], box[2], box[6]);
  const auto cy = screen_axis(box[3], box[5], box[7]);
  constexpr int64_t vertices[][2]{{-40, -20}, {40, -20}, {0, 35}};
  const auto snap_cursor = [](int64_t center, int64_t offset) {
    const auto pos = center + offset + (offset > 0 ? 4 : 0);
    return pos - pos % 5;
  };
  const auto click_vertices = [&] {
    for (const auto &p : vertices) {
      move_pointer(snap_cursor(cx, p[0]), snap_cursor(cy, p[1]), mouse, 0);
      pointer_button(true, mouse);
      pointer_button(false, mouse);
    }
  };
  click_vertices();
  key("t");
  click_vertices();
  key("m");
  key("shift-a");
  key("ctrl-c");
  key("ctrl-v");
  const auto created = save("sprite-mesh-created.bin");
  Check(created.size() == 135 && created[0] == 8 && created[9] == 25 &&
            created.back() == 0 && ReadLE(created, 1, 4) == 1 &&
            ReadLE(created, 5, 4) == 1,
        "Creating a shiftable mesh did not keep the preceding point");
  constexpr int32_t created_fields[]{
      0, 0,  0,   6, 2, -40, -20, 0, 40, -20, 0, 0, 35, 0, -40, -20,
      0, 40, -20, 0, 0, 35,  0,   4, 0,  1,   2, 4, 3,  4, 5};
  for (size_t i = 0; i < std::size(created_fields); ++i)
    Check(ReadLE(created, 10 + i * 4, 4) == uint32_t(created_fields[i]),
          "Creating a mesh produced different coordinates or triangles");
  cmd("Free(mesh_out);mesh_out=NULL;");
  std::cout << "Created a shiftable mesh and duplicated its triangle\n";
}
