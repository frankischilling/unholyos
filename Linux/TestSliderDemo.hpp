#pragma once

static void VerifySliderDemo(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"("SLD %X %X %X\n",&ms.pos.x,&ms.lb,&Fs->last_ctrl;)");
  const auto mouse = test.addresses("SLD ", {16, 1, 8});
  const auto previous = ReadPhysical<1>(vm, mouse[2])[0];
  test.enter_setup(test.reference
                       ? R"(ExeFile("::/Demo/Graphics/Slider.HC.Z");)"
                       : R"(ExeFile("::/Demo/Graphics/Slider.HC");)");
  test.wait_text("This is to demo ctrls.");
  uint64_t control = 0;
  test.wait(
      [&](const auto &) {
        control = ReadPhysical<1>(vm, mouse[2])[0];
        return control != previous && test.in_memory(control, sizeof(CCtrl));
      },
      "Slider did not join the terminal control list");
  const auto state = ReadPhysical<1>(vm, control + offsetof(CCtrl, state))[0];
  Check(test.in_memory(state, 16), "Slider state is outside guest memory");
  std::array<uint64_t, 4> bounds{};
  test.wait(
      [&](const auto &) {
        bounds = ReadPhysical<4>(vm, control + offsetof(CCtrl, scrn_left));
        return bounds[1] > bounds[0] && bounds[3] > bounds[2];
      },
      "Slider did not derive its screen rectangle");
  const auto x = bounds[0], y = bounds[2];
  Check(x <= 640 - 63 && y >= 8 && y <= 480 - 71,
        "Slider is outside the VGA frame");
  auto wait_pos = [&](uint64_t left, uint64_t right) {
    test.wait(
        [&](const auto &) {
          return ReadPhysical<2>(vm, state) ==
                 std::array<uint64_t, 2>{left, right};
        },
        "Slider returned an unexpected position");
  };

  test.move_pointer(x + 20, y + 31, mouse, 0);
  test.pointer_button(true, mouse);
  wait_pos(18, 0);
  test.move_pointer(x + 20, y - 5, mouse, 0);
  wait_pos(29, 0);
  test.pointer_button(false, mouse);
  test.move_pointer(x + 41, y + 25, mouse, 0);
  test.pointer_button(true, mouse);
  wait_pos(29, 24);
  test.pointer_button(false, mouse);
  test.snapshot("slider");
  test.key("ret");
  test.wait_text("Left: 9  Right: 8");
  test.wait(
      [&](const auto &) {
        return ReadPhysical<1>(vm, mouse[2])[0] == previous;
      },
      "The original demo left its slider in the terminal control list");
  std::cout << "Original slider captured a drag outside its bounds and "
               "returned Left: 9  Right: 8\n";
}
