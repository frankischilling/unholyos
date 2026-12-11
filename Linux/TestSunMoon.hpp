#pragma once

static void VerifySunMoon(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  EnterGraphicsDemo(test);
  test.enter_setup("F64 sun_start;");
  if (test.reference) {
    test.upload(fs::absolute("Demo/Graphics/SunMoon.HC"),false,false);
    test.cmd(R"(sun_start=tS;ExePutS(cgprobe);Free(cgprobe);"SunMoon %d ms\n",ToI64(1000*(tS-sun_start));)");
  } else
    test.cmd(R"(sun_start=tS;ExeFile("SunMoon.HC");"SunMoon %d ms\n",ToI64(1000*(tS-sun_start));)");

  unsigned gray=0;
  const auto moon_edge=[&](const char *name) {
    const auto rgb=CaptureDemoVGA(test,name);
    const auto pixel=[&](size_t x,size_t y,unsigned color) {
      return std::equal(vga_colors[color].begin(),vga_colors[color].end(),
                        rgb.begin()+3*(y*640+x));
    };
    for (size_t y=220;y<260;y++)
      for (size_t x=108;x<148;x++)
        if (!pixel(x,y,((x^y)&1)?RED:YELLOW))
          return 0;
    gray=0;
    for (size_t y=215;y<265;y++)
      for (size_t x=420;x<570;x++)
        gray+=pixel(x,y,LTGRAY);
    for (int x=620;x>=500;x--)
      if (pixel(x,240,DKGRAY))
        return x;
    return 0;
  };

  int first=0,last=0;
  test.wait([&](const auto &) {
    first=moon_edge("sun-moon-first");
    return first>=553;
  },"SunMoon did not draw the dithered sun and initial moon");
  test.wait([&](const auto &) {
    last=moon_edge("sun-moon-last");
    return last>=520 && last<=first-16 && gray>=100;
  },"SunMoon did not move and dither the moon");
  const std::regex result(R"(SunMoon ([0-9]+) ms)");
  std::smatch match;
  std::string terminal;
  test.wait([&](const auto &cells) {
    terminal=test.visible(cells);
    return std::regex_search(terminal,match,result);
  },"SunMoon did not return to the prompt");
  const auto elapsed=match[1].str();
  test.cmd(R"("SunMoon exit %X %X %X\n",Fs->text_attr,gr.dc->body[240*640+128],gr.dc->body[240*640+480];)");
  test.wait_text("SunMoon exit F1 FF FF");
  std::cout<<"SunMoon drew the checkerboard and moved the moon from "<<first
           <<" to "<<last<<" in a 64-step run of "<<elapsed<<" ms\n";
}
