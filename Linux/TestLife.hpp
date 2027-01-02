#pragma once

static void VerifyLife(CCharacterGraphicsTest &test,bool aot)
{
  auto &vm=test.vm;
  vm.ResetDeadline(110s);
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.enter_setup(R"("LM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("LM ",{16,1,1});
  test.enter_setup(R"("LT %X %X %X\n",&Fs->animate_task,&Fs->draw_it,&winmgr.updates;)");
  const auto [animation,draw,updates]=test.addresses("LT ");
  const auto old_animation=ReadPhysical<1>(vm,animation)[0];
  const auto old_draw=ReadPhysical<1>(vm,draw)[0];
  if (aot) {
    test.setup_ram_disk("ld", 'B', 511);
    test.upload_file("Linux/Fixtures/Life.PRJ","B:/Life.PRJ");
    test.enter_setup(R"("LC %d\n",Cmp("B:/Life.PRJ",,"B:/Life.BIN");)");
    test.wait_text("LC 0");
    test.enter_setup(R"(Load("B:/Life.BIN");)");
  } else
    test.enter_setup(test.reference ? R"(ExeFile("::/Demo/Graphics/Life.HC.Z");)"
                                    : R"(ExeFile("::/Demo/Graphics/Life.HC");)");
  uint64_t worker=0,callback=0;
  test.wait([&](const auto &) {
    worker=ReadPhysical<1>(vm,animation)[0];
    callback=ReadPhysical<1>(vm,draw)[0];
    return worker && worker!=old_animation && callback && callback!=old_draw;
  },"Life did not start its animation task and draw callback",350);

  const auto [frames,seconds]=test.sample_updates(updates);
  std::cout<<"Life window updates "<<frames<<" in "<<seconds<<" s\n";

  const auto green_pixels=[&](const char *name) {
    const auto rgb=CaptureDemoVGA(test,name);
    const auto &green=vga_colors[2];
    std::vector<size_t> pixels;
    for (size_t y=100;y<145;y++)
      for (size_t x=104;x<208;x++) {
        const size_t i=y*640+x;
        if (std::equal(green.begin(),green.end(),rgb.begin()+3*i))
          pixels.push_back(i);
      }
    return pixels;
  };
  test.move_pointer(120,120,mouse,0);
  test.pointer_button(true,mouse);
  // AnimateTask can swap buffers while the button is down. Keep drawing
  // across the same row until a frame shows the stroke. Send each segment
  // in one packet and wait for its endpoint before changing direction.
  int64_t target=188;
  MouseMove(vm,2*(target-120),0);
  std::vector<size_t> stroke;
  test.wait([&](const auto &) {
    const auto [x,y]=ReadPhysical<2>(vm,mouse[0]);
    if (int64_t(x)!=target || y!=120)
      return false;
    stroke=green_pixels("life-stroke");
    if (stroke.size()>=35)
      return true;
    target=target==188 ? 120 : 188;
    MouseMove(vm,2*(target-int64_t(x)),0);
    return false;
  },"Life did not draw a green stroke while dragging",150);
  // Life reads only mouse messages during a drag. Let WinQueIPMsgs
  // deliver the release before sending Escape to the outer loop.
  test.pointer_button(false,mouse);
  test.wait([&](const auto &) {
    if (ReadPhysical<1>(vm,mouse[1],'b')[0])
      return false;
    const auto next=green_pixels("life-evolved");
    // The last mouse segment can only add green pixels. The animation can
    // remove them, including when the seed dies out completely.
    return !std::includes(next.begin(),next.end(),stroke.begin(),stroke.end());
  },"Life did not remove any seeded cells after mouse release",200);
  Check(ReadPhysical<1>(vm,animation)[0]==worker &&
        ReadPhysical<1>(vm,draw)[0]==callback,
        "Life stopped while updating the displayed cells");

  test.key("esc");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,animation)[0]==old_animation &&
           ReadPhysical<1>(vm,draw)[0]==old_draw;
  },"Life did not restore its previous task and draw callback",200);
  test.enter_setup(R"("Life returned %d\n",6*7;)");
  test.wait_text("Life returned 42");
  std::cout<<"Life drew, advanced its cells and returned to the HolyC prompt\n";
}
