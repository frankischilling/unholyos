#pragma once

static void VerifyDocReleaseUnwind(CCharacterGraphicsTest &t,
                                   const std::array<uint64_t,3> &mouse)
{
  auto &vm=t.vm;
  t.cmd("WinToTop;0;");
  if (t.reference)
    t.upload("Linux/Fixtures/DocReleaseUnwindProbe.HC",true);
  else
    t.cmd(R"(ExeFile2("::/DocReleaseUnwindProbe.HC");0;)");
  t.cmd("ReleaseUnwindAddresses;0;");
  const auto fields=t.addresses("DRU ",{8,24,16});
  const auto timing=t.addresses("DRT ");
  t.cmd("ReleaseUnwindStart;0;");
  t.wait([&](const auto &) {
    return t.in_memory(ReadPhysical<1>(vm,fields[0])[0],sizeof(CTask));
  },"The document release exception window did not start");

  const auto keys=[&] {return ReadPhysical<2>(vm,fields[2]);};
  for (bool right : {false,true}) {
    t.move_pointer(44,52,mouse,0);
    const auto original=keys();
    t.key(right ? "r" : "l");
    t.wait([&](const auto &) {
      return ReadPhysical<1>(vm,fields[1])[0]==1+uint64_t(right);
    },"The document release exception did not arm");
    t.pointer_button(true,mouse,right);
    t.wait([&](const auto &) {
      return ReadPhysical<1>(vm,fields[1]+8)[0]==1 &&
             ReadPhysical<1>(vm,timing[right])[0]!=0;
    },"The armed press did not have a pending click");
    t.pointer_button(false,mouse,right);
    uint64_t thrown_at=0;
    t.wait([&](const auto &) {
      const auto state=ReadPhysical<3>(vm,fields[1]);
      thrown_at=state[2];
      return !state[0] && thrown_at;
    },"No derived-value callback threw during the document release");
    t.wait([&](const auto &) {
      return !ReadPhysical<1>(vm,timing[right])[0] &&
             ReadPhysical<1>(vm,timing[2])[0]>=thrown_at+4;
    },"The window manager did not finish processing the aborted release");
    Check(keys()==original,right ? "The aborted right release posted Enter"
                                 : "The aborted left release posted Space");

    auto expected=original;
    ++expected[right];
    t.click_pixel(44,52,mouse,right);
    t.wait([&](const auto &) {return keys()==expected;},
           "A fresh click did not reach the document after the exception");
  }
  std::cout << "Failed left and right document releases stayed canceled and fresh clicks worked\n";
}
