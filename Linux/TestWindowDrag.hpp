#pragma once

#include <bit>
#include "TestWinZBuf.hpp"
#include "TestWindowGrab.hpp"

static int TestWindowDrag(const char *qemu, const fs::path &iso,
                          const fs::path &dir, std::string_view mode)
{
  try {
    const bool reference = mode.ends_with("-reference");
    const bool depth_demo = mode.starts_with("--window-zbuf");
    if (depth_demo && !reference)
      VerifyHostModuleMedia(iso,"Demo/Graphics/WinZBuf.HC","WinZBuf.HC","Demo/Graphics");
    fs::create_directories(dir);
    CMonitor vm(qemu, iso, dir, "pc", "512", false, {}, false, reference);
    vm.Connect();
    auto boot = reference ? std::string{} : vm.Boot(dir / "serial.log");
    CCharacterGraphicsTest t{.vm = vm,
                             .dir = dir,
                             .boot = boot,
                             .reference = reference,
                             .tic = false,
                             .breaks = false,
                             .screen_capture = false,
                             .spline = false,
                             .flood_fill = false,
                             .blot = false,
                             .sprite_flood = false,
                             .music_demo = false,
                             .text_probes = {},
                             .module_files = {},
                             .memory_limit = 0x20000000,
                             .startup_output = {},
                             .stock = CStockStartup::None,
                             .desktop = CDesktopTest::None};
    if (reference)
      t.WaitDesktop("T:/Home>");
    else {
      const auto symbols = ReadBootSymbols(vm);
      t.base = ReadPhysical<1>(vm, symbols.exports.at("gr") +
                                       offsetof(CGrGlbls, text_base))[0];
      Check(t.in_memory(t.base, sizeof(CCharacterGraphicsTest::Cells)),
            "Invalid text buffer");
      t.wait_text("T:/Home>");
    }
    vm.ResetDeadline(150s);
    const bool grab_scroll = mode.starts_with("--window-grab");
    if (!grab_scroll)
      t.cmd("WinMax;AutoComplete(0);");
    t.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
    const auto mouse = t.addresses("MOUSE ", {16, 1, 1});
    if (grab_scroll) {
      VerifyWindowGrab(t, mouse);
      vm.Quit();
      return 0;
    }
    if (depth_demo) {
      VerifyWinZBuf(t,mouse);
      vm.Quit();
      return 0;
    }
    t.cmd(R"("FRAME %X %X %X\n",&winmgr.updates,&winmgr.fps,&Fs->win_left;)");
    const auto fields = t.addresses("FRAME ");
    t.cmd("WinBorder(ON);WinHorz(1,38);WinVert(5,56);WinToTop;0;");
    t.wait(
        [&](const CCharacterGraphicsTest::Cells &) {
          return ReadPhysical<1>(vm, fields[2])[0] == 1;
        },
        "Terminal did not move into position");
    if (mode.starts_with("--window-hex")) {
      t.cmd("U8 *hex_drag_data=CAlloc(0x8000);DocD(hex_drag_data,0x8000);0;");
      t.wait_text("00007FF0 00");
    }
    t.move_pointer(164, 36, mouse, 2);
    auto sample = [&](const char *label, bool move, unsigned steps) {
      std::vector<double> fps;
      int64_t left_min = INT64_MAX, left_max = INT64_MIN;
      const auto first = ReadPhysical<1>(vm, fields[0])[0];
      const auto start = Clock::now();
      for (unsigned i = 0; i < steps; i++) {
        if (move) {
          const int direction = i % 96 < 48 ? 1 : -1;
          MouseMove(vm, 12 * direction, 8 * direction);
        }
        if (!(i % 8)) {
          fps.push_back(
              std::bit_cast<double>(ReadPhysical<1>(vm, fields[1])[0]));
          const int64_t left = ReadPhysical<1>(vm, fields[2])[0];
          left_min = std::min(left_min, left);
          left_max = std::max(left_max, left);
        }
        std::this_thread::sleep_until(start + (i + 1) * 8ms);
      }
      const auto frames = ReadPhysical<1>(vm, fields[0])[0] - first;
      const auto seconds =
          std::chrono::duration<double>(Clock::now() - start).count();
      std::sort(fps.begin(), fps.end());
      std::cout << label << "  " << frames << " frames in " << seconds << " s, "
                << frames / seconds << " updates/s, sampled guest FPS p10 "
                << fps[fps.size() / 10] << " median " << fps[fps.size() / 2]
                << ", window left " << left_min << ".." << left_max << '\n';
      return left_max - left_min;
    };
    sample("Idle", false, 480);
    sample("Pointer", true, 480);
    t.move_pointer(164, 36, mouse, 2);
    t.pointer_button(true, mouse);
    const auto moved = sample("Drag", true, 960);
    t.pointer_button(false, mouse);
    Check(moved >= 4, "Title bar drag did not move the terminal");
    sample("Released", false, 480);
    vm.Quit();
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
