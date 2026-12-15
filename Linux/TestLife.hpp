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
    test.enter_setup("CBlkDev *ld=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.enter_setup(R"(ld->max_blk=511;"Life RAM %d\n",BlkDevAdd(ld,,0,1);)");
    test.wait_text("Life RAM 1");
    test.enter_setup(R"("LC %d\n",Cmp("::/Demo/Graphics/Life.HC",,"B:/Life.BIN");)");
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

  const auto start=Clock::now();
  const auto first=ReadPhysical<1>(vm,updates)[0];
  std::this_thread::sleep_for(2s);
  const double seconds=std::chrono::duration<double>(Clock::now()-start).count();
  const auto frames=ReadPhysical<1>(vm,updates)[0]-first;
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
  test.move_pointer(120,120,mouse);
  test.pointer_button(true,mouse);
  test.move_pointer(188,120,mouse);
  std::vector<size_t> stroke;
  test.wait([&](const auto &) {
    stroke=green_pixels("life-stroke");
    return stroke.size()>=35;
  },"Life did not draw a green stroke while dragging",150);
  MouseButton(vm,"left",false);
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
