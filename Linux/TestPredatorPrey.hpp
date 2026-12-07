#pragma once

static void VerifyPredatorPrey(CCharacterGraphicsTest &test,std::string_view cpus)
{
  test.vm.ResetDeadline(150s);
  EnterGraphicsDemo(test);
  test.enter_setup(R"("Predator CPUs %d READY\n",mp_cnt;)");
  test.wait_text("Predator CPUs "+std::string(cpus)+" READY");
  test.enter_setup(R"("PPM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("PPM ",{16,1,1});
  if (test.reference)
    test.upload(fs::absolute("Demo/Graphics/PredatorPrey.HC"),true);
  else
    test.enter_setup(R"(ExeFile("PredatorPrey.HC");)");
  test.wait_text("This will plot multiple predator-prey");
  const auto okay=test.visible(test.wait_text("OKAY")).find("OKAY")+2;
  test.click_cell(okay,mouse);

  const auto count_plot=[&](const char *name) {
    const auto rgb=CaptureDemoVGA(test,name);
    std::array<size_t,2> colors{};
    for (size_t y=32;y<448;y++)
      for (size_t x=8;x<146;x++) {
        const auto pixel=rgb.begin()+3*(y*640+x);
        colors[0]+=std::equal(vga_colors[LTGREEN].begin(),
                              vga_colors[LTGREEN].end(),pixel);
        colors[1]+=std::equal(vga_colors[LTRED].begin(),
                              vga_colors[LTRED].end(),pixel);
      }
    return colors;
  };
  test.wait([&](const auto &) {
    const auto colors=count_plot("predator-prey");
    return colors[0]>=12 && colors[1]>=12;
  },"PredatorPrey did not draw both colored trajectories",750);
  const auto exit_started=Clock::now();
  test.key("x");
  test.wait([&](const auto &cells) {
    return test.visible(cells).find("T:/Demo/Graphics>")!=std::string::npos;
  },"PredatorPrey did not finish its queued trajectories and return",2600);
  const auto exit_seconds=
      std::chrono::duration<double>(Clock::now()-exit_started).count();
  test.wait([&](const auto &) {
    return count_plot("predator-cleared")==std::array<size_t,2>{};
  },"PredatorPrey did not clear the plot on exit",300);
  test.enter_setup(R"("Predator returned %d\n",6*7;)");
  test.wait_text("Predator returned 42");
  std::cout<<"PredatorPrey plotted both populations on "<<cpus
           <<" vCPUs and returned to the HolyC prompt "<<exit_seconds
           <<" s after exit input\n";
}
