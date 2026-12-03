#pragma once

static void EnterGraphicsDemo(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.enter_setup(R"(Cd("T:/Demo/Graphics");)");
  test.wait_text("T:/Demo/Graphics>");
}

static Bytes CaptureDemoVGA(CCharacterGraphicsTest &test,const char *name)
{
  test.snapshot(name);
  return ReadVGA(test.dir/(std::string(name)+".ppm"));
}

static void VerifyShadowDemo(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("SHADOW %X %X %X\n",&Fs->draw_it,&winmgr.updates,Fs;)");
  const auto [draw,updates,task]=test.addresses("SHADOW ");
  Check(test.in_memory(task,sizeof(CTask)),"Invalid Shadow task");
  const auto previous=ReadPhysical<1>(vm,draw)[0];
  test.cmd("DocClear(,1);0;");
  test.wait_text("T:/Demo/Graphics>");
  const auto before=CaptureDemoVGA(test,"shadow-before");
  test.enter_setup(test.reference ? R"(ExeFile("Shadow.HC.Z");)" :
                                    R"(ExeFile("Shadow.HC");)");
  test.wait([&](const auto &cells) {
    const auto text=test.visible(cells);
    if (text.find("Except:Compiler")!=std::string::npos ||
        text.find("Compiler Parse Error")!=std::string::npos)
      throw std::runtime_error("Could not compile Shadow.HC\n"+text);
    return ReadPhysical<1>(vm,draw)[0]!=previous;
  },"Shadow did not install its draw callback",300);

  auto shapes = [&](const Bytes &rgb) {
    unsigned colored=0, dark=0;
    uint64_t footprint=14695981039346656037ULL;
    for (size_t y=100;y<460;y++)
      for (size_t x=64;x<360;x++) {
        const size_t pixel=y*640+x, offset=pixel*3;
        auto r=rgb[offset], g=rgb[offset+1], b=rgb[offset+2];
        if (std::equal(rgb.begin()+offset,rgb.begin()+offset+3,
                       before.begin()+offset))
          continue;
        if (y<345)
          colored+=r!=g || g!=b;
        else if (!(r|g|b)) {
          dark++;
          footprint=(footprint^pixel)*1099511628211ULL;
        }
      }
    return std::tuple{colored,dark,footprint};
  };
  uint64_t first_shadow=0;
  test.wait([&](const auto &) {
    auto [colored,dark,footprint]=shapes(CaptureDemoVGA(test,"shadow-live"));
    first_shadow=footprint;
    return colored>100 && dark>100;
  },"Shadow did not draw the lit mesh and dark silhouette",100);
  const auto first_frame=ReadPhysical<1>(vm,updates)[0];
  test.wait([&](const auto &) {
    if (ReadPhysical<1>(vm,updates)[0]-first_frame<3)
      return false;
    const auto [colored,dark,footprint]=shapes(CaptureDemoVGA(test,"shadow-moved"));
    return colored>100 && dark>100 && footprint!=first_shadow;
  },"Shadow did not animate its silhouette",100);
  test.key("esc");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,draw)[0]==previous;
  },"Shadow did not restore its draw callback");
  test.enter_setup(R"("Shadow result %d\n",6*7;)");
  test.wait_text("Shadow result 42");
  std::cout << "Shadow animated a lit mesh and silhouette and returned to the prompt\n";
}

static void VerifyCharAnimation(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("WAVE %X %X %X\n",&text.font,Fs,&winmgr.updates;)");
  const auto [font_slot,task,updates]=test.addresses("WAVE ");
  const auto old_font=ReadPhysical<1>(vm,font_slot)[0];
  const auto child_slot=task+offsetof(CTask,last_child_task);
  const auto old_child=ReadPhysical<1>(vm,child_slot)[0];
  test.enter_setup(test.reference ? R"(ExeFile("CharAnimation.HC.Z");)" :
                                    R"(ExeFile("CharAnimation.HC");)");
  uint64_t new_font=0;
  test.wait([&](const auto &cells) {
    const auto text=test.visible(cells);
    if (text.find("Except:Compiler")!=std::string::npos ||
        text.find("Compiler Parse Error")!=std::string::npos)
      throw std::runtime_error("Could not compile CharAnimation.HC\n"+text);
    new_font=ReadPhysical<1>(vm,font_slot)[0];
    return new_font!=old_font && test.in_memory(new_font,256*8);
  },"CharAnimation did not install its font",300);
  const auto child=ReadPhysical<1>(vm,child_slot)[0];
  Check(child!=old_child && test.in_memory(child,sizeof(CTask)),
        "Missing Animate task");
  Check(std::bit_cast<std::array<char,8>>(
            ReadPhysical<1>(vm,child+offsetof(CTask,task_name))[0])==
            std::array<char,8>{'A','n','i','m','a','t','e','\0'},
        "Unexpected CharAnimation child task name");

  constexpr std::array<uint64_t,4> waves{
    0x0011AA440011AA44,0x0022558800225588,0x0044AA110044AA11,0x0088552200885522};
  unsigned seen=0;
  test.wait([&](const auto &) {
    auto glyph=ReadPhysical<1>(vm,new_font+uint64_t(' ')*8)[0];
    const auto it=std::ranges::find(waves,glyph);
    if (it!=waves.end())
      seen|=1U<<unsigned(it-waves.begin());
    return seen==15;
  },"CharAnimation did not cycle its four space glyphs");

  test.enter_setup(R"(DocClear(,1);"Font %s sample\n","wave";)");
  const auto screen=test.wait_text("Font wave sample");
  const auto visible=test.visible(screen);
  const size_t space=visible.rfind("Font wave sample")+4;
  const auto cell=screen[space-space/81];
  const auto &ink=vga_colors[(cell>>8)&15];
  const size_t x=(space%81)*8,y=(space/81)*8;
  auto glyph = [&](const Bytes &rgb) {
    uint64_t bits=0;
    for (size_t row=0;row<8;row++)
      for (size_t col=0;col<8;col++)
        if (std::equal(ink.begin(),ink.end(),
                       rgb.begin()+((y+row)*640+x+col)*3))
          bits|=uint64_t(1)<<(row*8+col);
    return bits;
  };
  test.wait([&](const auto &) {
    return std::ranges::find(waves,glyph(CaptureDemoVGA(test,"font-wave")))!=waves.end();
  },"CharAnimation's space glyph was absent from VGA",100);

  std::ostringstream kill;
  kill << "Kill(0x" << std::hex << child << "(CTask *));";
  test.enter_setup(kill.str());
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,font_slot)[0]==old_font &&
           ReadPhysical<1>(vm,child_slot)[0]==old_child;
  },"The Animate task did not restore the original font on exit");
  const auto first_frame=ReadPhysical<1>(vm,updates)[0];
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,updates)[0]!=first_frame &&
           glyph(CaptureDemoVGA(test,"font-restored"))==0;
  },"The restored VGA space glyph is not blank");
  std::cout << "CharAnimation cycled its four glyphs and restored the font on task exit\n";
}
