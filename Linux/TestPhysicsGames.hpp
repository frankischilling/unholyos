#pragma once

#include "../Adam/AMathODE.UHPP"

static void VerifyPhysicsGame(CCharacterGraphicsTest &test,bool whap)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  test.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MOUSE ",{16,1,1});
  test.move_pointer(160,200,mouse);
  test.cmd(R"("PHYSICS %X %X %X\n",Fs,&winmgr.updates,&Fs->draw_it;)");
  const auto [task,updates,draw]=test.addresses("PHYSICS ");
  const auto read=[&](uint64_t addr) { return ReadPhysical<1>(test.vm,addr)[0]; };
  const auto animate=task+offsetof(CTask,animate_task);
  const auto settings=task+offsetof(CTask,next_settings);
  const auto ode_head=task+offsetof(CTask,next_ode);
  const auto menu=task+offsetof(CTask,cur_menu);
  const auto old_animate=read(animate),old_settings=read(settings),
             old_draw=read(draw),old_ode=read(ode_head),old_menu=read(menu);
  const std::string path=whap ? "::/Demo/Games/Whap.HC" :
                               "::/Demo/Games/Collision.HC";
  test.cmd("ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  test.wait([&](const auto &) {
    return read(draw)!=old_draw && read(settings)!=old_settings &&
           (whap ? (read(ode_head)!=old_ode && read(menu)!=old_menu) :
                   (read(animate) && read(animate)!=old_animate));
  },"Original physics game did not start",400);
  const auto first=read(updates);
  if (whap) {
    const auto ode=read(ode_head);
    const auto mass_head=ode+offsetof(CMathODE,next_mass);
    const auto spring_head=ode+offsetof(CMathODE,next_spring);
    const auto count=[&](uint64_t head) {
      unsigned n=0;
      for (auto p=read(head);p!=head;p=read(p)) {
        Check(test.in_memory(p,8) && n<16,"Invalid physics queue");
        n++;
      }
      return n;
    };
    Check(count(mass_head)==7 && count(spring_head)==3,
          "Whap did not install its original masses and springs");
    const auto ball=read(mass_head);
    const auto x=[&] {
      return std::bit_cast<double>(read(ball+offsetof(CMass,saved_state)));
    };
    const auto initial=x();
    test.move_pointer(430,200,mouse);
    test.wait([&](const auto &) { return x()>initial+100; },
              "Whap did not pull the first mass toward the mouse",600);
    test.snapshot("whap");
  } else {
    const auto image=test.dir/"collision-frame.ppm";
    const auto red_pixels=[&] {
      test.vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                      image.string()+R"("}})");
      const auto rgb=ReadVGA(image);
      std::vector<size_t> red;
      for (size_t i=640*24;i<640*456;i++) {
        const auto *p=&rgb[i*3];
        if (p[0]>p[1] && p[0]>p[2])
          red.push_back(i);
      }
      return red;
    };
    std::vector<size_t> previous;
    unsigned moving=0;
    for (unsigned i=0;i<20;i++) {
      auto current=red_pixels();
      if (current.size()>100 && previous.size()>100 && current!=previous)
        moving++;
      previous=std::move(current);
      std::this_thread::sleep_for(120ms);
    }
    Check(moving>=3,"Collision did not draw moving balls");
    test.snapshot("collision");
  }
  Check(read(updates)>first,"Physics game stopped updating");
  test.key("spc");
  test.wait([&](const auto &cells) {
    return read(animate)==old_animate && read(ode_head)==old_ode &&
           read(menu)==old_menu && read(draw)==old_draw &&
           read(settings)==old_settings &&
           test.visible(cells).find("T:/Home>")!=std::string::npos;
  },"Physics game did not restore the terminal",400);
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<(whap ? "Whap moved its linked masses" :
                     "Collision drew moving fixed-point balls")
           <<" and restored the original task state\n";
}
