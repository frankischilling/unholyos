#pragma once

static void VerifyLightTable(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("POINTER %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("POINTER ",{16,1,1});
  test.enter_setup(R"(I64 lt=HashStr("photon_cnt")&Fs->hash_table->mask;)");
  test.enter_setup(R"(I64 *ltb=Fs->hash_table->body+lt;)");
  test.enter_setup(R"("LT %X %X %X\n",&Fs->draw_it,ltb,&winmgr.updates;)");
  const auto [draw,bucket,updates]=test.addresses("LT ");
  test.enter_setup(R"(I64 ltf=HashStr("bmp_reflect")&Fs->hash_table->mask;)");
  test.enter_setup(R"("LF %X %X %X\n",Fs->hash_table->body+ltf,Fs,Fs;)");
  const auto mirror_bucket=test.addresses("LF ")[0];
  const auto previous=ReadPhysical<1>(vm,draw)[0];
  test.enter_setup(test.reference ? R"(Seed(1);ExeFile("LightTable.HC.Z");)" :
                                    R"(Seed(1);ExeFile("LightTable.HC");)");
  test.wait_text("How much memory for the high resolution");
  test.key("ret");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]!=previous;},
            "LightTable did not install its draw callback");

  auto global = [&](uint64_t slot, std::string_view name) {
    auto entry=ReadPhysical<1>(vm,slot)[0];
    for (unsigned i=0;i<64 && test.in_memory(entry,sizeof(CHashGlblVar));i++) {
      const auto words=ReadPhysical<3>(vm,entry);
      if ((words[2]&HTT_GLBL_VAR) && test.in_memory(words[1],16) &&
          ReadGuestName(vm,words[1])==name) {
        const auto address=ReadPhysical<1>(
            vm,entry+offsetof(CHashGlblVar,data_addr))[0];
        Check(test.in_memory(address,8),"Invalid LightTable global");
        return address;
      }
      entry=words[0];
    }
    throw std::runtime_error("Missing LightTable global " + std::string(name));
  };
  const auto photons=global(bucket,"photon_cnt");
  const auto mirror=global(mirror_bucket,"bmp_reflect");
  Check(ReadPhysical<1>(vm,photons)[0]==0,
        "LightTable did not start with an empty photon queue");
  test.key("r");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,photons)[0]==256;
  },"LightTable did not create the random burst");
  const auto frame=ReadPhysical<1>(vm,updates)[0];
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,updates)[0]>=frame+2;},
            "LightTable's window did not update after the burst");
  const auto before_sample=ReadPhysical<1>(vm,updates)[0];
  const auto started=std::chrono::steady_clock::now();
  std::this_thread::sleep_for(std::chrono::seconds(2));
  const auto sampled=ReadPhysical<1>(vm,updates)[0]-before_sample;
  const std::chrono::duration<double> duration=std::chrono::steady_clock::now()-started;
  std::cout << "LightTable seeded burst " << sampled/duration.count()
            << " window updates/s\n";
  const auto rgb=CaptureDemoVGA(test,"light-table-burst");
  const auto &ray=vga_colors[LTRED];
  size_t visible=0;
  for (size_t offset=32*640*3;offset<rgb.size();offset+=3)
    visible+=std::equal(ray.begin(),ray.end(),rgb.begin()+offset);
  Check(visible>=256,"LightTable's rays did not render in VGA memory");
  test.key("ret");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,photons)[0]==0;},
            "LightTable did not clear its photon queue on restart");

  const auto before_drag=ReadPhysical<1>(vm,updates)[0];
  try {
    test.move_pointer(150,280,mouse);
    test.pointer_button(true,mouse);
    test.move_pointer(470,280,mouse);
    test.pointer_button(false,mouse);
  } catch (const std::exception &error) {
    const auto completed=ReadPhysical<1>(vm,updates)[0]-before_drag;
    throw std::runtime_error(std::string(error.what()) + " after " +
                             std::to_string(completed) + " LightTable updates");
  }
  // The stock 16 MiB setting draws 4,771 consecutive bits in row 4054.
  constexpr uint64_t first=38673341,last=38678111;
  const auto bitmap=ReadPhysical<1>(vm,mirror)[0];
  Check(test.in_memory(bitmap,last/8+2),"Invalid LightTable mirror bitmap");
  const auto line=CaptureCompilerMemory(vm,test.dir/"light-table-mirror.bin",
                                         bitmap+first/8-1,last/8-first/8+3);
  Check(!line.front() && line[1]==0xE0 && !line.back() &&
        std::all_of(line.begin()+2,line.end()-1,[](uint8_t b) {return b==0xFF;}),
        "LightTable did not draw the full line in its mirror bitmap");
  test.key("esc");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]==previous;},
            "LightTable did not restore its draw callback");
  test.enter_setup(R"("LightTable result %d\n",6*7;)");
  test.wait_text("LightTable result 42");
  std::cout << "LightTable drew 256 photons and the stock mirror line, "
               "restarted and returned to the prompt\n";
}
