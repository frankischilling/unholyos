#pragma once

static void VerifyWindowGrabUnwind(CCharacterGraphicsTest &t,
                                   const std::array<uint64_t,3> &mouse)
{
  auto &vm=t.vm;
  t.cmd("WinToTop;0;");
  if (t.reference)
    t.upload("Linux/Fixtures/WindowGrabUnwindProbe.HC",true);
  else
    t.cmd(R"(ExeFile2("::/WindowGrabUnwindProbe.HC");0;)");
  t.cmd("GrabUnwindAddresses;0;");
  const auto fields=t.addresses("GUA ",{8,32,8});
  const auto grab=t.addresses("GUB ",{1,1,8});
  t.cmd("GrabUnwindStart;0;");
  uint64_t task=0;
  t.wait([&](const auto &) {
    task=ReadPhysical<1>(vm,fields[0])[0];
    return t.in_memory(task,sizeof(CTask));
  },"The grab scroll exception window did not start");
  const auto scroll=[&] {
    return ReadPhysical<1>(vm,task+offsetof(CTask,scroll_x))[0];
  };
  const auto wait_grab=[&](bool open,bool closed,const char *failure) {
    t.wait([&](const auto &) {
      return ReadPhysical<1>(vm,grab[0],'b')[0]==open &&
             ReadPhysical<1>(vm,grab[1],'b')[0]==closed;
    },failure);
  };
  t.move_pointer(100,88,mouse,0);
  KeyboardKey(vm,"ctrl",true);
  wait_grab(true,false,"Ctrl did not arm grab scrolling");
  t.pointer_button(true,mouse);
  wait_grab(true,true,"Ctrl-left did not close the grab");
  t.move_pointer(164,88,mouse,0);

  std::array<uint64_t,4> aborted{};
  t.wait([&](const auto &) {
    aborted=ReadPhysical<4>(vm,fields[1]);
    return aborted[0]==1;
  },"The final screen callback did not throw during the grab");
  t.wait([&](const auto &) {
    return ReadPhysical<1>(vm,fields[2])[0]>=aborted[2]+4;
  },"The window manager did not resume after the grab exception");
  Check(ReadPhysical<1>(vm,grab[2])[0]-aborted[3]>=650,
        "The grab exception skipped the window manager's recovery beep");
  wait_grab(true,true,"The held grab did not rearm after the exception");
  Check(scroll()==aborted[1],"The grab overwrote the scroll origin after recovery");

  t.move_pointer(188,88,mouse,0);
  t.wait([&](const auto &) {return scroll()==aborted[1]+24;},
         "The rearmed grab did not use the new scroll origin");
  t.pointer_button(false,mouse);
  KeyboardKey(vm,"ctrl",false);
  wait_grab(false,false,"The recovered grab did not release");
  std::cout << "The held grab restarted from the new scroll origin after the exception\n";
}
