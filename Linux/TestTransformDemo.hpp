#pragma once

static void VerifyTransformDemo(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"(Cd("T:/Demo/Graphics");)");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(R"("XFORM %X %X %X\n",Fs,&winmgr.updates,&Fs->last_ctrl;)");
  const auto [task,updates,last_ctrl] = test.addresses("XFORM ",{sizeof(CTask),8,8});
  test.enter_setup(R"("XMOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = test.addresses("XMOUSE ",{16,1,1});
  test.enter_setup("Seed(0x12345);MsSet(300,240);");

  const auto draw_it = task+offsetof(CTask,draw_it);
  const auto previous_ctrl = ReadPhysical<1>(vm,last_ctrl)[0];
  const auto previous_draw = ReadPhysical<1>(vm,draw_it)[0];
  test.enter_setup(test.reference ? R"(ExeFile("Transform.HC.Z");)" :
                                    R"(ExeFile("Transform.HC");)");

  uint64_t control = 0;
  test.wait([&](const auto &cells) {
    const auto screen = test.visible(cells);
    if (screen.find("Except:Compiler")!=std::string::npos ||
        screen.find("Compiler Parse Error")!=std::string::npos)
      throw std::runtime_error("Could not compile Transform.HC\n"+screen);
    control = ReadPhysical<1>(vm,last_ctrl)[0];
    return control!=previous_ctrl && ReadPhysical<1>(vm,draw_it)[0]!=previous_draw;
  },"Transform did not install its slider and draw callback",300);
  Check(test.in_memory(control,sizeof(CCtrl)),"Invalid Transform slider");
  const auto state = ReadPhysical<1>(vm,control+offsetof(CCtrl,state))[0];
  Check(test.in_memory(state,48),"Invalid Transform slider state");
  // SliderNew links the control before TransformDemo sets s2 and s3.
  test.wait([&](const auto &) {
    return ReadPhysical<3>(vm,state)==std::array<uint64_t,3>{0,15,15};
  },"Unexpected Transform slider defaults");

  auto wait_frames = [&] {
    const auto first = ReadPhysical<1>(vm,updates)[0];
    test.wait([&](const auto &) {return ReadPhysical<1>(vm,updates)[0]-first>=3;},
              "Transform stopped refreshing while drawing trees");
  };
  auto capture = [&](const char *name) {
    test.snapshot(name);
    return ReadVGA(test.dir/(std::string(name)+".ppm"));
  };
  const auto box = ReadPhysical<4>(vm,control+offsetof(CCtrl,scrn_left));
  auto trees = [&](const Bytes &rgb) {
    size_t count = 0;
    uint64_t positions = 14695981039346656037ULL;
    for (size_t y=20;y<460;y++)
      for (size_t x=8;x<632;x++) {
        if (box[0]<=x && x<=box[1] && box[2]<=y && y<=box[3])
          continue;
        const size_t offset = y*640+x;
        if (std::equal(vga_colors[GREEN].begin(),vga_colors[GREEN].end(),
                       rgb.begin()+offset*3)) {
          count++;
          positions = (positions^offset)*1099511628211ULL;
        }
      }
    return std::pair{count,positions};
  };
  auto check_trees = [&](const char *name,std::pair<size_t,uint64_t> expected,
                         const char *error) {
    // Concurrent workers can paint overlapping trees in a different order.
    test.wait([&](const auto &) {return trees(capture(name))==expected;},
              error,60);
  };
  wait_frames();
  check_trees("transform-initial",{3447,0x95E797E2B910F3DFULL},
              "Initial Transform tree positions differ from TempleOS");

  const auto [x,y] = ReadPhysical<2>(vm,mouse[0]);
  Check(x>=box[0] && x<box[0]+(box[1]-box[0])/3 &&
        y>=box[2]+20 && y<box[2]+49,"Pointer is outside the first Transform slider");
  const auto tilt = box[2]+49-y;
  test.pointer_button(true,mouse);
  test.wait([&](const auto &) {
    const auto values = ReadPhysical<3>(vm,state);
    return values==std::array<uint64_t,3>{tilt,15,15};
  },"Transform tilt slider did not respond");
  test.pointer_button(false,mouse);
  wait_frames();
  check_trees("transform-tilted",{674,0xA8CD198740BCFBF1ULL},
              "Tilted Transform tree positions differ from TempleOS");

  test.key("esc");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,last_ctrl)[0]==previous_ctrl &&
           ReadPhysical<1>(vm,draw_it)[0]==previous_draw;
  },"Transform did not restore its control list and draw callback");
  test.enter_setup(R"("Transform result %d\n",6*7;)");
  test.wait_text("Transform result 42");
  std::cout << "Transform drew the trees, changed tilt and returned to the HolyC prompt\n";
}
