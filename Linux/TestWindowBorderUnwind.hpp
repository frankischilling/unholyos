#pragma once

static void VerifyWindowBorderUnwind(CCharacterGraphicsTest &t,
                                      const std::array<uint64_t,3> &mouse)
{
  auto &vm=t.vm;
  t.cmd("WinToTop;0;");
  if (t.reference)
    t.upload("Linux/Fixtures/WindowBorderUnwindProbe.HC",true);
  else
    t.cmd(R"(ExeFile2("::/WindowBorderUnwindProbe.HC");0;)");
  t.cmd("BorderUnwindAddresses;0;");
  const auto fields=t.addresses("WBU ",{8,32,8});
  t.cmd("BorderUnwindStart;0;");
  uint64_t task=0;
  t.wait([&](const auto &) {
    task=ReadPhysical<1>(vm,fields[0])[0];
    return t.in_memory(task,sizeof(CTask));
  },"The border drag window did not start");
  const auto live_left=[&] {
    return ReadPhysical<1>(vm,task+offsetof(CTask,win_left))[0];
  };
  const auto wait_updates=[&](uint64_t target) {
    t.wait([&](const auto &) {
      return ReadPhysical<1>(vm,fields[2])[0]>=target;
    },"The window manager stopped updating after the border callback");
  };

  t.move_pointer(150,44,mouse);
  t.pointer_button(true,mouse);
  t.move_pointer(182,44,mouse);
  std::array<uint64_t,4> abort{};
  t.wait([&](const auto &) {
    abort=ReadPhysical<4>(vm,fields[1]);
    return abort[0]==1;
  },"Moving a captured border did not throw");
  wait_updates(abort[1]+2);

  t.move_pointer(238,44,mouse);
  wait_updates(ReadPhysical<1>(vm,fields[2])[0]+4);
  Check(live_left()==abort[2],"The aborted border drag continued while the button was held");
  t.pointer_button(false,mouse);

  const int64_t x=(abort[2]+12)*8+3,y=(abort[3]-1)*8+3;
  t.move_pointer(x,y,mouse);
  t.pointer_button(true,mouse);
  t.move_pointer(x+24,y,mouse);
  t.wait([&](const auto &) {return live_left()>abort[2];},
         "The window did not accept a new drag after the exception");
  t.pointer_button(false,mouse);
  std::cout << "The border drag stopped on throw and a fresh press started a new drag\n";
}
