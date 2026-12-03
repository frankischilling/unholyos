#pragma once

static void VerifyLightTable(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"(I64 lt=HashStr("photon_cnt")&Fs->hash_table->mask;)");
  test.enter_setup(R"(I64 *ltb=Fs->hash_table->body+lt;)");
  test.enter_setup(R"("LT %X %X %X\n",&Fs->draw_it,ltb,&winmgr.updates;)");
  const auto [draw,bucket,updates]=test.addresses("LT ");
  const auto previous=ReadPhysical<1>(vm,draw)[0];
  test.enter_setup(test.reference ? R"(Seed(1);ExeFile("LightTable.HC.Z");)" :
                                    R"(Seed(1);ExeFile("LightTable.HC");)");
  test.wait_text("How much memory for the high resolution");
  test.key("ret");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]!=previous;},
            "LightTable did not install its draw callback");

  uint64_t photons=0;
  auto entry=ReadPhysical<1>(vm,bucket)[0];
  for (unsigned i=0;i<64 && test.in_memory(entry,sizeof(CHashGlblVar));i++) {
    const auto words=ReadPhysical<3>(vm,entry);
    if ((words[2]&HTT_GLBL_VAR) && test.in_memory(words[1],16) &&
        ReadGuestName(vm,words[1])=="photon_cnt") {
      photons=ReadPhysical<1>(vm,entry+offsetof(CHashGlblVar,data_addr))[0];
      break;
    }
    entry=words[0];
  }
  Check(test.in_memory(photons,8) && ReadPhysical<1>(vm,photons)[0]==0,
        "LightTable did not start with an empty photon queue");
  test.key("r");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,photons)[0]==256;
  },"LightTable did not create the random burst");
  const auto frame=ReadPhysical<1>(vm,updates)[0];
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,updates)[0]>=frame+2;},
            "LightTable's window did not update after the burst");
  const auto rgb=CaptureDemoVGA(test,"light-table-burst");
  const auto &ray=vga_colors[LTRED];
  size_t visible=0;
  for (size_t offset=32*640*3;offset<rgb.size();offset+=3)
    visible+=std::equal(ray.begin(),ray.end(),rgb.begin()+offset);
  Check(visible>=256,"LightTable's rays did not render in VGA memory");
  test.key("ret");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,photons)[0]==0;},
            "LightTable did not clear its photon queue on restart");
  test.key("esc");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]==previous;},
            "LightTable did not restore its draw callback");
  test.enter_setup(R"("LightTable result %d\n",6*7;)");
  test.wait_text("LightTable result 42");
  std::cout << "LightTable drew 256 photons, restarted and returned to the prompt\n";
}
