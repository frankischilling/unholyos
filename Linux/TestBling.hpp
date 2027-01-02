#pragma once

static void VerifyBling(CCharacterGraphicsTest &test,bool include)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"("BL MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&Fs->last_ctrl;)");
  const auto mouse = test.addresses("BL MOUSE ", {16, 1, 8});
  const auto previous = ReadPhysical<1>(vm, mouse[2])[0];
  test.enter_setup(R"("BL DC %X %X %X\n",gr.dc->body,Fs,&winmgr.updates;)");
  const auto [body, task, updates] =
      test.addresses("BL DC ", {640 * 480, sizeof(CTask), 8});
  const auto settings =
      ReadPhysical<1>(vm, task + offsetof(CTask, next_settings))[0];
  test.enter_setup("Seed(12345);");
  if (test.reference)
    test.upload(fs::absolute("Home/Supplemental/Sup1Graphics/Bling.HC"), true);
  else if (include)
    test.cmd(R"(#include "::/TempleOS/Demo/Graphics/Bling";)");
  else
    test.cmd(R"(ExeFile("T:/Home/Supplemental/Sup1Graphics/Bling.HC.Z");)");
  uint64_t control = 0;
  test.wait(
      [&](const auto &) {
        control = ReadPhysical<1>(vm, mouse[2])[0];
        return control != previous && test.in_memory(control, sizeof(CCtrl));
      },
      "Bling settings control missing", 600);
  const auto state = ReadPhysical<1>(vm, control + offsetof(CCtrl, state))[0];
  Check(test.in_memory(state, 24), "Invalid Bling state");
  std::array<uint64_t, 4> bounds{};
  test.wait(
      [&](const auto &) {
        bounds = ReadPhysical<4>(vm, control + offsetof(CCtrl, scrn_left));
        return bounds == std::array<uint64_t, 4>{573, 640, 388, 480};
      },
      "Bling control bounds missing");
  auto panel = [&](uint64_t count, uint64_t amplitude, uint64_t scale) {
    test.wait(
        [&](const auto &) {
          return ReadPhysical<3>(vm, state) ==
                 std::array<uint64_t, 3>{count, amplitude, scale};
        },
        "Wrong Bling settings");
  };
  auto snap = [&](const char *name, uint64_t expected) {
    uint64_t hash = 0;
    const auto mismatch = std::string("Bling bitmap differs from TempleOS after ") + name;
    test.wait(
        [&](const auto &) {
          const auto buf = FileRead(CaptureGuestFile(
              vm, test.dir / (std::string(name) + ".raw"), body, 640 * 480));
          hash = 0;
          for (auto c : buf)
            hash = hash * 31 + c;
          return hash == expected;
        },
        mismatch.c_str(), 200);
    test.snapshot(name);
    std::cout << name << " " << std::hex << hash << std::dec << " "
              << ReadPhysical<1>(vm, updates)[0] << std::endl;
  };
  panel(30, 30, 30);
  snap("bling", 0x95FD48209CA8DBB3);
  const auto x = bounds[0], y = bounds[2];
  test.move_pointer(x + 16, y + 60, mouse, 0);
  test.pointer_button(true, mouse);
  panel(15, 30, 30);
  test.move_pointer(x + 16, y - 4, mouse, 0);
  panel(59, 30, 30);
  test.move_pointer(x + 16, y + 60, mouse, 0);
  panel(15, 30, 30);
  test.move_pointer(x + 32, y + 51, mouse, 0);
  panel(15, 24, 30);
  test.move_pointer(x + 48, y + 33, mouse, 0);
  panel(15, 24, 42);
  test.pointer_button(false, mouse);
  snap("drag", 0x3AF9B47215312C10);
  test.key("spc");
  snap("space", 0xF89D3388A647AB04);
  test.key("esc");
  test.wait(
      [&](const auto &) {
        return ReadPhysical<1>(vm, mouse[2])[0] == previous &&
               ReadPhysical<1>(vm, task + offsetof(CTask, next_settings))[0] ==
                   settings;
      },
      "Bling did not restore controls and settings", 400);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
