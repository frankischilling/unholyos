#pragma once

static void VerifyHanoi(CCharacterGraphicsTest &test)
{
  EnterGraphicsDemo(test);
  if (test.reference)
    test.upload(fs::absolute("Demo/Graphics/Hanoi.HC"),true);
  else
    test.enter_setup(R"(ExeFile("Hanoi.HC");)");
  test.wait_text("Disk:0 from 0 to 1");
  const auto first=CaptureDemoVGA(test,"hanoi-first-move");
  test.wait_text("Disk:1 from 0 to 2");
  const auto later=CaptureDemoVGA(test,"hanoi-second-move");

  unsigned yellow=0,changed=0;
  for (size_t y=260;y<465;y++)
    for (size_t x=90;x<550;x++) {
      const size_t pos=3*(y*640+x);
      if (std::equal(vga_colors[YELLOW].begin(),vga_colors[YELLOW].end(),
                     first.begin()+pos))
        yellow++;
      if (!std::equal(first.begin()+pos,first.begin()+pos+3,later.begin()+pos))
        changed++;
    }
  Check(yellow>=150 && changed>=25,"Hanoi did not draw its poles and move a disk");
  test.key("x");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(R"("Hanoi returned %d\n",6*7;)");
  test.wait_text("Hanoi returned 42");
  std::cout << "Hanoi drew its poles, moved the first two disks and returned after a keypress\n";
}

static void VerifyMouseDemo(CCharacterGraphicsTest &test)
{
  EnterGraphicsDemo(test);
  test.enter_setup(R"("MD %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MD ",{16,1,1});
  test.move_pointer(240,320,mouse);
  const auto before=CaptureDemoVGA(test,"mouse-before");
  if (test.reference) {
    test.upload(fs::absolute("Demo/Graphics/MouseDemo.HC"),false,false);
    test.cmd(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"Mouse returned %d\n",6*7;)");
  } else
    test.cmd(R"(ExeFile("MouseDemo.HC");"Mouse returned %d\n",6*7;)");
  test.wait_text("Press left mouse bttn to exit.");
  test.move_pointer(320,360,mouse);
  const auto [x,y]=ReadPhysical<2>(test.vm,mouse[0]);
  Check(x<640 && y<480,"MouseDemo pointer is outside VGA");
  const auto pos=3*(y*640+x);
  // Mouse samples ms.pos between calls to Refresh. The new position can
  // reach the input queue before the dot reaches the display.
  test.wait([&](const auto &) {
    const auto drawn=CaptureDemoVGA(test,"mouse-plot");
    return !std::equal(before.begin()+pos,before.begin()+pos+3,drawn.begin()+pos);
  },"MouseDemo did not plot at the pointer");
  test.pointer_button(true,mouse);
  test.pointer_button(false,mouse);
  test.wait_text("Mouse returned 42");
  test.wait([&](const auto &) {
    const auto after=CaptureDemoVGA(test,"mouse-cleared");
    return std::equal(before.begin()+pos,before.begin()+pos+3,after.begin()+pos);
  },"MouseDemo did not clear its dot after the click");
  std::cout << "MouseDemo plotted mouse movement, exited on left click and cleared its dot\n";
}
