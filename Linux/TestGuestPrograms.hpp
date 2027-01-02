#pragma once

#include "TestSpriteDrawing.hpp"
#include "TestSpriteBitMap.hpp"
#include "TestSpriteMesh.hpp"
#include "TestScreenCast.hpp"
#include "TestGodForms.hpp"
#include "TestCompilerWarnings.hpp"
#include "TestNativeSourceMap.hpp"
#include "ReferenceStorage.hpp"

#include <tuple>

void CCharacterGraphicsTest::RunPrograms()
{
  if (music_demo) {
    vm.ResetDeadline(180s);
    cmd("I64 mu1=&scrncast.snd_head,mu2=&scrncast.ona;");
    cmd("I64 mu3=&music.play_note_num;");
    cmd(R"("Sound MU %X %X %X\n",mu1,mu2,mu3;)");
    auto [head, ona, note_num] = addresses("MU ", {24, 1, 8});
    cmd("ScrnCast(1,1);DocClear(,1);");
    cmd(R"(ExeFile("::/Demo/Snd/OhGreat.HC");)");
    wait([&](const Cells &cells) {
      return visible(cells).find("is a god of love.") != std::string::npos;
    }, "OhGreat did not play its first line", 600);
    snapshot("music-playing");
    // The original checks ScanChar between complete verses, not each note.
    key("x");
    wait([&](const Cells &cells) {
      auto screen = visible(cells);
      return std::regex_search(screen, std::regex(":/Home> *\\n")) &&
             screen.find("world isn't always nice.") != std::string::npos;
    }, "OhGreat did not finish the song after a real key", 2400);
    Check(ReadPhysical<1>(vm, ona, 'b')[0] == 0,
          "OhGreat left the speaker playing");
    Check(ReadPhysical<1>(vm, note_num)[0] == 4,
          "OhGreat did not finish its last phrase");
    auto node = ReadPhysical<1>(vm, head)[0];
    auto previous = head;
    auto last_time = ReadPhysical<1>(vm, head + 16)[0];
    Bytes notes;
    std::set<uint64_t> visited;
    while (node != head) {
      Check(in_memory(node, 25) && visited.insert(node).second &&
                notes.size() < 512, "Invalid recorded song queue");
      auto entry = ReadPhysical<3>(vm, node);
      Check(entry[1] == previous && entry[2] >= last_time,
            "Broken song queue or timestamps");
      notes.push_back(ReadPhysical<1>(vm, node + 24, 'b')[0]);
      previous = node;
      last_time = entry[2];
      node = entry[0];
    }
    Check(ReadPhysical<1>(vm, head + 8)[0] == previous && !notes.empty(),
          "OhGreat did not record a complete sound queue");
    // One complete verse captured from the pinned TempleOS guest.
    constexpr uint8_t tones[]{
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      74, 75, 77, 75, 77, 75, 74, 70, 68, 67, 68, 70,
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      79, 77, 75, 74, 75, 77, 79, 70, 68, 67, 68, 70,
      74, 75, 77, 75, 77, 75, 74, 70, 68, 67, 68, 70,
    };
    Bytes expected{0, 0};
    for (auto tone : tones) {
      expected.push_back(tone);
      expected.push_back(0);
    }
    expected.push_back(0);
    Check(notes == expected, "OhGreat note events differ from the reference");
    std::cout << "OhGreat events " << notes.size() << ':';
    for (auto note : notes) std::cout << ' ' << unsigned(note);
    std::cout << '\n';
    std::ofstream out(dir / "music-notes.bin", std::ios::binary);
    out.write(reinterpret_cast<const char *>(notes.data()), notes.size());
    out.close();
    snapshot("music-exit");
    cmd("ScrnCast(0,1);");
    cmd(R"("Done Music exit %d\n",7*9;)");
    wait_text("Music exit 63");
    return;
  }
  if (blot) {
    cmd(R"("BL %X %X %X\n",gr.dc->body,&Fs->pix_left,&Fs->pix_top;)");
    auto [pixels, left, top] = addresses("BL ", {640 * 480, 8, 8});
    cmd("DocClear(,1);DCFill;MsSet(620,460);");
    cmd(R"(ExeFile("::/Demo/Graphics/Blot.HC");)");
    // The demo refreshes and sleeps after each of its 64 blits.
    wait([&](const Cells &cells) {
      return visible(cells).find("PRESS A KEY") != std::string::npos;
    }, "Blot animation did not reach its prompt", 650);
    auto bitmap = [&](std::string name) {
      auto file = dir / (name + ".raw");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(pixels) + R"(,"size":307200,"filename":")" +
                 file.string() + R"("}})");
      auto bytes = FileRead(file);
      Check(bytes.size() == 640 * 480, "Incomplete blot drawing");
      return bytes;
    };
    auto drawn = bitmap("blot-drawn");
    std::array<uint64_t, 256> colors{};
    uint64_t hash = 0xcbf29ce484222325ULL;
    for (auto pixel : drawn) {
      colors[pixel]++;
      hash = (hash ^ pixel) * 0x100000001b3ULL;
    }
    std::cout << "Blot " << std::hex << hash << std::dec << " origin "
              << ReadPhysical<1>(vm, left)[0] << ' ' << ReadPhysical<1>(vm, top)[0]
              << " colors " << colors[4] << ' ' << colors[1] << ' ' << colors[14]
              << ' ' << colors[255] << '\n';
    Check(colors[4] && colors[1] && colors[14], "Blot did not draw all three colors");
    Check(hash == 0xed339cb81a835d9dULL && colors[4] == 17188 &&
              colors[1] == 3556 && colors[14] == 1600 && colors[255] == 284856,
          "Blot drawing differs from the pinned reference");
    snapshot("blot-drawn");
    key("spc");
    wait([&](const Cells &) {
      auto data = bitmap("blot-cleared");
      return std::all_of(data.begin(), data.end(), [](uint8_t c) { return c == 255; });
    }, "Blot did not clear graphics on exit");
    wait_text("T:/Home>");
    cmd("3*21;");
    wait_text("=63");
    snapshot("blot-exit");
    return;
  }
  if (screen_capture) {
    cmd("CBlkDev *scbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    cmd("scbd->max_blk=4095;BlkDevAdd(scbd,,0,1);HomeSet(\"B:/\");");
    if (!reference)
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        const auto setup = screen.find("scbd->max_blk=4095;");
        return setup != std::string::npos && screen.find(prompt, setup) != std::string::npos;
      }, "RAM drive setup did not return to the terminal");
    cmd("Let2Drv('B',0)->drv_let;");
    wait_text("=66");
    cmd("CTask *sct=gr.dc->win_task;");
    cmd(R"("SC %X %X %X\n",gr.dc->body,&sct->pix_left,&sct->pix_top;)");
    auto [pixels, left, top] = addresses("SC ", {640 * 480, 8, 8});
    cmd("DocClear(,1);DCFill;MsSet(480,360);");
    cmd("U8 *scbody=gr.dc->body;");
    cmd("I64 sci;for(sci=0;sci<8;sci++)MemSet(scbody+156484+sci*640,4,16);");
    auto bitmap = [&] {
      auto file = dir / "capture-bitmap.bin";
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(pixels) + R"(,"size":307200,"filename":")" +
                 file.string() + R"("}})");
      auto data = FileRead(file);
      Check(data.size() == 640 * 480, "Incomplete capture overlay");
      return data;
    };
    cmd(R"(ExeFile("::/Demo/Graphics/ScrnCapture.HC");)");
    wait_text("Capture scrn...");
    wait_text("PRESS A KEY");
    snapshot("capture-prompt");
    key("spc");
    wait_text("View captured scrn...");
    snapshot("capture-view-prompt");
    key("spc");
    const int x = 324 + int(ReadPhysical<1>(vm, left)[0]);
    const int y = 244 + int(ReadPhysical<1>(vm, top)[0]);
    Check(x >= 0 && x + 16 <= 640 && y >= 0 && y + 8 <= 480,
          "Screen capture rectangle outside window");
    wait([&](const Cells &) {
      const auto data = bitmap();
      if (std::count_if(data.begin(), data.end(), [](uint8_t c) {return c < 16;}) < 10000)
        return false;
      for (int j = 0; j < 8; j++)
        for (int i = 0; i < 16; i++)
          if (data[(y+j)*640+x+i] != 4)
            return false;
      return true;
    }, "Original capture did not restore the image and test rectangle");
    snapshot("capture-replay");
    key("spc");
    wait([&](const Cells &) {
      const auto data = bitmap();
      return std::all_of(data.begin(), data.end(), [](uint8_t c) {return c == 255;});
    }, "Screen capture did not clear the overlay");
    wait_text("T:/Home>");
    cmd(R"(CDC *sd=GRRead("B:/DemoScrnShot");)");
    cmd(R"("SAVED %d %d %d\n",sd->width,sd->height,sd->body[156484];)");
    wait_text("SAVED 640 480 4");
    cmd("DCDel(sd);");
    snapshot("capture-cleanup");
    std::cout << "Original ScrnCapture.HC saved, replayed and cleared a GR image\n";
  }
  if (desktop == CDesktopTest::SpriteCode) {
    cmd("I64 sb_mask=128;");
    cmd(R"("Sidebar bit %d %d\n",&7,Bt(&sb_mask,&7);)");
    wait_text("Sidebar bit 7 1");
    std::cout << "An address-of literal preserved the sprite sidebar selection bit\n";
    if (reference) {
      cmd("I64 spt_n;");
      cmd(R"(U8 *spt_p=FileRead("::/Demo/Graphics/SpriteText.HC",&spt_n);)");
      cmd(R"("SPRTSRC %X %X %X\n",spt_p,&spt_n,&spt_p;)");
      const auto source = addresses("SPRTSRC ", {1, 8, 8});
      const auto size = ReadPhysical<1>(vm, source[1])[0];
      Check(size && size < 65536, "Invalid reference SpriteText.HC size");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(source[0]) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + (dir / "SpriteText.HC").string() + R"("}})");
      Check(FileRead(dir / "SpriteText.HC") == FileRead("Demo/Graphics/SpriteText.HC"),
            "SpriteText.HC differs from the original distribution");
      cmd("Free(spt_p);");
    }
    cmd(R"hc(DocClear(,1);ExeFile2("::/Demo/Graphics/SpriteText.HC");0;)hc");
    const auto output = visible(wait_text("33333333333};"));
    Check(output.find("ENTIRE SPRITE CODE") != std::string::npos &&
              output.find("Color{BROWN/DKGRAY};") != std::string::npos &&
              output.find("Rect{(-77,-6):(156,246)};") != std::string::npos &&
              output.find("PolyPoint 491 (10,63)") != std::string::npos,
          ("Original SpriteText.HC did not emit sprite code\n" + output).c_str());
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteCodeProbe.HC"), true);
    else
      cmd(R"hc(DocClear(,1);ExeFile2("::/SpriteCodeProbe.HC");0;)hc");
    const auto report = visible(wait_text("SPRTCODE "));
    Check(report.find("SPRT ABI 45 16 16 16") != std::string::npos &&
              report.find("SPRT HDR 17 17 25 17 13 13") != std::string::npos &&
              report.find("SPRTCODE 13 281 538") != std::string::npos,
          ("Sprite code output or queued element layout differs\n" + report).c_str());
    constexpr size_t bytes = 8192;
    const auto fields = addresses("CODEBUF ", {bytes, 8, 8});
    const auto file = dir / "sprite-code.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + file.string() + R"("}})");
    constexpr uint32_t expected[]{0x4F990E26, 0x9434F9C6};
    CheckSpriteFrames(FileRead(file), 4096, expected);
    cmd("Free(sprite_code_report);");
    std::cout << "Ran the original SpriteText.HC demo\n";
    if (reference)
      upload("Linux/Fixtures/SpriteParseProbe.HC", true);
    else
      cmd(R"hc(DocClear(,1);ExeFile2("::/SpriteParseProbe.HC");0;)hc");
    const auto data = addresses("PARSEBUF ", {1, 1, 8});
    const auto parsed = visible(wait_text("SPPARSE "));
    const uint64_t first = std::stoull(parsed.substr(parsed.find("SPPARSE ") + 11));
    const auto second = ReadPhysical<1>(vm, data[2])[0];
    for (const auto &[ptr, size, name, expected_hash] :
         {std::tuple{data[0], first, "sprite-parsed.bin", 0x06CF0A91u},
          std::tuple{data[1], second, "sprite-reparsed.bin", 0x195AF1ECu}}) {
      Check(size == 629 && in_memory(ptr, size),
            "Invalid parsed sprite extent");
      const auto capture = dir / name;
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(ptr) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + capture.string() + R"("}})");
      CheckSpriteFrames(FileRead(capture), size, std::span(&expected_hash, 1));
    }
    Check(parsed.find("SPPARSE 3F ") != std::string::npos,
          ("Sprite parse or recovery differed\n" + parsed).c_str());
    cmd("Free(sprite_parse_again);");
    std::cout << "Parsed sprite code, round-tripped it, and recovered from an error\n";
    vm.ResetDeadline(150s);
    if (reference)
      upload("Linux/Fixtures/SpriteTextEditProbe.HC", true);
    else
      cmd(R"hc(DocClear(,1);ExeFile2("::/SpriteTextEditProbe.HC");0;)hc");
    const auto open_edit = [&](const char *call) {
      cmd(call);
      wait_text("Sprite Edit as Text");
      wait_text("Click for Help");
      wait_text("Pt{(4,6)};");
      key("end");
    };
    const auto capture_edit = [&](const char *marker, const char *name,
                                  const Bytes &expected) {
      const auto result = addresses(marker, {1, 8, 1});
      const auto size = ReadPhysical<1>(vm, result[1])[0];
      Check(size == expected.size() && in_memory(result[0], size),
            "Invalid edited sprite extent");
      const auto path = dir / name;
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(result[0]) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + path.string() + R"("}})");
      Check(FileRead(path) == expected, "Edited sprite attachment bytes differ");
    };
    open_edit("SpriteTextEditProbe(1);");
    type("Pt{(8,13)};");
    wait_text("Pt{(8,13)};");
    key("esc");
    wait_text("EDIT1 1 3 15");
    capture_edit("EDITB1 ", "sprite-edit-accepted.bin",
                 {1,4,8,4,0,0,0,6,0,0,0,8,8,0,0,0,13,0,0,0,0});

    open_edit("SpriteTextEditProbe(2);");
    type("Bogus{};");
    wait_text("Bogus{};");
    key("esc");
    const auto error=visible(wait_text("sprite element type name at \"Bogus\""));
    const auto callers=error.find("&LexExcept &Code2Sprite &SpriteEdText &SpriteTextEditProbe ERROR: Expecting");
    Check(callers!=error.npos && error.find("sprite element type name at",callers)==callers+81,
          ("Wrong sprite edit callers or word wrap\n"+error).c_str());
    key("esc");
    wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find("sprite element type name at") == std::string::npos &&
             text.find("Sprite Edit as Text") != std::string::npos &&
             text.find("Bogus{};") != std::string::npos;
    }, "The sprite text editor did not reopen the malformed draft");
    key("shift-esc");
    wait_text("EDIT2 0 2 15");
    capture_edit("EDITB2 ", "sprite-edit-canceled.bin", {1,4,0x88,4,0,0,0,6,0,0,0,0});
    cmd("Free(edit_sprite_body);");
    std::cout << "Edited a sprite, reopened a malformed draft, and preserved the canceled attachment\n";
    vm.ResetDeadline(240s);
    if (reference)
      upload("Linux/Fixtures/SpriteMenuProbe.HC", true);
    else
      cmd(R"hc(DocClear(,1);ExeFile2("::/SpriteMenuProbe.HC");0;)hc");
    // Packed results from the TempleOS DVD under the same VM settings.
    constexpr size_t transform_sizes[]{729, 684};
    constexpr uint32_t transform_hashes[]{0x7BE4F338, 0x0854B894};
    for (size_t i = 0; i < std::size(transform_sizes); ++i) {
      const auto index = std::to_string(i + 1);
      cmd(("SpriteTransformProbe(sprite_parse_body," + index + ");").c_str());
      const auto fields = addresses("SPTRANS" + index + " ", {1, 8, 1});
      const auto size = ReadPhysical<1>(vm, fields[1])[0];
      Check(size == transform_sizes[i] && in_memory(fields[0], size),
            "Invalid transformed sprite extent");
      const auto capture = dir / ("sprite-transform-" + index + ".bin");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(fields[0]) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + capture.string() + R"("}})");
      CheckSpriteFrames(FileRead(capture), size, std::span(transform_hashes + i, 1));
      const auto original = dir / "sprite-transform-input.bin";
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(fields[2]) + R"(,"size":)" + std::to_string(first) +
                 R"(,"filename":")" + original.string() + R"("}})");
      Check(FileRead(original) == FileRead(dir / "sprite-parsed.bin"),
            "SpriteTransform changed its input");
    }
    cmd("Free(sprite_transform_body);Free(sprite_parse_body);");
    std::cout << "Transformed the packed sprite through HolyC\n";
    cmd(R"("SPMOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
    const auto mouse = addresses("SPMOUSE ", {16, 1, 1});
    const auto choose = [&](std::string_view label) {
      click_cell(visible(wait_text(label)).find(label), mouse);
    };
    const auto open_sprite = [&](int run) {
      cmd(("SpriteMenuProbe(" + std::to_string(run) + ");").c_str());
      wait_text("Sprite resource probe");
      key("ctrl-r");
      if (run == 3) {
        wait_text("Graphic Sprite Resource Menu");
        choose("Make Sprite");
      }
      wait_text("Sprite Main Menu");
      wait_text("Sprite SideBar");
      if (run == 1) {
        const auto pt = visible(wait_text("(4,6)")).find("(4,6)");
        click_cell(pt, mouse);
        wait([&](const Cells &cells) {
          const auto pos = visible(cells).find("(4,6)");
          if (pos == std::string::npos)
            return false;
          constexpr uint8_t red_on_white = 0xFC;
          const auto attr = uint8_t(cells[(pos / 81) * 80 + pos % 81 + 2] >> 8);
          return attr == red_on_white || attr == (red_on_white ^ 0xFF);
        }, "Picking a sprite element did not mark its sidebar row red");
      }
      choose("+] Sprite Edit Menu");
      wait_text("Select/Unselect All");
      if (run == 1) {
        choose("+] Sprite Main Menu");
        wait_text("Planar Symmetry");
        choose("+] Sprite Edit Menu");
        wait_text("Select/Unselect All");
      }
      choose("Edit as Text");
      wait_text("Sprite Edit as Text");
      if (run != 3)
        wait_text("Pt{(4,6)};");
      key("end");
      type("Pt{(8,13)};");
      wait_text("Pt{(8,13)};");
      key("esc");
      wait([&](const Cells &cells) {
        const auto text = visible(cells);
        return text.find("Sprite Edit as Text") == std::string::npos &&
               text.find("Select/Unselect All") != std::string::npos;
      }, "The sprite edit menu did not reopen");
      choose(run == 2 ? "Abort Sprite" : "Exit  Sprite");
      wait([&](const Cells &cells) {
        const auto text = visible(cells);
        return text.find("Sprite resource probe") != std::string::npos &&
               text.find("Sprite SideBar") == std::string::npos &&
               text.find("Select/Unselect All") == std::string::npos;
      }, "The sprite editor did not return to the document");
      key("esc");
    };
    open_sprite(1);
    wait_text("SPMENU1 1 21");
    capture_edit("SPMENUB1 ", "sprite-menu-saved.bin",
                 {1,4,8,4,0,0,0,6,0,0,0,8,8,0,0,0,13,0,0,0,0});
    open_sprite(2);
    wait_text("SPMENU2 1 12");
    capture_edit("SPMENUB2 ", "sprite-menu-aborted.bin",
                 {1,4,8,4,0,0,0,6,0,0,0,0});
    open_sprite(3);
    wait_text("SPMENU3 1 10");
    capture_edit("SPMENUB3 ", "sprite-menu-inserted.bin",
                 {8,8,0,0,0,13,0,0,0,0});
    cmd("Free(sprite_menu_body);sprite_menu_body=NULL;");
    std::cout << "Used Ctrl+R to edit, abort and insert sprite resources\n";

    cmd("SpriteOriginQueueProbe;");
    const auto origin_queue = visible(wait_text("SPORIGIN ABI "));
    std::ofstream(dir / "sprite-origin-queue.txt") << origin_queue;
    cmd(R"("SPANCHOR %X %X %X\n",&sprite_menu_x,&sprite_menu_y,&sys_focus_task;)");
    const auto anchor = addresses("SPANCHOR ", {8, 8, 8});
    const auto owner = ReadPhysical<1>(vm, anchor[2])[0];
    Check(in_memory(owner, sizeof(CTask)), "Missing sprite editor task");
    cmd("SpriteMenuProbe(4);");
    wait_text("Sprite resource probe");
    key("ctrl-r");
    wait_text("Sprite SideBar");
    choose("+] Sprite Edit Menu");
    wait_text("Select/Unselect All");
    const auto x = int64_t(ReadPhysical<1>(vm, anchor[0])[0]),
               y = int64_t(ReadPhysical<1>(vm, anchor[1])[0]);
    const auto wait_for_action = [&](std::string_view title) {
      const auto failure = "The sprite edit action did not take the pointer: " +
                           std::string(title);
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        if (screen.find("Select/Unselect All") != std::string::npos ||
            ReadPhysical<1>(vm, anchor[2])[0] != owner ||
            ReadPhysical<1>(vm, owner + offsetof(CTask, popup_task))[0])
          return false;
        const auto name = ReadPhysical<3>(vm, owner + offsetof(CTask, task_title));
        const std::string_view raw(reinterpret_cast<const char *>(name.data()),
                                   sizeof(name));
        return raw.starts_with(title) && raw[title.size()] == '\0';
      }, failure.c_str());
    };
    choose("Set Origin");
    wait_for_action("Set Origin");
    click_pixel(x + 12, y + 8, mouse);
    wait_text("(-8,-2)");
    wait_text("(-2,4)");
    const auto drag = [&](int64_t dx, int64_t dy) {
      move_pointer(x + 80, y + 64, mouse);
      pointer_button(true, mouse);
      move_pointer(x + 80 + dx, y + 64 + dy, mouse);
      pointer_button(false, mouse);
    };
    choose("Shift Selected Elems");
    wait_for_action("Shift Selected");
    drag(8, 6);
    wait_text("(0,4)");
    wait_text("(6,10)");
    choose("(6,10)");
    choose("Insert Shift SubOrigin");
    wait_for_action("Insert Shift SubOrigin");
    drag(-6, 8);
    wait_text("(-6,8)");
    choose("Insert Clip Sprite's");
    wait_text("You will probably want to shift around");
    choose("OKAY");
    wait_text("(20,21)");
    wait_text("(30,31)");
    choose("Exit  Sprite");
    wait([&](const Cells &cells) {
      return visible(cells).find("Sprite SideBar") == std::string::npos;
    }, "The sprite edit menu did not close after the origin operations");
    key("esc");
    wait_text("SPMENU4 1 57");
    capture_edit("SPMENUB4 ", "sprite-menu-origin.bin",
                 {1,4,8,0,0,0,0,4,0,0,0,7,3,0,0,0,5,0,0,0,
                  7,250,255,255,255,8,0,0,0,8,20,0,0,0,21,0,0,0,
                  8,30,0,0,0,31,0,0,0,8,6,0,0,0,10,0,0,0,0});
    cmd("Free(sprite_menu_body);sprite_menu_body=NULL;");
    Check(origin_queue.find("SPORIGIN ABI 1") != std::string::npos,
          ("Sprite queue origin update differed\n" + origin_queue).c_str());
    std::cout << "Moved the sprite origin and the selected elements, then inserted a sub-origin and clipboard sprites\n";

    vm.ResetDeadline(180s);
    cmd("SpritePointOverlayProbe;");
    wait_text("SPCTRLABI 1");
    const auto surface = addresses("SPCTRLPX ", {1, 4, 4});
    const auto overlay_width = ReadPhysical<1>(vm, surface[1], 'w')[0],
               overlay_height = ReadPhysical<1>(vm, surface[2], 'w')[0];
    Check(overlay_width == 640 && overlay_height == 480 &&
              in_memory(surface[0], overlay_width * overlay_height),
          "Invalid sprite control-point overlay");
    cmd("SpriteMenuProbe(5);");
    wait_text("Sprite resource probe");
    key("ctrl-r");
    wait_text("Sprite SideBar");
    choose("+] Sprite Edit Menu");
    wait_text("Select/Unselect All");
    const auto gx = int64_t(ReadPhysical<1>(vm, anchor[0])[0]),
               gy = int64_t(ReadPhysical<1>(vm, anchor[1])[0]);
    const auto begin_points = [&](std::string_view item, std::string_view title) {
      choose(item);
      wait_text("You can switch between points");
      choose("OKAY");
      wait_for_action(title);
    };
    const auto gesture = [&](int64_t x1, int64_t y1, int64_t x2, int64_t y2) {
      move_pointer(gx + x1, gy + y1, mouse);
      pointer_button(true, mouse);
      move_pointer(gx + x2, gy + y2, mouse);
      pointer_button(false, mouse);
    };
    const auto end_points = [&](const char *key_name = "esc") {
      key(key_name);
      wait_text("Select/Unselect All");
    };
    const auto shift_element = [&](int64_t dx, int64_t dy) {
      choose("Shift Selected Elems");
      wait_for_action("Shift Selected");
      gesture(160, 108, 160 + dx, 108 + dy);
      wait_text("Select/Unselect All");
    };

    begin_points("Shift Points", "Shift Points");
    gesture(48, 24, 56, 28);
    end_points("shift-esc");

    begin_points("Select Elems", "Select");
    const auto handle_x = gx + 46, handle_y = gy + 23;
    Check(handle_x >= 0 && uint64_t(handle_x + 3) < overlay_width &&
              handle_y >= 0 && uint64_t(handle_y) < overlay_height,
          "Sprite control-point handle is outside the overlay");
    const auto handle = surface[0] + handle_y * overlay_width + handle_x;
    const auto wait_for_handle = [&](uint64_t color) {
      const std::array<uint64_t, 4> expected{color, WHITE, WHITE, color};
      wait([&](const Cells &) { return ReadPhysical<4>(vm, handle, 'b') == expected; },
           "Sprite control-point handle colors did not match");
    };
    wait_for_handle(BLACK);
    click_pixel(gx + 50, gy + 26, mouse);
    wait_for_handle(RED);
    end_points();
    shift_element(6, 8);

    begin_points("Unsel Elems", "Unselect");
    click_pixel(gx + 54, gy + 32, mouse);
    end_points();
    begin_points("Select Elems with Rects", "Select Rects");
    gesture(80, 30, 100, 50);
    gesture(123, 84, 110, 65);
    end_points();
    begin_points("Unsel Elems with Rects", "Unselect Rects");
    gesture(85, 35, 95, 45);
    end_points();
    shift_element(4, -6);

    choose("Select/Unselect All");
    wait_text("Select/Unselect All");
    begin_points("Shift Points", "Shift Points");
    gesture(54, 32, 58, 38);
    end_points();

    begin_points("Shift Points with Rects", "Shift Rects");
    gesture(136, 74, 140, 78);
    key("r");
    gesture(86, 36, 94, 44);
    gesture(160, 108, 166, 112);
    key("p");
    gesture(22, 32, 24, 34);
    click_pixel(gx + 160, gy + 108, mouse, true);
    wait_text("Select/Unselect All");
    choose("Exit  Sprite");
    wait([&](const Cells &cells) {
      return visible(cells).find("Sprite SideBar") == std::string::npos;
    }, "The sprite edit menu did not return after editing control points");
    key("esc");
    wait_text("SPMENU5 1 54");
    capture_edit("SPMENUB5 ", "sprite-menu-points.bin",
                 {1,4,10,24,0,0,0,34,0,0,0,58,0,0,0,38,0,0,0,
                  8,96,0,0,0,44,0,0,0,15,120,0,0,0,66,0,0,0,24,0,0,0,
                  14,0,0,0,0,0,0,0,0,0,0,0,0});
    std::cout << "Selected and moved sprite control points, combined rectangles, and canceled a drag\n";

    vm.ResetDeadline(120s);
    cmd("SpriteMenuProbe(6);");
    wait_text("Sprite resource probe");
    key("ctrl-r");
    wait_text("Sprite SideBar");
    choose("+] Sprite Edit Menu");
    wait_text("Select/Unselect All");
    const auto tx = int64_t(ReadPhysical<1>(vm, anchor[0])[0]),
               ty = int64_t(ReadPhysical<1>(vm, anchor[1])[0]);
    begin_points("Select Elems", "Select");
    click_pixel(tx + 48, ty + 24, mouse);
    end_points();
    const auto transform_offsets = [&](const char *x, const char *y) {
      choose("Transform Selected Elems");
      wait_text("Z Offset:");
      key("home");
      for (int i = 0; i < 6; ++i)
        key("tab");
      type(x);
      key("tab");
      type(y);
    };
    transform_offsets("    5.000000", "   -7.000000");
    key("esc");
    wait_text("Select/Unselect All");
    transform_offsets("    5.000000", "   -7.000000");
    key("shift-esc");
    wait_text("Select/Unselect All");
    choose("Select/Unselect All");
    wait_text("Select/Unselect All");
    transform_offsets("    3.000000", "    2.000000");
    key("esc");
    wait_text("Select/Unselect All");
    choose("Exit  Sprite");
    wait([&](const Cells &cells) {
      return visible(cells).find("Sprite SideBar") == std::string::npos;
    }, "The sprite editor stayed open after transforming the selection");
    key("esc");
    wait_text("SPMENU6 1 29");
    capture_edit("SPMENUB6 ", "sprite-menu-transformed.bin",
                 {1,4,10,24,0,0,0,19,0,0,0,56,0,0,0,19,0,0,0,
                  8,93,0,0,0,42,0,0,0,0});
    cmd("Free(sprite_menu_body);sprite_menu_body=NULL;");
    std::cout << "Transformed the selection, canceled an edit, and transformed all elements\n";

    vm.ResetDeadline(120s);
    cmd("DocClear(,1);");
    if (reference)
      upload("Linux/Fixtures/SpriteEdDirectProbe.HC",true);
    else
      cmd(R"(ExeFile2("::/SpriteEdDirectProbe.HC");0;)");
    cmd("SpriteEdDirectProbe;");
    wait([&](const Cells &cells) {
      if (visible(cells).find("Sprite SideBar")==std::string::npos)
        return false;
      constexpr auto next_task=offsetof(CTask,next_task);
      auto task=ReadPhysical<1>(vm,owner+next_task)[0];
      for (unsigned i=0;i<64 && task!=owner && in_memory(task,sizeof(CTask));++i) {
        const auto title=ReadPhysical<sizeof(CTask::task_title)/sizeof(uint64_t)>(
            vm,task+offsetof(CTask,task_title));
        const std::string_view raw(reinterpret_cast<const char *>(title.data()),
                                   sizeof(title));
        if (raw.substr(0,raw.find('\0')).find("SpriteSideBarTask(")!=std::string::npos)
          return true;
        task=ReadPhysical<1>(vm,task+next_task)[0];
      }
      return false;
    },"The sidebar task title is missing the running command");
    choose("Select/Unselect All");
    choose("+] Sprite Main Menu");
    wait_text("Sprite edit direct 1 2 1");
    std::cout << "The original edit menu selected both elements and restored the document flags\n";

    vm.ResetDeadline(120s);
    cmd("DocClear(,1);");
    if (reference)
      upload("Linux/Fixtures/SpriteMainDirectProbe.HC",true);
    else
      cmd(R"(ExeFile2("::/SpriteMainDirectProbe.HC");0;)");
    cmd("SpriteMainDirectProbe;");
    wait_text("Right-Click to get back to this menu.");
    choose("Transform On  (for use with 3D icons)");
    choose("Exit  Sprite");
    wait_text("Sprite main direct 0 1");
    std::cout << "The original main menu saved a transform element and restored the document flags\n";

    return;
  }
  if (desktop == CDesktopTest::GrabMouse) {
    if (reference) {
      cmd("I64 mouse_src_size;");
      cmd(R"(U8 *mouse_src=FileRead("::/Adam/AMouse.HC",&mouse_src_size);)");
      cmd(R"("MOUSESRC %X %X %X\n",mouse_src,&mouse_src_size,&mouse_src;)");
      const auto source = addresses("MOUSESRC ", {1, 8, 8});
      const auto size = ReadPhysical<1>(vm, source[1])[0];
      Check(size && size < 65536, "Invalid reference AMouse.HC size");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(source[0]) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + (dir / "AMouse.HC").string() + R"("}})");
      cmd("Free(mouse_src);");
      upload(fs::absolute("Linux/Fixtures/GrabMouseProbe.HC"), true);
    } else
      cmd(R"hc(ExeFile2("::/GrabMouseProbe.HC");0;)hc");
    const auto result = visible(wait_text("GRABMS "));
    constexpr size_t bytes = 4 * 32 * 32;
    const auto fields = addresses("GRABPIX ", {bytes, 8, 8});
    const auto file = dir / "grab-mouse.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + file.string() + R"("}})");
    Check(result.find("GRABMS 7 38") != std::string::npos,
          ("Unexpected mouse sprite results\n" + result).c_str());
    constexpr uint32_t expected[]{0x173949B8, 0xE197EF31, 0x317BFD1D,
                                  0x317BFD1D};
    CheckSpriteFrames(FileRead(file), 32 * 32, expected);
    cmd("Free(grab_mouse_pixels);");
    std::cout << "Drew both grab cursors and the invalid-sprite placeholder\n";
    return;
  }
  if (desktop == CDesktopTest::DocSpriteMesh) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/DocSpriteMeshProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/DocSpriteMeshProbe.HC");0;)hc");
    const auto result = visible(wait_text("DOCMESH "));
    constexpr size_t bytes = 5 * 64 * 64;
    const auto fields = addresses("DMPIX ", {bytes, 8, 8});
    const auto file = dir / "doc-sprite-mesh.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + file.string() + R"("}})");
    Check(result.find("DOCMESH F ") != std::string::npos,
          ("Unexpected DolDoc sprite mesh results\n" + result).c_str());
    constexpr uint32_t expected[]{0x67BF1E81, 0x02658651, 0xF147932A,
                                  0x67BF1E81, 0x67BF1E81};
    CheckSpriteFrames(FileRead(file), 64 * 64, expected);
    cmd("Free(doc_mesh_pixels);");
    std::cout << "Rotated DolDoc meshes and shared depth between sprite entries\n";
    return;
  }
  if (desktop == CDesktopTest::DocSpriteHit) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/DocSpriteHitProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/DocSpriteHitProbe.HC");0;)hc");
    const auto result = visible(wait_text("Sprite hit "));
    Check(result.find("Sprite hit 0 49 0 -1 0 -1 0") != std::string::npos,
          ("Unexpected DolDoc sprite hit results\n" + result).c_str());
    std::cout << "Matched DolDoc sprite hits, hidden sprites and tag origins\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteInterpolation) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteInterpolationProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/SpriteInterpolationProbe.HC");0;)hc");
    const auto result = visible(wait_text("GEOMIX "));
    Check(result.find("GEOMIX FFFF ") != std::string::npos,
          ("Unexpected sprite interpolation results\n" + result).c_str());
    constexpr size_t bytes = 12 * 512;
    const auto fields = addresses("MIXBUF ", {bytes, 8, 8});
    const auto file = dir / "sprite-interpolation.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(bytes) +
               R"(,"filename":")" + file.string() + R"("}})");
    constexpr uint32_t expected[]{0xC9CF37A9, 0xF33D8FC9, 0x44FD4C07,
                                  0x07040B24, 0x5CA650B5, 0xD1753AC9,
                                  0x02537816, 0x8112859A, 0xE86B7961,
                                  0x1464D5D4, 0xD294D921, 0x7B32E330};
    CheckSpriteFrames(FileRead(file), 512, expected);
    cmd("Free(mix_buf);");
    std::cout << "Interpolated twelve packed sprite poses including longer paths and meshes\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteGeometry) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteGeometryProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/SpriteGeometryProbe.HC");0;)hc");
    const auto result = visible(wait_text("GEO "));
    Check(result.find("GEO 3F0F 6 14336") != std::string::npos,
          ("Sprite transform state or extent differs from TempleOS\n" + result)
              .c_str());
    constexpr size_t frame_size = 128 * 112, pixels = 6 * frame_size;
    const auto fields = addresses("GEOBUF ", {pixels, 8, 8});
    const auto bitmap = dir / "sprite-geometry.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(pixels) +
               R"(,"filename":")" + bitmap.string() + R"("}})");
    constexpr uint32_t expected[]{0x00B4D6AC, 0x7D0FF540, 0xE69A51CE,
                                  0x9C2ADCF5, 0x6C93CCBE, 0xDB16463A};
    CheckSpriteFrames(FileRead(bitmap), frame_size, expected);
    cmd("Free(geo_buf);");
    cmd(R"hc(ExeFile2("::/Demo/Graphics/Extents.HC");0;)hc");
    wait_text("PRESS A KEY");
    key("spc");
    const auto extents = visible(wait_text("Y: "));
    Check(extents.find("X: -11 to 49") != std::string::npos &&
              extents.find("Y: -12 to 23") != std::string::npos,
          ("Original Extents.HC reported different bounds\n" + extents)
              .c_str());
    if (reference) {
      cmd("I64 ext_size;");
      cmd(R"(U8 *ext_src=FileRead("::/Demo/Graphics/Extents.HC",&ext_size);)");
      cmd(R"("EXTSRC %X %X %X\n",ext_src,&ext_size,&ext_src;)");
      const auto source = addresses("EXTSRC ", {1, 8, 8});
      const auto size = ReadPhysical<1>(vm, source[1])[0];
      Check(size && size < 65536, "Invalid reference Extents.HC size");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(source[0]) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + (dir / "Extents.HC").string() + R"("}})");
      Check(FileRead(dir / "Extents.HC") == FileRead("Demo/Graphics/Extents.HC"),
            "Extents.HC differs from the original distribution");
      cmd("Free(ext_src);");
    }
    std::cout << "Original Extents.HC reported X: -11 to 49 and Y: -12 to 23\n";
    std::cout << "Verified sprite rotation, extent, and raster conversion\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteText) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteTextProbe.HC"), true);
    else {
      CheckTextProbes(boot,{&composite_probe,1});
      cmd(R"hc(ExeFile2("::/SpriteTextProbe.HC");0;)hc");
    }
    const auto result = visible(wait_text("GRTEXT "));
    Check(result.find("GRTEXT FF 8 20480") != std::string::npos,
          ("Sprite text ABI or return values differ from TempleOS\n" + result)
              .c_str());
    constexpr size_t frame_size = 160 * 128, pixels = 8 * frame_size;
    const auto fields = addresses("TEXTBUF ", {pixels, 8, 8});
    const auto bitmap = dir / "sprite-text.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(pixels) +
               R"(,"filename":")" + bitmap.string() + R"("}})");
    constexpr uint32_t expected[]{0xC22B3FC0, 0x76A7B396, 0x08A2F7DC,
                                  0x61C724D6, 0x03AB0000, 0xF2414248,
                                  0xADF8A374, 0xD662EB64};
    CheckSpriteFrames(FileRead(bitmap), frame_size, expected);
    cmd("Free(text_buf);");
    std::cout << "Rendered packed text and called the HolyC graphics text APIs\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteCurves) {
    if (reference) {
      upload(fs::absolute("Linux/Fixtures/KernelImageEntry.HC"),true);
      upload(fs::absolute("Linux/Fixtures/SpriteCurvesProbe.HC"),true);
    } else {
      cmd(R"hc(ExeFile2("::/Linux/KernelImageEntry.HC");0;)hc");
      cmd(R"hc(ExeFile2("::/SpriteCurvesProbe.HC");0;)hc");
    }
    const auto result = visible(wait_text("CURVES "));
    Check(result.find("CURVES 1FF 9 5120") != std::string::npos,
          ("Sprite curve layout or state differs from TempleOS\n" + result)
              .c_str());
    const auto trace = visible(wait_text("CURVECB "));
    Check(trace.find("CURVECB 7FF") != std::string::npos,
          ("Curve callback sequence or control word differs from source\n" + trace).c_str());
    const auto raster = visible(wait_text("RASTER "));
    Check(raster.find("RASTER 7FF 0") != std::string::npos,
          ("Sprite3 changed raster state or used a different entry\n" + raster).c_str());
    if (!reference) {
      cmd(R"hc(ExeFile2("::/SpriteCurveSourceProbe.HC");0;)hc");
      const auto source = visible(wait_text("SOURCECURVES "));
      Check(source.find("SOURCECURVES 7FF") != std::string::npos,
            ("Sprite3 differs from Adam's compiled HolyC body\n" + source).c_str());
    }
    constexpr size_t frame_size = 80 * 64, pixels = 9 * frame_size;
    cmd(R"("CURVEBUF %X %X %X\n",curve_buf,&curve_n,&curve_buf;)");
    const auto fields = addresses("CURVEBUF ", {pixels, 8, 8});
    const auto bitmap = dir / "sprite-curves.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(pixels) +
               R"(,"filename":")" + bitmap.string() + R"("}})");
    constexpr uint32_t expected[]{0x9561FCCA, 0x53A5E4F6, 0x6511B2B7,
                                  0xA80222DE, 0x318D0FC2, 0x61B1BBF6,
                                  0x62737AE0, 0x93233775, 0x8CEF14DF};
    CheckSpriteFrames(FileRead(bitmap), frame_size, expected);
    cmd("Free(curve_buf);");
    std::cout << "Rendered nine packed sprite curves and rotated rectangles\n";
    return;
  }
  if (desktop == CDesktopTest::SpriteMesh) {
    if (reference)
      upload(fs::absolute("Linux/Fixtures/SpriteMeshProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/SpriteMeshProbe.HC");0;)hc");
    std::string terminal;
    std::smatch mesh_match, body_match;
    const std::regex mesh_result(R"(MESH ([0-9]+ [0-9]+ [0-9]+ [0-9]+ [A-F0-9]+))");
    const std::regex body_result(R"(BODY ([A-F0-9]+ [A-F0-9]+ [A-F0-9]+ [A-F0-9]+))");
    wait(
        [&](const Cells &cells) {
          terminal = visible(cells);
          if (terminal.find("Compiler Parse Error") != std::string::npos ||
              terminal.find("Except:Compiler") != std::string::npos)
            throw std::runtime_error(
                "Could not compile the sprite mesh probe\n" + terminal);
          return std::regex_search(terminal, mesh_match, mesh_result) &&
                 std::regex_search(terminal, body_match, body_result);
        },
        "The sprite mesh probe did not finish");
    const std::string mesh = mesh_match[1].str(), body = body_match[1].str();
    Check(mesh == "31 60 5 16667 C8C0E04A" &&
              body == "F33F72AB C8C0E04A DB700F76 B86BDEB6",
          ("Sprite mesh output differs from TempleOS\n" + terminal).c_str());
    std::ofstream outcome(dir / "sprite-mesh.txt");
    outcome << mesh << '\n' << body << '\n';
    outcome.close();
    Check(bool(outcome), "Could not save sprite mesh result");
    constexpr size_t frame_size = 80 * 32, pixels = 5 * frame_size;
    cmd(R"("MESHBUF %X %X %X\n",mesh_probe_pixels,&mesh_calls,&mesh_winding;)");
    const auto fields = addresses("MESHBUF ", {pixels, 8, 8});
    const auto bitmap = dir / "sprite-mesh.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(pixels) +
               R"(,"filename":")" + bitmap.string() + R"("}})");
    constexpr uint32_t expected[]{0xC8C0E04A, 0xF33F72AB, 0xC8C0E04A,
                                  0xDB700F76, 0xB86BDEB6};
    CheckSpriteFrames(FileRead(bitmap), frame_size, expected);
    cmd("Free(mesh_probe_pixels);");
    std::cout << "Mesh " << mesh << "\nBody " << body << '\n';
    return;
  }
  if (desktop == CDesktopTest::MultiProc) {
    vm.ResetDeadline(180s);
    if (reference)
      upload(fs::absolute("Linux/Fixtures/MultiProcProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/MultiProcProbe.HC");0;)hc");
    std::string terminal;
    std::smatch match;
    const std::regex result("MP probe ([0-9]+) ([0-9A-F]+) ");
    wait([&](const Cells &cells) {
      terminal = visible(cells);
      if (terminal.find("Except:Compiler") != std::string::npos ||
          terminal.find("Compiler Parse Error") != std::string::npos)
        throw std::runtime_error("Could not compile the multicore probe\n" + terminal);
      return std::regex_search(terminal, match, result);
    }, "The multicore probe did not finish", 4000);
    Check(match[2].str() == "3FFF", ("Multicore check failed\n" + terminal).c_str());
    unsigned count = std::stoul(match[1].str());
    std::ofstream outcome(dir / "multicore-count.txt");
    outcome << count << '\n';
    outcome.close();
    Check(bool(outcome), "Could not save multicore count");
    if (reference)
      upload(fs::absolute("Linux/Fixtures/MPHashProbe.HC"),true);
    else
      cmd(R"hc(ExeFile2("::/MPHashProbe.HC");0;)hc");
    const auto symbols=visible(wait_text("MP symbols "));
    Check(symbols.find("MP symbols -1 DONE")!=std::string::npos,
          ("Missing inherited symbols on CPU\n"+symbols).c_str());
    std::cout<<"Idle, Seth and worker tasks found HolyC definitions on "<<count<<" CPUs\n";
    if (reference)
      upload(fs::absolute("Linux/Fixtures/MPPrintProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/MPPrintProbe.HC");0;)hc");
    const auto printed=visible(wait_text("MP print "));
    const auto expected="MP print "+std::to_string(count)+" 1000 F DONE";
    Check(printed.find(expected)!=std::string::npos,
          ("Multicore print probe failed\n"+printed).c_str());
    std::cout << expected << '\n';
    if (reference)
      upload(fs::absolute("Linux/Fixtures/WinTimingProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/WinTimingProbe.HC");0;)hc");
    wait_text("Window idle sample 1");
    std::cout << "CPU idle factors matched consecutive timer samples\n";
    if (reference)
      upload(fs::absolute("Linux/Fixtures/ODEProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/Linux/Fixtures/ODEProbe.HC");0;)hc");
    const auto ode_screen=visible(wait_text("ODE checks "));
    Check(ode_screen.find("ODE checks 1FFF")!=std::string::npos,
          ("ODE probe failed\n"+ode_screen).c_str());
    std::cout << "ODE checks 1FFF\n";
    if (reference)
      upload(fs::absolute("Linux/Fixtures/IrqFrame.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/IrqFrame.HC");0;)hc");
    wait_text("IRQ frame 37 1 1 1");
    if (count > 1) {
      cmd(R"hc(ExeFile2("::/Demo/MultiCore/Lock.HC");0;)hc");
      const std::string locked = "Correct Cnt:2000000 Actual Cnt:2000000";
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        if (screen.find("Except:Compiler") != std::string::npos ||
            screen.find("Compiler Parse Error") != std::string::npos)
          throw std::runtime_error("Could not compile original Lock.HC\n" + screen);
        const auto first = screen.find("Correct Cnt:2000000 Actual Cnt:");
        return first != std::string::npos &&
               screen.find(locked, first + 1) != std::string::npos;
      }, "The original Lock.HC demo did not finish both tests", 4000);
      std::cout << "Original Lock.HC counted 0x2000000 locked increments\n";
      cmd(R"hc(ExeFile2("::/Demo/MultiCore/Interrupts.HC");0;)hc");
      cmd("I64 irq_on=IntEntryGet(I_USER)==&IntBeepOn;");
      cmd(R"("IRQ entries %d %d\n",irq_on,IntEntryGet(I_USER+1)==&IntBeepOff;)");
      wait_text("IRQ entries 1 1");
      cmd(R"(MPInt(I_USER);Sleep(100);"IRQ sound %d\n",scrncast.ona;)");
      wait_text("IRQ sound 34");
      cmd(R"(MPInt(I_USER+1);Sleep(100);"IRQ quiet %d\n",scrncast.ona;)");
      wait_text("IRQ quiet 0");
    }
    if (reference)
      upload(fs::absolute("Linux/Fixtures/ProfilerMPProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/ProfilerMPProbe.HC");0;)hc");
    const auto profiler = visible(wait_text("MP profiler checks "));
    Check(profiler.find("MP profiler checks 7 DONE") != std::string::npos,
          ("Multicore profiler probe failed\n" + profiler).c_str());
    std::cout << "MP profiler checks 7 DONE\n";
    if (reference)
      upload(fs::absolute("Linux/Fixtures/PITTimerProbe.HC"),true);
    else
      cmd(R"hc(ExeFile2("::/PITTimerProbe.HC");0;)hc");
    const auto pit_screen=visible(wait_text("PIT timer checks "));
    const auto *pit_result=count>1 ? "PIT timer checks F DONE" : "PIT timer checks 3 DONE";
    Check(pit_screen.find(pit_result)!=std::string::npos,
          ("PIT timer probe failed\n"+pit_screen).c_str());
    std::cout << pit_result << '\n';
    if (reference)
      upload(fs::absolute("Linux/Fixtures/MultiProcIPIProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/MultiProcIPIProbe.HC");0;)hc");
    auto ipi = visible(wait_text("MP IPI checks "));
    Check(ipi.find("MP IPI checks 3F") != std::string::npos,
          ("Multicore interrupt probe failed\n" + ipi).c_str());
    std::cout << "MP IPI checks 3F\n";
    if (reference)
      upload(fs::absolute("Linux/Fixtures/MultiProcRestartProbe.HC"), true);
    else
      cmd(R"hc(ExeFile2("::/MultiProcRestartProbe.HC");0;)hc");
    auto restart=visible(wait_text("MP restart "));
    const auto restarted="MP restart "+std::to_string(count)+" FF DONE";
    Check(restart.find(restarted)!=std::string::npos,
          ("Multicore restart failed\n"+restart).c_str());
    std::cout<<restarted<<'\n';
    std::cout << "Verified Seth tasks, job results and timers with "
              << count << " configured CPUs\n";
    if (count>1)
      RunDebuggerSession(false,count);
    return;
  }
  if (desktop == CDesktopTest::ScreenCastVideo) {
    RunScreenCastVideo();
    return;
  }
  if (desktop == CDesktopTest::NativeSourceMap) {
    RunNativeSourceMap();
    return;
  }
  auto stage_source = [&](const std::string &name, const std::string &dest) {
    if (reference) {
      cmd(R"(Cd("B:/");)");
      wait_text("B:/>");
      const auto source = fs::absolute(fs::path("Linux/Fixtures") / name);
      upload(source, false, false);
      cmd("\"Source copied %d\\n\",!!FileWrite(\"" + dest + "\",cgprobe," +
          std::to_string(fs::file_size(source)) + ");");
    } else
      cmd("\"Source copied %d\\n\",Copy(\"::/" + name + "\",\"" + dest + "\");");
    wait_text("Source copied 1");
  };
  auto execute_source = [&](const std::string &source) {
    cmd("ExeFile2(\"" + source + "\");\"Source ready %d\\n\",1;");
    wait_text("Source ready 1");
  };
  if (extern_import) {
    const bool jit = desktop == CDesktopTest::ExternImportOptionJIT;
    stage_source(jit ? "ExternImportOptionInvalid.HC" : "ExternImportOption.PRJ",
                 jit ? "ETO.HC" : "ETO.PRJ");
    if (jit) {
      cmd(R"(ExeFile2("ETO.HC");)");
      wait_compiler_exception(reference ? "B:/>" : "A:/>");
      const auto doc = save_diagnostic("extern-import-jit.bin");
      const auto *link = reference ? "FL:B:/ETO.HC,4" : "FL:A:/ETO.HC,4";
      Check(doc.find(R"(import not needed at ";")") != std::string::npos &&
                doc.find(link) != std::string::npos,
            "JIT extern conversion reported a different error");
      std::cout << "JIT rejected the converted import at the declaration\n";
      return;
    }
    cmd(R"("EC %X\n",Cmp("ETO.PRJ",,"ETO.BIN");)");
    wait_text("EC 0");
    cmd("public I64 ETOProvider(I64 n){return n*2;}");
    cmd("public I64 ETOData=11,_ETOData=13;");
    cmd(R"hc(if(Load("ETO.BIN"))"EL %X\n",1;)hc");
    wait_text("EL 1");
    cmd("_extern _ETORun I64 ETORun(I64 value);");
    cmd(R"("EV %X\n",ETORun(2);)");
    wait_text("EV 2A");
    std::cout << "Cmp and Load matched extern conversion and local forward declarations\n";
    return;
  }
  if (desktop == CDesktopTest::TopStatements) {
    stage_source("TopStmt.HC", "TopStmt.HC");
    execute_source("TopStmt.HC");
    wait_text("Top rejects 3F 3F");
    cmd(R"("Top JIT %d\n",_TopStmtResult;)");
    wait_text("Top JIT 42");
    cmd("ts_total=-99;");
    cmd(R"("Top build %d\n",Cmp("TopStmt.HC",,"TopStmt.BIN");)");
    wait_text("Top build 0");
    cmd(R"hc(if(Load("TopStmt.BIN"))"Top load %d\n",1;)hc");
    wait_text("Top load 1");
    cmd("_extern _TopStmtResult I64 LoadedTopStmt();");
    cmd(R"("Top AOT %d\n",LoadedTopStmt;)");
    wait_text("Top AOT 42");
    snapshot("top-statements");
    return;
  }
  if (desktop == CDesktopTest::MixedChain) {
    stage_source("MixedChainProbe.HC", "Chain.HC");
    execute_source("Chain.HC");
    constexpr uint64_t minus18 = 0xFFFFFFFFFFFFFFEE;
    constexpr uint64_t minus19 = 0xFFFFFFFFFFFFFFED;
    constexpr uint64_t three75 = 0x400E000000000002;
    constexpr uint64_t negative19 = 0xC033000000000000;
    // Each pair is the result followed by the bits in the inner destination.
    constexpr uint64_t expected[]{
        minus18, minus18, minus18, minus18,
        3, three75, 3, three75, 3, three75, 3, 3, 3, 3,
        minus18, minus18, 3, 3, negative19, negative19,
        0x40EFFFA000000000, 0x40EFFFA000000000, 3, 3,
        3, three75, minus18, minus18, 3, 3, minus18, minus18,
        0x40EFFFA000000000, 0x40EFFFA000000000,
        0xC031800000000000, minus19, 3, 3,
        0xC032000000000000, minus19, minus18, minus18, 1, three75,
    };
    const auto size = std::to_string(sizeof(expected));
    cmd("U64i *mc=CAlloc(" + size + R"(); "MC %X %X %X\n",mc,&mc,&mc;)");
    const auto addr = addresses("MC ", {sizeof(expected), 8, 8}).front();
    auto capture = [&](const char *filename) {
      const auto file = dir / filename;
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(addr) + R"(,"size":)" + size +
                 R"(,"filename":")" + file.string() + R"("}})");
      auto bytes = FileRead(file);
      Check(bytes.size() == sizeof(expected), "Incomplete chained assignment results");
      for (size_t i = 0; i < std::size(expected); ++i)
        if (ReadLE(bytes, i * 8, 8) != expected[i])
          throw std::runtime_error(std::string(filename) +
                                   " differs from TempleOS at word " + std::to_string(i));
    };
    cmd(R"("MJ %X\n",_MixedChainProbe(mc);)");
    wait_text("MJ 2C");
    capture("mixed-chain-source.bin");
    cmd(R"("MB %X\n",Cmp("Chain.HC",,"Chain.BIN");)");
    wait_text("MB 0");
    cmd(R"hc(if(Load("Chain.BIN"))"ML %X\n",1;)hc");
    wait_text("ML 1");
    cmd("_extern _MixedChainProbe I64 MixedLoaded(U64 *out);");
    cmd(R"("MA %X\n",MixedLoaded(mc);)");
    wait_text("MA 2C");
    capture("mixed-chain-module.bin");
    std::cout << "Mixed chained assignments matched in source and loaded code\n";
    return;
  }
  if (desktop == CDesktopTest::ArrayCast) {
    stage_source("ArrayCastProbe.HC", "Cast.HC");
    execute_source("Cast.HC");
    cmd(R"("CJ %X\n",_ArrayCastProbe;)");
    wait_text("CJ 1F");
    cmd(R"("CC %X\n",Cmp("Cast.HC",,"Cast.BIN");)");
    wait_text("CC 0");
    cmd(R"hc(if(Load("Cast.BIN"))"CL %X\n",1;)hc");
    wait_text("CL 1");
    cmd("_extern _ArrayCastProbe I64 CastLoaded();");
    cmd(R"("CA %X\n",CastLoaded;)");
    wait_text("CA 1F");
    std::cout << "Postfix array casts matched in source and loaded code\n";
    return;
  }
  if (desktop == CDesktopTest::AOTHeapStaticInit) {
    stage_source("HeapStaticInit.PRJ", "HS.PRJ");
    cmd(R"(I64 hs0=GetTSC; "HC %X\n",Cmp("HS.PRJ",,"HS.BIN"); I64 hs1=GetTSC;)");
    wait_text("HC 0");
    cmd(R"hc(I64 hs2=GetTSC; if(Load("HS.BIN"))"HL %X\n",1; I64 hs3=GetTSC;)hc");
    wait_text("HL 1");
    cmd("_extern _HeapStaticCmp I64 HSC();");
    cmd("_extern _HeapStaticLoad I64 HSL();");
    cmd("_extern _HeapStaticValues I64 HSV();");
    cmd(R"(I64 hsc=HSC,hsl=HSL;)");
    cmd(R"("HS %X %X %X\n",hs0<=hsc&&hsc<=hs1,hs2<=hsl&&hsl<=hs3,HSV;)");
    wait_text("HS 1 1 222");
    std::cout << "AOT static values matched compile and load timing, arrays and string relocation\n";
    return;
  }
  if (desktop == CDesktopTest::AOTDataHeap || desktop == CDesktopTest::AOTDataHeapInvalid) {
    const bool invalid = desktop == CDesktopTest::AOTDataHeapInvalid;
    stage_source(invalid ? "HeapGlobalsInvalid.PRJ" : "HeapGlobals.PRJ", "Heap.PRJ");
    cmd(R"("HC %X\n",Cmp("Heap.PRJ",,"Heap.BIN");)");
    wait_text(invalid ? "HC 1" : "HC 0");
    if (invalid) {
      cmd(R"("HN %X\n",FileFind("Heap.BIN")==0;)");
      wait_text("HN 1");
      const auto doc = save_diagnostic("aot-heap-invalid.bin");
      Check(doc.find("Can't init glbl var on data heap in AOT module") != std::string::npos &&
                doc.find("Errs:1 Warns:0 Code:0 Size:0") != std::string::npos,
            "AOT heap initializer reported a different error");
      std::cout << "Cmp rejected the AOT heap initializer without publishing a module\n";
      return;
    }
    cmd(R"(I64 hs;U8 *hb=FileRead("Heap.BIN",&hs);)");
    cmd(R"("HB %X %X %X\n",hb,&hs,&hb;)");
    const auto fields = addresses("HB ", {1, 8, 8});
    const auto size = ReadPhysical<1>(vm, fields[1])[0];
    Check(size && size < 8192 && in_memory(fields[0], size), "Invalid TOSB buffer");
    const auto module = dir / "heap-module.bin";
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(size) +
               R"(,"filename":")" + module.string() + R"("}})");
    CheckAOTDataHeapImage(FileRead(module));
    cmd(R"hc(if(Load("Heap.BIN"))"HL %X\n",1;)hc");
    wait_text("HL 1");
    cmd("_extern _HeapProbeRun I64 HeapRun(I64 v);");
    cmd("_extern _HeapProbeRead I64 HeapRead();");
    cmd(R"("HV %X\n",HeapRun(40);)");
    wait_text("HV 2A");
    cmd(R"("HR %X\n",HeapRead;)");
    wait_text("HR 28");
    std::cout << "Cmp and Load matched the AOT data-heap records and runtime results\n";
    return;
  }
  if (compiler_warning) {
    const auto *name = "CompilerWarningProbe.HC";
    const auto *call = R"("WJ %X\n",WarnUnused(42);)";
    if (forward_warning) {
      name = "ForwardTypeWarningProbe.HC";
      call = R"("WJ %X\n",ForwardRead;)";
    } else if (header_warning) {
      name = "HeaderWarningProbe.HC";
      call = R"("WJ %X\n",HeaderRead(42);)";
    } else if (local_warning) {
      name = "LocalWarningProbe.HC";
      call = R"("WJ %X\n",NWRead(42);)";
    } else if (parser_warning) {
      name = "ParserWarningProbe.HC";
      call = R"("WJ %X\n",PWRead;)";
    }
    if (reference)
      upload(fs::absolute(fs::path("Linux/Fixtures") / name));
    else
      cmd(std::string("ExeFile2(\"::/") + name + "\");");
    wait_text("WW 1");
    cmd("DocClear(,1);");
    cmd(R"("WC %X\n",Cmp("Warn.PRJ",,"Warn.BIN");)");
    wait_text(parser_warning ? "Warns:" : "WC 0");
    cmd(R"(ExeFile("Warn.PRJ");)");
    cmd(call);
    if (!parser_warning)
      wait_text("WJ 2A");
    const auto doc = save_diagnostic("compiler-warnings.bin", parser_warning);
    auto occurrences = [&](std::string_view str) {
      size_t count = 0;
      for (auto pos = doc.find(str); pos != std::string::npos;
           pos = doc.find(str, pos + str.size()))
        count++;
      return count;
    };
    if (parser_warning) {
      CheckParserCallers(doc);
      Check(occurrences("Duplicate type at ") == 2 &&
                occurrences("Duplicate type at in fun 'PWType'.") == 2 &&
                occurrences("Unnecessary parenthesis ") == 10 &&
                occurrences("WJ 2A") == 1 &&
                doc.find("Errs:0 Warns:7 ") != std::string::npos,
            "Parser warnings or AOT count differ");
      Check(occurrences("no size specified at A:/Warn.PRJ,0033") == 2 &&
                occurrences("no size specified at A:/Warn.PRJ,0038") == 2 &&
                occurrences("no size specified at ") == 4 &&
                occurrences("could use I8 displacement at ") == 4 &&
                occurrences(R"(could use I8 displacement at "INC")") == 2 &&
                occurrences("could use I8 displacement at line:0025 ASM_PW_BRANCH @@near") == 2,
            "Assembler warning text, location or count differs");
      for (const auto *symbol : {"PWAtom", "PWLeft", "PWRight", "PWPrefix"}) {
        const auto expected = std::string("Unnecessary parenthesis in fun '") +
                              symbol + "'.";
        if (occurrences(expected) != 2)
          throw std::runtime_error("Unexpected count for " + expected);
      }
      Check(occurrences(R"(Unnecessary parenthesis ";")") == 2,
            "Global parenthesis warning differs");
      for (const auto *line : {"4\"", "5\"", "6\"", "7\"", "10\"", "15\""})
        Check(occurrences(std::string("FL:A:/Warn.PRJ,") + line) == 2,
              "Parser warning source link differs");
      cmd("_extern ASM_PW_BRANCH U8 pw_asm_branch;");
      cmd(R"("%s %X %X %X\n","AW",&pw_asm_branch,&pw_asm_branch,&pw_asm_branch;)");
      const auto code = addresses("AW ", {290, 1, 1})[0];
      const auto file = dir / "assembler-warning-code.bin";
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(code) + R"(,"size":290,"filename":")" +
                 file.string() + R"("}})");
      const auto bytes = FileRead(file);
      Check(bytes.size()==290 && bytes[0]==0xE9 && ReadLE(bytes,1,4)==123 &&
                bytes[128]==0xE9 && ReadLE(bytes,129,4)==124 &&
                bytes[257]==0x90 && ReadLE(bytes,258,2)==0x850F &&
                ReadLE(bytes,260,4)==0xFFFFFFF9 && ReadLE(bytes,264,2)==0x00FE &&
                ReadLE(bytes,266,2)==0x00FF && bytes[268]==0xE8 &&
                ReadLE(bytes,269,4)==0 && bytes[273]==0xC3 &&
                ReadLE(bytes,274,3)==0x011080 && ReadLE(bytes,277,3)==0x011080 &&
                ReadLE(bytes,280,2)==0xC8D8 && ReadLE(bytes,282,2)==0xC9DC &&
                ReadLE(bytes,284,2)==0x08D8 && ReadLE(bytes,286,2)==0xC8D8 &&
                ReadLE(bytes,288,2)==0xC8D8,
            "Assembler warning probe instruction bytes differ");
      std::cout << "Parser and assembler diagnostics matched\n";
      return;
    }
    if (local_warning) {
      Check(occurrences("Unused var") == 2 &&
                occurrences("'spare' in 'NWUnused'") == 2 &&
                occurrences("Unneeded no_warn") == 4 &&
                occurrences("'active' in 'NWUsed'") == 2 &&
                occurrences("'active' in 'NWStill'") == 2 &&
                doc.find("Errs:0 Warns:0 ") != std::string::npos,
            "Local-variable warnings or AOT count differ");
      std::cout << "Local-variable and no_warn diagnostics matched\n";
      return;
    }
    if (header_warning) {
      Check(occurrences("Fun Header return mismatch '") == 4 &&
                occurrences("Fun Header return mismatch 'FHReturn'") == 2 &&
                occurrences("Fun Header return mismatch 'FHOn'") == 2 &&
                occurrences("Fun header args mismatch '") == 18 &&
                occurrences("Unused extern 'FHRedecl'") == 4 &&
                doc.find("Errs:0 Warns:25 ") != std::string::npos,
            "Function header warnings or AOT count differ");
      for (const auto *symbol : {"FHName", "FHClass", "FHCount", "FHNum", "FHText",
                                 "FHAdd", "FHDrop", "FHRedecl", "FHOn"}) {
        const auto expected = std::string("Fun header args mismatch '") + symbol + "'";
        if (occurrences(expected) != 2)
          throw std::runtime_error("Unexpected count for " + expected);
      }
      std::cout << "Function header return and argument warnings matched\n";
      return;
    }
    if (forward_warning) {
      Check(occurrences("Unused extern 'NoUseClass'") == 2 &&
                occurrences("Unused extern 'NoUseUnion'") == 2 &&
                !occurrences("Unused extern 'UsedClass'") &&
                !occurrences("Unused extern 'UsedUnion'") &&
                doc.find("Errs:0 Warns:2 ") != std::string::npos,
            "Forward type warnings or AOT count differ");
      std::cout << "Unused forward class and union warnings matched\n";
      return;
    }
    Check(occurrences(R"(Assert Failed "I64i")") == 2 &&
              occurrences("Function should return val in fun 'NoValue'.") == 4 &&
              occurrences("Function should NOT return val in fun 'VoidValue'.") == 2 &&
              occurrences("Unused extern 'WarnUnused'") == 2 &&
              occurrences("FL:A:/Warn.PRJ,2") >= 6 &&
              occurrences("FL:A:/Warn.PRJ,3") >= 2 &&
              doc.find("Errs:0 Warns:5 ") != std::string::npos,
          "Compiler warning text, source links or AOT count differ");
    std::cout << "HolyC assertion, return and unused-extern warnings matched\n";
    return;
  }
  if (!module_files.empty()) {
    Check(reference && !text_probes.empty(),
          "A module transfer needs a reference text probe");
    vm.ResetDeadline(300s);
    if (std::string_view(text_probes.front().name) == "dev-info-source")
      cmd(R"(DirMk("B:/Adam");)");
    cmd("CBlkDev *hmdrive=Let2BlkDev('B',FALSE);");
    cmd("I64 hmcluster=0,hmsize=0;U8 *hmfile,*hmpath;Bool hmready;");
    for (const auto &module : module_files) {
      vm.ResetDeadline(300s);
      const auto expected = FileRead(module.source);
      cmd("DocClear(,1);");
      upload(module.source, false, false);
      cmd(std::string("hmpath=\"B:/") + module.guest_name + "\";");
      cmd("hmready=hmdrive && hmdrive->type==BDT_RAM;");
      cmd("hmready=hmready && FileFind(hmpath)==0;");
      cmd(R"("HMREADY:%d:END\n",hmready;)");
      wait_text("HMREADY:1:END");
      cmd("hmcluster=FileWrite(hmpath,cgprobe," +
          std::to_string(expected.size()) + ");");
      cmd("Free(cgprobe);");
      cmd("hmsize=0;hmfile=FileRead(hmpath,&hmsize);");
      cmd(R"("HMFILE:%X:%X:%X:END\n",hmfile,hmsize,hmcluster;)");
      const std::regex pattern(
          "HMFILE:([0-9A-Fa-f]+):([0-9A-Fa-f]+):([0-9A-Fa-f]+):END");
      std::smatch match;
      std::string screen;
      wait(
          [&](const Cells &cells) {
            screen = visible(cells);
            return std::regex_search(screen, match, pattern);
          },
          "Missing reference module file readback");
      const auto addr = std::stoull(match[1].str(), nullptr, 16);
      const auto size = std::stoull(match[2].str(), nullptr, 16);
      const auto cluster = std::stoull(match[3].str(), nullptr, 16);
      Check(size == expected.size() && cluster && cluster != UINT64_MAX &&
                in_memory(addr, size),
            "Invalid reference module file readback");
      const auto readback =
          dir / (std::string(module.evidence_name) + "-file-readback.bin");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                 std::to_string(addr) + R"(,"size":)" + std::to_string(size) +
                 R"(,"filename":")" + readback.string() + R"("}})");
      Check(FileRead(readback) == expected,
            "Reference module file bytes differ");
      cmd("Free(hmfile);");
      std::cout << "Verified " << size
                << " module bytes after upload and RAM-file readback\n";
    }
  }
  if (!text_probes.empty()) {
    std::string failures;
    for (const auto &probe : text_probes) {
      if (reference && probe.native_only)
        continue;
      vm.ResetDeadline(150s);
      if (reference && std::string_view(probe.name) == "bmp")
        cmd(R"(ExeFile2("B:/FileBMP.HC");0;)");
      cmd("DocClear(,1);");
      const std::string_view probe_name=probe.name;
      const bool god_input=probe_name=="god-input" || probe_name=="timer-callbacks";
      const bool god_song=probe_name=="song-tables" || probe_name=="god-song";
      const bool god_bible = std::string_view(probe.name) == "god-bible";
      const bool god_doodle = std::string_view(probe.name) == "god-doodle";
      const bool help_idx = std::string_view(probe.name) == "help-idx";
      const bool source_map = std::string_view(probe.name) == "source-map";
      const bool map_project=probe_name=="source-range" ||
          probe_name=="branch-line" || probe_name=="label-line" ||
          probe_name=="dec-branch" || probe_name=="empty-update" || probe_name=="float-store" ||
          probe_name=="float-update" || probe_name=="left-operand" || probe_name=="pointer-operand" ||
          probe_name=="rank" || probe_name=="argument-frame" ||
          probe_name=="segment-store" ||
          probe_name=="asm-local" ||
          probe_name=="condition-field" || probe_name=="dead-label" ||
          probe_name=="operator-line" ||
          probe_name=="label-flow" ||
          probe_name=="bit-operand" ||
          probe_name=="fold-line" || probe_name=="store-line" || probe_name=="float-line" ||
          probe_name=="inline-map" || probe_name=="call-frame" || probe_name=="frame-view" ||
          probe_name=="switch-map" || probe_name=="frame-line" || probe_name=="sub-reg" ||
          probe_name=="extern-map" || probe_name=="extern-frame" || probe_name=="expression-map" ||
          probe_name=="queue-frame" || probe_name=="index-frame" ||
          probe_name=="alias-frame" || probe_name=="mask-branch" || probe_name=="word-bit";
      const bool asm_map = std::string_view(probe.name) == "asm-map-order";
      const bool funseg_cache = std::string_view(probe.name) == "funseg-cache";
      const bool stack_probe = std::string_view(probe.name) == "stack-probe";
      const bool raw_vga = std::string_view(probe.name) == "raw-vga";
      const bool raw_report = std::string_view(probe.name) == "raw-report";
      const bool map_compile = source_map || asm_map || map_project;
      const bool debugger_probe = map_compile || funseg_cache || stack_probe ||
                                  raw_vga || raw_report;
      // Each failed stock ATA read can take four one-second attempts.
      const bool ata_retry=probe_name=="ata-fault" || probe_name=="ata-cluster" ||
                           probe_name=="ata-stream";
      // The stock reader opens the file 1,024 times while a writer
      // competes for the same drive on the single-CPU test machine.
      // The FAT32 probe invalidates the drive cache before each of 512 reads.
      const bool whole_read=probe_name=="whole-file-read" || probe_name=="fat32-run-retry";
      // The mixer renders 28 runs of 131,072 frames before the final hashes.
      // Each compiler sample builds and runs 96 functions, nine times in all.
      // The stock cache test formats a RAM disk and rebuilds its free list.
      // Each fresh optical drive resets the controller before reading the DVD.
      const bool long_probe=map_compile || ata_retry || whole_read || probe_name=="cache-change" ||
                            probe_name=="optical-setup" || probe_name=="optical-blocks" ||
                            probe_name=="snd-mix" || probe_name=="compiler-operands";
      // A map project builds multiple modules. DocFileCalls mounts a
      // fresh RAM disk for each of its 34 read and write failure cases.
      const bool disk_calls=probe_name=="doc-file-calls";
      // Repeated edits can span hundreds of refreshes. The sprite and
      // settings workers allow 9 or 10 seconds for a guest menu to open.
      const bool forms=probe_name.starts_with("widget-") || probe_name=="sprite-resource" ||
                       probe_name=="prompt-input" || probe_name=="doc-page-rollover";
      const unsigned attempts=map_project || disk_calls || forms ||
                              (reference && long_probe) ? 1000 : 180;
      std::array<uint64_t, 3> mouse{};
      if (god_input || god_song) {
        cmd(R"("GIM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
        mouse = addresses("GIM ", {16, 1, 1});
      }
      const bool snd_wave = std::string_view(probe.name) == "snd-wave";
      if (reference && std::string_view(probe.name) == "snd-file") {
        cmd(R"hc(ExeFile2("B:/SndFileRef.HC");"SND ref ready\n";0;)hc");
        wait_text_at_column("SND ref ready", 1);
      }
      if (reference && snd_wave) {
        cmd(R"(ExeFile2("B:/SndWaveRef.HC");0;)");
        cmd(R"(DocClear(,1);ExeFile2("B:/SndWaveProbe.HC");0;)");
      } else if (reference && std::string_view(probe.name) == "dev-info-source") {
        upload(fs::absolute(std::string("Linux/Fixtures") + probe.source), false, false);
        cmd(R"(DocClear(,1);Cd("B:/");ExePutS(cgprobe);Cd("T:/Home");Free(cgprobe);)");
      } else if (probe_name=="doc-compiler-queue" || probe_name=="dvd-installer-source") {
        // The deliberate parse error and the duplicate BDVD_START label
        // can scroll the result and final prompt to the left of the window.
        if (reference) {
          upload(fs::absolute(std::string("Linux/Fixtures")+probe.source),false,false);
          cmd("DocClear(,1);ExePutS(cgprobe);DocPut->line_start_col=0;Free(cgprobe);");
        } else
          cmd(std::string("ExeFile(\"::")+probe.source+"\");DocPut->line_start_col=0;0;");
      } else if (reference && probe.reference_file)
        cmd(std::string("DocClear(,1);ExeFile2(\"") + probe.reference_file + "\");0;");
      else if (debugger_probe) {
        const std::string name = (reference ? "B:" : "::") + std::string(probe.source);
        if (reference) {
          const auto source = fs::absolute(std::string("Linux/Fixtures") + probe.source);
          upload(source, false, false);
          cmd("FileWrite(\"" + name + "\",cgprobe," +
              std::to_string(fs::file_size(source)) + ");");
        }
        const auto load="ExeFile2(\"" + name + "\");0;";
        if (map_project && !reference)
          prompt_command(load,true);
        else
          cmd(load);
        if (map_project && !reference)
          prompt_command(fs::path(probe.source).stem().string()+"(TRUE);0;");
        else if (map_project)
          cmd(fs::path(probe.source).stem().string()+"(TRUE);0;");
        else if (asm_map)
          cmd("AsmMapOrderProbe;0;");
        else if (funseg_cache)
          cmd("FunSegCacheProbe;0;");
        else if (stack_probe)
          cmd("StackProbe;0;");
        else if (raw_vga)
          cmd("RawVGAProbe;0;");
        else if (raw_report)
          cmd("RawReportProbe;0;");
        else {
          cmd("MapProbeMain(TRUE);MapProbeOpen;0;");
          wait_text("x=x*5;", attempts);
          snapshot("source-map-editor");
          key("shift-esc");
        }
      } else if (help_idx) {
        if (reference) {
          const auto source = fs::absolute(std::string("Linux/Fixtures") + probe.source);
          upload(source, false, false);
          cmd("FileWrite(\"B:/HelpIdxProbe.HC\",cgprobe," +
              std::to_string(fs::file_size(source)) + ");");
        }
        cmd(reference
                ? R"hc(ExeFile2("B:/HelpIdxProbe.HC");"Help fixture ready\n";0;)hc"
                : R"hc(ExeFile2("::/HelpIdxProbe.HC");"Help fixture ready\n";0;)hc");
        wait_text_at_column("Help fixture ready", 1);
        if (!reference) {
          cmd(R"(PopUpHelpIndex("PopupGuide",Fs);)");
          wait([&](const Cells &cells) {
            const auto screen = visible(cells);
            return screen.find("PopupGuide") != std::string::npos &&
                   screen.find("The help index preprocessor") != std::string::npos;
          }, "Generated help popup did not show its category", 3000);
          snapshot("help-idx-popup");
          key("shift-esc");
          wait([&](const Cells &cells) {
            const auto screen = visible(cells);
            return screen.find(prompt) != std::string::npos &&
                   screen.find("The help index preprocessor") == std::string::npos;
          }, "Generated help popup did not return to the prompt");
        }
        cmd("DocClear(,1);HelpIdxOpen;0;");
      } else if (reference && (probe_name=="doc-load-state" || probe_name=="kernel-choices" ||
                               probe_name=="dictionary-errors" || probe_name=="utility-files")) {
        auto file=dir/(std::string(probe_name)+".HC");
        std::ofstream(file,std::ios::binary)<<ReferenceStorageSource(probe_name);
        upload(fs::absolute(file),true);
      } else if (reference)
        upload(fs::absolute(std::string("Linux/Fixtures") + probe.source), true);
      else if (god_input || god_song || god_bible || god_doodle ||
               std::string_view(probe.name) == "doc-song" ||
               std::string_view(probe.name) == "god-vocabulary")
        cmd(std::string("ExeFile2(\"::") + probe.source + "\");0;");
      else
        cmd(std::string("ExeFile(\"::") + probe.source + "\");0;");
      if (probe_name=="popup-ranges") {
        for (const auto *label:{"Signed choices","Rounded choices","Factor choices",
                               "Log choices","Alias name","Button choices"}) {
          wait_text(label);
          key(std::string_view(label)=="Button choices" ? "tab" : "down");
          key("spc");
        }
      }
      if (std::string_view(probe.name) == "popup-menus") {
        wait_text("Menu Beta");
        snapshot("popup-menu");
        key("tab");
        key("spc");
        wait_text("Cancel menu");
        key("shift-esc");
        wait_text("Popup Value:");
        key("esc");
        wait_text("One-time probe");
        snapshot("popup-checkbox");
        key("spc");
        key("tab");
        key("spc");
        wait_text("One-time cancel");
        key("shift-esc");
        wait_text("Registry Notice");
        key("spc");
        key("tab");
        key("spc");
      }
      if (help_idx) {
        wait([&](const Cells &cells) {
          return visible(cells).find("Alpha comment from source") != std::string::npos;
        }, "Generated help editor did not show the source comment", 3000);
        snapshot("help-idx-editor");
        key("shift-esc");
      }
      if (std::string_view(probe.name) == "training-input")
        training_input();
      if (std::string_view(probe.name) == "file-editor")
        file_editor();
      if (god_input || god_song)
        GodForms(mouse,probe_name);
      if (std::string_view(probe.name) == "key-map") {
        wait_text("Press the key map probe chord");
        key("ctrl-alt-q");
        const auto key_map = visible(wait([&](const Cells &cells) {
          return visible(cells).find("KeyMap Completed.") != std::string::npos;
        }, "KeyMap did not complete its key description scan", 2700));
        Check(std::regex_search(key_map, std::regex(R"(CTRL ALT +DELETE +Cmd /Reboot)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +ESC +Cmd /Terminal Window)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +TAB +Cmd /Next Focus Task)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +d +Cmd /Enter Debugger)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +m +Cmd /Toggle Mute)")) &&
              std::regex_search(key_map, std::regex(R"(CTRL ALT +v +Cmd /VGA Flush)")),
              "KeyMap is missing a Ctrl-Alt command description");
      }
      constexpr size_t terminal_origin = 2 * 81 + 1;
      unsigned polls=0;
      const auto missing=std::string("Missing completed text probe ")+probe.name;
      const auto cells = wait(
          [&](const Cells &cells) {
            polls++;
            const auto screen = visible(cells);
            // The previous command can leave its DONE line and prompt visible
            // until the window manager repaints the cleared document.
            const auto first = screen.find(probe.first, terminal_origin);
            if (first == std::string::npos)
              return false;
            const auto finish = screen.find(probe.finish, first);
            if (finish == std::string::npos)
              return false;
            const auto pos = screen.find(prompt, finish);
            return pos != std::string::npos && pos % 81 == 1 &&
                   screen.find_first_not_of(' ', pos + prompt.size()) ==
                       screen.find('\n', pos);
          },
          missing.c_str(),
          god_bible || god_doodle || help_idx ? 3000 : attempts);
      if (map_project || disk_calls || forms || probe_name=="blot-packed" || probe_name=="line-state")
        std::cout<<probe.name<<" completed after "<<polls<<" polls\n";
      const auto screen = visible(cells);
      std::ofstream screen_file(
          dir / (std::string(probe.name) + "-reference-screen.txt"));
      screen_file << screen;
      screen_file.close();
      Check(bool(screen_file), "Could not record reference text screen");
      snapshot(probe.name);
      if (probe_name=="parser-callers") {
        cmd("I64 dsz;U8 *dout;");
        CheckDirectCallers(save_diagnostic("parser-callers.dd"));
      }
      if (probe_name=="assembler-callers") {
        cmd("I64 dsz;U8 *dout;");
        CheckAssemblyCallers(save_diagnostic("assembler-callers.dd"));
      }
      if (probe_name=="label-callers") {
        cmd("I64 dsz;U8 *dout;");
        CheckLabelCallers(save_diagnostic("label-callers.dd"));
      }
      if (probe_name=="dead-label") {
        for (auto text:{"Unused label dl_unused","Unused label at in fun 'DLUnused'.",
                        "FL:B:/DL.HC,10"}) {
          auto first=screen.find(text);
          Check(first!=std::string::npos && screen.find(text,first+1)!=std::string::npos,
                "Expected the unused label diagnostic in JIT and AOT");
        }
        Check(screen.find("Errs:0 Warns:1 ")!=std::string::npos,
              "Expected one unused label warning in the loaded project");
      }
      if (std::string_view(probe.name) == "memory-dump")
        Check(screen.find(".. $ABCDEFGHIJKL") != std::string::npos,
              "Memory dump character column differs");
      const auto first = screen.find(probe.first, terminal_origin);
      if (std::string_view(probe.name) == "assert-warning") {
        Check(first / 81 > 2 && first % 81 == 1,
              "Reference assert warning did not precede the program body");
        const auto diagnostic =
            std::string_view(screen).substr(2 * 81 + 1, first - (2 * 81 + 1));
        const auto warning = diagnostic.find("WARNING:");
        const auto assertion = diagnostic.find("Assert Failed ");
        Check(warning != std::string_view::npos && assertion > warning &&
                  assertion != std::string_view::npos &&
                  diagnostic.find("WARNING:", warning + 1) ==
                      std::string_view::npos &&
                  diagnostic.find("Assert Failed ", assertion + 1) ==
                      std::string_view::npos &&
                  diagnostic.find("ERROR:") == std::string_view::npos,
              "Reference failed assertion did not produce exactly one warning");
      } else if (std::string_view(probe.name) == "kernel-misc" &&
                 first > terminal_origin) {
        const auto warning = std::string_view(screen).substr(
            terminal_origin, first - terminal_origin);
        Check(first == terminal_origin + 2 * 81 &&
                  warning.find("WARNING: Using 64-bit reg var.") !=
                      warning.npos &&
                  warning.find("'count' in 'KernelMiscProbe'") !=
                      warning.npos &&
                  warning.find("ERROR:") == warning.npos,
              "Unexpected diagnostic in KernelMiscProbe");
      } else if (!probe.allow_prefix)
        Check(
            first / 81 == 2 && first % 81 == 1,
            "Reference text probe did not begin at the cleared window origin");
      else
        Check(first % 81 == 1,"Reference probe result did not begin at a line");
      const auto finish = screen.find(probe.finish, first);
      Check(finish != std::string::npos,
            "Missing last reference text probe line");
      auto terminal_line = [&](size_t row) {
        auto line = std::string_view(screen).substr(row * 81 + first % 81,
                                                    80 - first % 81);
        const auto end = line.find_last_not_of(' ');
        return line.substr(0, end == std::string_view::npos ? 0 : end + 1);
      };
      std::string output;
      for (size_t row = first / 81; row <= finish / 81; row++) {
        output.append(terminal_line(row));
        output += '\n';
      }
      const auto prompt_pos = screen.find(prompt, finish);
      Check(prompt_pos != std::string::npos && prompt_pos % 81 == first % 81 &&
                terminal_line(prompt_pos / 81) == prompt,
            "Reference probe did not return to an empty command prompt");
      bool timed = false;
      const bool answer = !reference || probe.reference_file || help_idx ||
                          debugger_probe || snd_wave ||
                          std::string_view(probe.name) == "startup-exec";
      const std::regex timing(answer ? R"([0-9]+\.[0-9]{6}s ans=0x00000000=0)"
                                     : R"([0-9]+\.[0-9]{6}s)");
      for (size_t row = finish / 81 + 1; row < prompt_pos / 81; row++) {
        const auto line = terminal_line(row);
        if (line.empty())
          continue;
        Check(!timed && std::regex_match(line.begin(), line.end(), timing),
              "Unexpected reference output after the text probe");
        timed = true;
      }
      std::ofstream file(dir / (std::string(probe.name) + "-reference.txt"));
      file << output;
      file.close();
      Check(bool(file), "Could not record reference text probe output");
      std::cout << output;
      if (output != probe.expected)
        failures +=
            std::string("Reference output differs: ") + probe.source + "\n";
      if (raw_vga && output == probe.expected) {
        cmd("RawVGAPicture;0;");
        // Match the five cells from the pinned standard 8x8 font.
        constexpr uint64_t glyphs[]{
            0, 0x006666667E66663C, 0x003E66663E66663E, 0x003C66060606663C, 0};
        bool pictured = false;
        for (unsigned attempt = 0; attempt < 20 && !pictured; ++attempt) {
          snapshot("raw-vga-display");
          const auto rgb = ReadVGA(dir / "raw-vga-display.ppm");
          pictured = true;
          for (unsigned y = 0; y < 8 && pictured; ++y)
            for (unsigned x = 0; x < 40 && pictured; ++x) {
              const auto expected = (glyphs[x / 8] >> (y * 8 + x % 8)) & 1 ? 255 : 0;
              const auto offset = ((88 + y) * 640 + 56 + x) * 3;
              pictured = rgb[offset] == expected &&
                         rgb[offset + 1] == expected &&
                         rgb[offset + 2] == expected;
            }
          if (!pictured)
            std::this_thread::sleep_for(75ms);
        }
        Check(pictured, "Raw VGA glyphs did not match the 40 by 8 screenshot crop");
        std::cout << "Raw VGA screenshot matched all 320 pixels\n";
        wait([&](const Cells &cells) {
          const auto restored = visible(cells);
          const auto call = restored.find("RawVGAPicture;0;");
          if (call == std::string::npos)
            return false;
          const auto next = restored.find(prompt, call);
          return next != std::string::npos &&
                 restored.find_first_not_of(' ', next + prompt.size()) ==
                     (next / 81 + 1) * 81 - 1;
        }, "Raw VGA output did not return to the DolDoc prompt");
      }
      if (help_idx && output == probe.expected)
        std::cout << (reference ? "Generated help editor returned to the prompt\n"
                                : "Generated help editor and popup returned to the prompt\n");
      if (god_doodle && output == probe.expected) {
        vm.ResetDeadline(150s);
        cmd(R"hc("GDDC %X %X %X\n",&god.doodle_dc,&god.doodle_ch,&god.doodle_done;)hc");
        const auto state = addresses("GDDC ", {8, 8, 1});
        cmd(R"hc("GDDM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)hc");
        const auto mouse = addresses("GDDM ", {16, 1, 1});
        key("shift-f6");
        wait_text("can puppet you.");
        const auto intro = visible(wait_text("OKAY"));
        snapshot("god-doodle-intro");
        click_cell(intro.rfind("OKAY"), mouse);
        wait([&](const Cells &) {
          return ReadPhysical<1>(vm, state[0])[0] != 0;
        }, "Shift-F6 did not start the doodle");
        wait([&](const Cells &) {
          snapshot("god-doodle-canvas");
          const auto rgb = ReadVGA(dir / "god-doodle-canvas.ppm");
          for (size_t y = 231; y < 248; y++)
            for (size_t x = 220; x < 421; x++) {
              const auto p = (y * 640 + x) * 3;
              if (rgb[p + 1] > rgb[p] + 64 && rgb[p + 1] > rgb[p + 2] + 64)
                return true;
            }
          return false;
        }, "Doodle canvas did not draw the green keyboard instructions", 100);
        auto expect_key = [&](const char *name, uint64_t ch) {
          key(name);
          const std::string failure = "Doodle did not receive " + std::string(name);
          uint64_t observed = 0;
          try {
            wait([&](const Cells &) {
              observed = ReadPhysical<1>(vm, state[1])[0];
              return observed == ch;
            }, failure.c_str());
          } catch (const std::runtime_error &error) {
            throw std::runtime_error("Doodle key was " + std::to_string(observed) +
                                     "\n" + error.what());
          }
        };
        expect_key("ret", '\n');
        expect_key("1", '1');
        expect_key("spc", ' ');
        key("shift-esc");
        wait([&](const Cells &cells) {
          return visible(cells).find(prompt) != std::string::npos &&
                 ReadPhysical<1>(vm, state[0])[0] == 0 &&
                 ReadPhysical<1>(vm, state[1])[0] == CH_SHIFT_ESC &&
                 ReadPhysical<1>(vm, state[2], 'b')[0] == 0;
        }, "Doodle cancellation did not restore the prompt", 600);
        std::cout << "Shift-F6 accepted clear, smoothing, and drawing keys, then cancelled\n";
      }
      if (god_bible && output == probe.expected) {
        vm.ResetDeadline(150s);
        cmd("DocClear(,1);");
        key("ctrl-alt-b");
        wait([&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find("Genesis") != std::string::npos;
        }, "Ctrl-Alt-B did not open the Bible book trees", 3000);
        snapshot("bible-viewer");
        key("shift-esc");
        wait([&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find(prompt) != std::string::npos &&
                 screen.find("Genesis") == std::string::npos;
        }, "Bible viewer did not return to the prompt", 600);
        std::cout << "Ctrl-Alt-B opened the Bible viewer and returned to the prompt\n";
      }
      if (std::string_view(probe.name) == "dictionary" && output == probe.expected) {
        cmd("AutoComplete(1);");
        dictionary_keys();
        std::cout << "Dictionary keyboard actions passed\n";
        pane_links();
      }
      if (std::string_view(probe.name) == "doc-pagination" && output == probe.expected) {
        cmd("DocPageKeyOpen;");
        wait_text("PageStartPageEnd");
        key("ctrl-ret");
        wait([&](const Cells &cells) {
          const auto text = visible(cells);
          const auto start = text.find("PageStart");
          const auto end = text.find("PageEnd");
          return start != std::string::npos && end != std::string::npos &&
                 end / 81 == start / 81 + 6;
        }, "Ctrl+Enter did not move the suffix to the next page");
        snapshot("page-break");
        key("esc");
        wait_text("Page edit 1");
      }
      if (std::string_view(probe.name) == "doc-window-keys" && output == probe.expected) {
        cmd("DocWindowKeyAddrs;");
        const auto [flags, put, display] = addresses("WINKEYPTR ", {4, 8, 8});
        const auto border_hidden = [&] {
          return bool(ReadPhysical<1>(vm, flags, 'w')[0] & DISPLAYF_NO_BORDER);
        };
        cmd("DocWindowKeyOpen;");
        wait_text("Window key document");
        const auto editor = ReadPhysical<1>(vm, display)[0];
        Check(editor && ReadPhysical<1>(vm, put)[0] == editor,
              "Editor did not own the current document");
        const auto hidden = border_hidden();
        key("ctrl-b");
        wait([&](const Cells &) { return border_hidden() != hidden; },
             "Ctrl+B did not toggle the editor border");
        snapshot("editor-border-toggled");
        key("ctrl-b");
        wait([&](const Cells &) { return border_hidden() == hidden; },
             "Second Ctrl+B did not restore the editor border");
        key("ctrl-d");
        wait_text("File Manager");
        const auto manager = ReadPhysical<1>(vm, display)[0];
        Check(manager && manager != editor && ReadPhysical<1>(vm, put)[0] == manager,
              "Ctrl+D did not switch the editor to the file manager");
        snapshot("editor-file-manager");
        key("esc");
        wait([&](const Cells &cells) {
          return visible(cells).find("Window key document") != std::string::npos &&
                 ReadPhysical<1>(vm, display)[0] == editor &&
                 ReadPhysical<1>(vm, put)[0] == editor;
        }, "Escape did not restore the editor document");
        key("end");
        key("z");
        wait_text("Window key documentz");
        key("esc");
        wait_text("Window edit 1");
      }
    }
    if (!failures.empty())
      throw std::runtime_error(failures);
    if (std::string_view(text_probes.front().name) == "popup-menus") {
      cmd(R"(ExeFile("::/Demo/DolDoc/MenuBttn.HC");0;)");
      wait_text("Menu Demo");
      key("tab");
      key("spc");
      wait_text("100 Hz");
      snapshot("menu-button-demo");
      key("tab");
      key("spc");
      wait([&](const Cells &cells) {
        auto screen = visible(cells);
        return screen.find("100 Hz") == std::string::npos &&
               screen.find("Menu Demo") != std::string::npos;
      }, "MenuBttn.HC did not return from the frequency popup");
      key("end");
      key("spc");
      wait_text("T:/Home>");
      std::cout << "MenuBttn.HC opened the frequency menu and returned to the prompt\n";
      cmd(R"("FNM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
      const auto mouse = addresses("FNM ", {16, 1, 1});
      cmd("CBlkDev *fbd=NULL;");
      cmd("if(Let2Drv('B',0)==0)fbd=BlkDevNextFreeSlot('B',BDT_RAM);");
      cmd("if(fbd){fbd->max_blk=4095;BlkDevAdd(fbd,,0,1);}0;");
      cmd(R"hc(if(FileWrite("B:/F.TXT","foo foo\n",8))"FM %d\n",1;)hc");
      wait_text("FM 1");
      wait_text(prompt);
      cmd(R"hc(Find("foo","B:/F.TXT",,"bar");0;)hc");
      auto find_menu = visible(wait_text("ABORT FILE"));
      auto replace = find_menu.find("REPLACE");
      Check(replace != std::string::npos, "Missing Find REPLACE button");
      snapshot("find-replace-menu");
      click_cell(replace, mouse);
      click_cell(visible(wait_text("SKIP FILE")).find("SKIP FILE"), mouse);
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        return screen.find("ABORT FILE") == std::string::npos &&
               screen.find(prompt) != std::string::npos;
      }, "Find SKIP FILE did not return to the prompt");
      cmd(R"hc(Find("foo","B:/F.TXT",,"baz");0;)hc");
      wait_text("ABORT ALL");
      key("shift-esc");
      wait([&](const Cells &cells) {
        const auto screen = visible(cells);
        return screen.find("ABORT ALL") == std::string::npos &&
               screen.find(prompt) != std::string::npos;
      }, "Find did not return to the prompt after cancellation");
      cmd(R"hc(U8 *find_result=FileRead("B:/F.TXT");)hc");
      cmd(R"hc("Find menu %d\n",StrCmp(find_result,"bar foo\n")==0;)hc");
      wait_text("Find menu 1");
      cmd("Free(find_result);");
      std::cout << "Find replaced one match, saved on SKIP FILE and canceled by key\n";
    }
    if (std::string_view(text_probes.front().name) == "ins-reg") {
      cmd("InsReg;0;");
      wait_text("Install Registration");
      wait_text("Host OS:");
      wait_text("Host VM:");
      wait_text("Your Initials:");
      wait_text("This Machine Num (Choose Any):");
      snapshot("ins-reg-form");
      key("spc");
      wait_text("Windows");
      key("down");
      key("down");
      key("esc");
      wait_text("[Linux]");
      key("tab");
      key("spc");
      wait_text("VirtualBox");
      key("down");
      key("down");
      key("down");
      key("esc");
      wait_text("[QEMU]");
      key("tab");
      type("ABC");
      key("tab");
      type("4");
      wait_text("This Machine Num (Choose Any):4");
      snapshot("ins-reg-filled");
      key("esc");
      wait_text("InsReg:ABC:4");
      cmd(R"("Reg fields %d %d\n",ins_reg.host_os,ins_reg.host_vm;0;)");
      wait_text("Reg fields 2 3");
      snapshot("ins-reg-saved");
      std::cout << "Install registration saved Linux, QEMU, ABC and 4\n";
    }
    return;
  }
  RunGames();
}
