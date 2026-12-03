#pragma once

static void VerifyPickDemo(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("POINTER %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("POINTER ",{16,1,1});
  test.enter_setup(R"("PICK %X %X %X\n",&Fs->draw_it,&winmgr.updates,Fs;)");
  const auto draw=test.addresses("PICK ")[0];
  const auto previous=ReadPhysical<1>(vm,draw)[0];
  test.enter_setup(test.reference ? R"(Seed(1);ExeFile("Pick.HC.Z");)" :
                                    R"(Seed(1);ExeFile("Pick.HC");)");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]!=previous;},
            "Pick did not install its draw callback");
  test.move_pointer(124,192,mouse);
  test.pointer_button(true,mouse);
  test.move_pointer(184,236,mouse);
  test.pointer_button(false,mouse);
  test.key("esc");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]==previous;},
            "Pick did not restore its draw callback");
  test.enter_setup(R"("Pick %d %d %d\n",cur_apple,cur_dist,x[cur_apple];)");
  test.wait_text("Pick 0 650 184");
  std::cout << "Pick selected and dragged the same seeded sprite as TempleOS\n";
}

static void VerifyPick3D(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("POINTER %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("POINTER ",{16,1,1});
  test.enter_setup(R"(I64 pfb=HashStr("PickFrame")&Fs->hash_table->mask;)");
  test.enter_setup(R"("P3 %X %X %X\n",&Fs->draw_it,Fs->hash_table->body+pfb,Fs;)");
  const auto [draw,bucket,task]=test.addresses("P3 ");
  const auto previous=ReadPhysical<1>(vm,draw)[0];
  auto frame = [&]() -> uint64_t {
    auto entry=ReadPhysical<1>(vm,bucket)[0];
    for (unsigned i=0;i<64 && test.in_memory(entry,sizeof(CHashGeneric));i++) {
      const auto words=ReadPhysical<4>(vm,entry);
      if ((words[2]&HTT_FRAME_PTR) && test.in_memory(words[1],16) &&
          ReadGuestName(vm,words[1])=="PickFrame")
        return words[3];
      entry=words[0];
    }
    return 0;
  };
  test.enter_setup(test.reference ? R"(Seed(1);ExeFile("Pick3D.HC.Z");)" :
                                    R"(Seed(1);ExeFile("Pick3D.HC");)");
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    if (screen.find("Compiler Parse Error")!=std::string::npos)
      throw std::runtime_error("Pick3D did not compile\n"+screen);
    return ReadPhysical<1>(vm,draw)[0]!=previous && frame();
  },"Pick3D did not initialize its frame and draw callback");
  test.wait_text("Move things around.");

  // Pick3D.HC stores four counters and the center after the PObj queue head.
  // The first queued object is a point whose CD3I32 starts at the union.
  constexpr size_t object_size=64, pos_offset=32, center_offset=96;
  auto position = [&](uint64_t pf) -> std::optional<std::array<int32_t,2>> {
    if (!test.in_memory(pf,center_offset+16))
      return {};
    auto point=ReadPhysical<1>(vm,pf)[0];
    if (!test.in_memory(point,object_size) ||
        ReadPhysical<1>(vm,point+16)[0]!=0)
      return {};
    return std::bit_cast<std::array<int32_t,2>>(
        ReadPhysical<1>(vm,point+pos_offset)[0]);
  };
  const auto pf=frame();
  std::array<uint64_t,2> center{};
  test.wait([&](const auto &) {
    center=ReadPhysical<2>(vm,pf+center_offset);
    return center[0] && center[1];
  },"Pick3D did not draw its first frame");
  const auto point=position(pf);
  Check(point.has_value(),"Invalid Pick3D point");
  const auto first=*point;
  const int64_t x=center[0]+first[0]+ReadPhysical<1>(vm,task+offsetof(CTask,pix_left))[0];
  const int64_t y=center[1]+first[1]+ReadPhysical<1>(vm,task+offsetof(CTask,pix_top))[0];
  const int dx=x<320 ? 16 : -16,dy=y<240 ? 12 : -12;
  test.move_pointer(x,y,mouse);
  test.pointer_button(true,mouse);
  test.move_pointer(x+dx,y+dy,mouse);
  test.pointer_button(false,mouse);
  const std::array<int32_t,2> dragged{first[0]+dx,first[1]+dy};
  Check(position(frame())==dragged,"Pick3D did not move the selected point");
  test.snapshot("pick3d-drag");

  test.key("ret");
  test.wait([&](const auto &) {
    auto restarted=position(frame());
    return restarted && *restarted!=dragged;
  },"Pick3D did not replace the point set on restart");
  test.snapshot("pick3d-restarted");
  test.key("esc");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,draw)[0]==previous && !frame();
  },"Pick3D did not restore the callback and remove the frame pointer");
  test.enter_setup(R"("Pick3D result %d\n",6*7;)");
  test.wait_text("Pick3D result 42");
  std::cout << "Pick3D dragged a point, restarted and returned to the prompt\n";
}
