#pragma once

#include <bit>
#include "TestDocReleaseUnwind.hpp"
#include "TestWinZBuf.hpp"
#include "TestWindowBorderUnwind.hpp"
#include "TestWindowGrab.hpp"
#include "TestWindowGrabUnwind.hpp"
#include "TestWindowPointer.hpp"

static bool IsWindowDragMode(std::string_view mode)
{
  constexpr std::string_view reference="-reference";
  if (mode.ends_with(reference))
    mode.remove_suffix(reference.size());
  return mode=="--window-drag" || mode=="--window-grab" ||
         mode=="--window-zbuf" || mode=="--window-pixel-bounds" ||
         mode=="--window-border-unwind" || mode=="--window-doc-release-unwind" ||
         mode=="--window-grab-unwind" || mode=="--window-pointer" ||
         mode=="--window-hex" || mode=="--webcam-window";
}

static void VerifyWindowPixelBounds(CCharacterGraphicsTest &t,
                                    const std::array<uint64_t,3> &mouse)
{
  auto &vm=t.vm;
  t.cmd("WinToTop;0;");
  if (t.reference)
    t.upload("Linux/Fixtures/WindowPixelBoundsProbe.HC",true);
  else
    t.cmd(R"(ExeFile2("::/WindowPixelBoundsProbe.HC");0;)");
  t.cmd("PixelBoundsAddresses;0;");
  const auto fields=t.addresses("WPB ",{16,8,8});
  auto focus=[&] {return ReadPhysical<1>(vm,fields[2])[0];};
  std::array<uint64_t,2> tasks{};
  t.cmd("PixelBoundsStart;0;");
  t.wait([&](const auto &) {
    tasks=ReadPhysical<2>(vm,fields[0]);
    return tasks[0] && tasks[1] && focus()==tasks[1];
  },"The overlapping window probe did not start");
  const auto edge=ReadPhysical<1>(vm,tasks[1]+offsetof(CTask,pix_right))[0];
  Check(edge==319,"The upper window's derived hook did not extend its pixel bounds");

  t.click_pixel(290,72,mouse);
  uint64_t clicked_task=0;
  t.wait([&](const auto &) {
    clicked_task=ReadPhysical<1>(vm,fields[1])[0];
    return clicked_task!=0;
  },"Neither control received the click");
  Check(clicked_task==tasks[1],
        "The control outside the upper window's text bounds went to the lower window");

  t.key("b");
  t.wait([&](const auto &) {return focus()==tasks[0];},
         "The lower window did not take focus");
  t.click_pixel(309,96,mouse);
  t.wait([&](const auto &) {return focus()==tasks[1];},
         "A document click inside the live pixel bounds did not focus the upper window");
  std::cout << "Control and document clicks reached the window with the extended pixel bounds\n";
}

static void VerifyWebCamWindow(CCharacterGraphicsTest &t,
                               const std::array<uint64_t,3> &mouse)
{
  auto &vm=t.vm;
  t.cmd(R"(CTask *cam=WebCamWindow; "WCAM %X %X %X\n",&cam,&sys_focus_task,Fs;0;)");
  const auto [task_ptr,focus_ptr,terminal]=t.addresses("WCAM ",{8,8,sizeof(CTask)});
  constexpr auto display_flags=offsetof(CTask,display_flags);
  constexpr auto task_signature=offsetof(CTask,task_signature);
  const auto field=[&](uint64_t task,size_t offset,char width='g') {
    return ReadPhysical<1>(vm,task+offset,width)[0];
  };

  uint64_t camera=0;
  const auto opened=[&](bool border) {
    t.wait([&](const auto &) {
      camera=ReadPhysical<1>(vm,task_ptr)[0];
      if (!camera || field(camera,task_signature,'w')!=TASK_SIGNATURE_VAL)
        return false;
      const auto flags=field(camera,display_flags);
      return (flags&DISPLAYF_SHOW) && bool(!(flags&DISPLAYF_NO_BORDER))==border;
    },"The webcam window did not open with the requested border");
    Check(ReadPhysical<1>(vm,focus_ptr)[0]==terminal,
          "The webcam window took keyboard focus from the terminal");
  };
  const auto close=[&] {
    // WinBorder changes the flag before updating the bounds. Wait for
    // the new title bar and aim at the center of the close button.
    uint64_t right=0,top=0;
    t.wait([&](const auto &cells) {
      right=field(camera,offsetof(CTask,win_right));
      top=field(camera,offsetof(CTask,win_top));
      if (right<2 || right>=80 || !top || top>=60)
        return false;
      const auto x=(top-1)*80+right-1;
      return (cells[x-1]&255)=='[' && (cells[x]&255)=='X' && (cells[x+1]&255)==']';
    },"The webcam close button did not appear");
    t.click_pixel(8*(right-1)+4,8*(top-1)+4,mouse);
    t.wait([&](const auto &) {
      return field(camera,task_signature,'w')!=TASK_SIGNATURE_VAL;
    },"Clicking the webcam border X did not close the task");
    Check(ReadPhysical<1>(vm,focus_ptr)[0]==terminal,
          "Closing the webcam window moved keyboard focus");
  };

  opened(true);
  t.cmd(R"(PostMsg(cam,MSG_KEY_DOWN,'q',0);PostMsg(cam,MSG_KEY_DOWN,CH_SHIFT_ESC,0);"KEYS %d\n",2;0;)");
  t.wait_text("KEYS 2");
  t.cmd(R"(Play("4stG");"WORK %d\n",6*7;0;)");
  t.wait_text("WORK 42");
  Check(field(camera,task_signature,'w')==TASK_SIGNATURE_VAL,
        "The webcam window closed during typing or music");
  close();

  t.cmd("cam=WebCamWindow(OFF);0;");
  opened(false);
  t.cmd("WinBorder(ON,cam);0;");
  opened(true);
  close();
  std::cout << "The webcam window left keyboard focus in the terminal and closed from its border\n";
}

static int TestWindowDrag(const char *qemu, const fs::path &iso,
                          const fs::path &dir, std::string_view mode)
{
  try {
    const bool reference = mode.ends_with("-reference");
    const bool depth_demo = mode.starts_with("--window-zbuf");
    const bool pixel_bounds = mode.starts_with("--window-pixel-bounds");
    const bool pointer = mode.starts_with("--window-pointer");
    const bool border_unwind = mode.starts_with("--window-border-unwind");
    const bool doc_release_unwind = mode.starts_with("--window-doc-release-unwind");
    const bool grab_unwind = mode.starts_with("--window-grab-unwind");
    if (depth_demo && !reference)
      VerifyHostModuleMedia(iso,"Demo/Graphics/WinZBuf.HC","WinZBuf.HC","Demo/Graphics");
    if (pixel_bounds && !reference)
      VerifyHostModuleMedia(iso,"Linux/Fixtures/WindowPixelBoundsProbe.HC","WindowPixelBoundsProbe.HC");
    if (pointer && !reference)
      VerifyHostModuleMedia(iso,"Linux/Fixtures/WindowPointerProbe.HC","WindowPointerProbe.HC");
    if (border_unwind && !reference)
      VerifyHostModuleMedia(iso,"Linux/Fixtures/WindowBorderUnwindProbe.HC","WindowBorderUnwindProbe.HC");
    if (doc_release_unwind && !reference)
      VerifyHostModuleMedia(iso,"Linux/Fixtures/DocReleaseUnwindProbe.HC","DocReleaseUnwindProbe.HC");
    if (grab_unwind && !reference)
      VerifyHostModuleMedia(iso,"Linux/Fixtures/WindowGrabUnwindProbe.HC","WindowGrabUnwindProbe.HC");
    fs::create_directories(dir);
    CTerminalBoot guest(qemu,iso,dir,reference?nullptr:std::getenv("FRAME_ACCEL"),reference);
    auto &vm=*guest.monitor;
    // The full distribution can take longer to boot alongside other QEMU tests.
    vm.ResetDeadline(90s);
    auto boot=guest.Boot();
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
      t.base = ReadPhysical<1>(vm, ReadBootExport(vm,"gr") +
                                       offsetof(CGrGlbls, text_base))[0];
      Check(t.in_memory(t.base, sizeof(CCharacterGraphicsTest::Cells)),
            "Invalid text buffer");
      t.wait_text("T:/Home>");
      if (DistroOnce(iso))
        AnswerDistroOnce(t,false,false);
    }
    vm.ResetDeadline(150s);
    const bool grab_scroll = !grab_unwind && mode.starts_with("--window-grab");
    if (!grab_scroll)
      t.cmd("WinMax;AutoComplete(0);");
    t.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
    const auto mouse = t.addresses("MOUSE ", {16, 1, 1});
    if (grab_scroll) {
      VerifyWindowGrab(t, mouse);
      vm.Quit();
      return 0;
    }
    if (mode=="--webcam-window") {
      t.border_input=true;
      VerifyWebCamWindow(t,mouse);
      vm.Quit();
      return 0;
    }
    if (depth_demo) {
      VerifyWinZBuf(t,mouse);
      vm.Quit();
      return 0;
    }
    if (pixel_bounds) {
      VerifyWindowPixelBounds(t,mouse);
      vm.Quit();
      return 0;
    }
    if (pointer) {
      VerifyWindowPointer(t,mouse);
      vm.Quit();
      return 0;
    }
    if (border_unwind) {
      t.border_input=!reference;
      VerifyWindowBorderUnwind(t,mouse);
      vm.Quit();
      return 0;
    }
    if (doc_release_unwind) {
      VerifyDocReleaseUnwind(t,mouse);
      vm.Quit();
      return 0;
    }
    if (grab_unwind) {
      VerifyWindowGrabUnwind(t,mouse);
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
