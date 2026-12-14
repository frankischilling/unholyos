#pragma once

#include "../Adam/AMathODE.UHPP"

static void VerifyMassSpring(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = test.addresses("MOUSE ", {16, 1, 1});
  test.cmd(
      R"("SPRING %X %X %X\n",&Fs->next_ode,&Fs->draw_it,&winmgr.updates;)");
  const auto [head, draw, updates] = test.addresses("SPRING ");
  auto read = [&](uint64_t addr) { return ReadPhysical<1>(test.vm, addr)[0]; };
  const auto old_ode = read(head), old_draw = read(draw);
  test.cmd(R"(ExeFile("::/Demo/Games/MassSpring.HC");)");
  test.wait_text("Springs are 100 pixs long.");
  const auto menu = test.visible(test.wait_text("OKAY"));
  test.click_cell(menu.find("OKAY") + 1, mouse);
  test.wait(
      [&](const auto &) {
        return read(head) != old_ode && read(draw) != old_draw;
      },
      "MassSpring did not install its simulation");
  const auto ode = read(head);
  const auto masses = ode + offsetof(CMathODE, next_mass),
             springs = ode + offsetof(CMathODE, next_spring);
  test.click_pixel(205, 205, mouse);
  test.wait([&](const auto &) { return read(masses) != masses; },
            "First mass is missing");
  const auto a = read(masses);
  test.click_pixel(410, 205, mouse);
  test.wait([&](const auto &) { return read(a) != masses; },
            "Second mass is missing");
  const auto b = read(a);
  auto x = [&](uint64_t mass) {
    return std::bit_cast<double>(read(mass + offsetof(CMass, saved_state)));
  };
  const auto initial = std::abs(x(b) - x(a));
  Check(initial > 190 && initial < 220,
        "Masses were placed at the wrong positions");
  test.move_pointer(205, 205, mouse);
  test.pointer_button(true, mouse, true);
  test.move_pointer(410, 205, mouse);
  test.pointer_button(false, mouse, true);
  test.wait([&](const auto &) { return read(springs) != springs; },
            "Right drag did not join the masses");
  const auto spring = read(springs);
  Check(read(spring + offsetof(CSpring, end1)) == a &&
            read(spring + offsetof(CSpring, end2)) == b &&
            std::bit_cast<double>(read(spring + offsetof(CSpring, rest_len))) ==
                100.0,
        "MassSpring connected the wrong endpoints or rest length");
  test.wait([&](const auto &) { return std::abs(x(b) - x(a)) < initial - 15; },
            "The spring did not pull the masses together");
  const auto image = test.dir / "mass-spring.ppm";
  bool drew = false;
  for (unsigned i = 0; i < 60 && !drew; i++) {
    test.vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                    image.string() + R"("}})");
    const auto rgb = ReadVGA(image);
    unsigned red = 0;
    for (int y = 200; y <= 210; y++)
      for (int x = 180; x <= 435; x++) {
        const auto *p = &rgb[(y * 640 + x) * 3];
        red += p[0] > p[1] && p[0] > p[2];
      }
    drew = red >= 24;
    if (!drew)
      std::this_thread::sleep_for(30ms);
  }
  Check(drew, "The connecting spring did not reach the VGA frame");
  const auto start = Clock::now();
  const auto first = read(updates);
  std::this_thread::sleep_for(3s);
  const auto frames = read(updates) - first;
  const auto seconds =
      std::chrono::duration<double>(Clock::now() - start).count();
  Check(frames > 0, "Window updates stopped while simulating the spring");
  test.key("ret");
  test.wait(
      [&](const auto &) {
        auto current = read(head);
        return current && current != old_ode &&
               read(current + offsetof(CMathODE, next_mass)) ==
                   current + offsetof(CMathODE, next_mass) &&
               read(current + offsetof(CMathODE, next_spring)) ==
                   current + offsetof(CMathODE, next_spring);
      },
      "Restart did not empty the mass and spring queues");
  test.key("esc");
  test.wait(
      [&](const auto &cells) {
        return read(head) == old_ode && read(draw) == old_draw &&
               test.visible(cells).find("T:/Home>") != std::string::npos;
      },
      "MassSpring did not restore the terminal");
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout << "MassSpring joined two masses, drew the spring, restarted and "
               "exited. The simulation recorded "
            << frames << " window updates in " << seconds << " s ("
            << frames / seconds << " updates/s)\n";
}
