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

static void VerifyBounce(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("BU %X %X %X\n",&winmgr.updates,Fs,Fs;)");
  const auto updates=test.addresses("BU ")[0];
  test.enter_setup(test.reference ? R"(Seed(1);ExeFile("Bounce.HC.Z");)" :
                                    R"(Seed(1);ExeFile("Bounce.HC");)");
  const auto wait_frames=[&] {
    const auto first=ReadPhysical<1>(vm,updates)[0];
    test.wait([&](const auto &) {return ReadPhysical<1>(vm,updates)[0]>=first+12;},
              "Bounce stopped updating its window");
  };
  wait_frames();
  const auto initial=CaptureDemoVGA(test,"bounce-first");
  wait_frames();
  const auto later=CaptureDemoVGA(test,"bounce-later");
  unsigned changed=0;
  for (size_t y=48;y<440;++y) {
    const auto begin=3*(y*640+32),end=3*(y*640+608);
    for (size_t i=begin;i<end;i+=3)
      if (!std::equal(initial.begin()+i,initial.begin()+i+3,later.begin()+i))
        ++changed;
  }
  Check(changed>=16,"Bounce did not change the graphics canvas");
  test.key("esc");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(R"(Seed(1);Init;"VEL %X %X %X\n",dx,dy,Fs;)");
  const auto velocity=test.addresses("VEL ",{128,128,1});
  const auto vx=ReadPhysical<16>(vm,velocity[0]);
  const auto vy=ReadPhysical<16>(vm,velocity[1]);
  constexpr int64_t stock[16][2]{
      {-754830138,-2010452057}, {2087739042,503022570},
      {2137164224,210273844}, {2144335216,116243255},
      {505783592,2087071865}, {1733463933,-1267591734},
      {-1020388853,1889574714}, {1612454161,1418336204},
      {669462261,2040467175}, {-968754025,-1916559848},
      {55266150,2146772383}, {-144675154,-2142604749},
      {-2147469021,-7925539}, {1843136660,1102058648},
      {1801172627,-1169385813}, {-1266699646,1734115918}};
  for (size_t i=0;i<16;++i)
    Check(int64_t(vx[i])==stock[i][0] && int64_t(vy[i])==stock[i][1],
          "Bounce velocity differs from stock TempleOS");
  std::cout << "Bounce animated, handled Esc and matched all 16 stock velocity pairs\n";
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

static void VerifyLowPassFilter(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("FT %X %X %X\n",&winmgr.updates,Fs,Fs;)");
  const auto updates=test.addresses("FT ")[0];
  test.enter_setup(test.reference ? R"(Seed(1);ExeFile("LowPassFilter.HC.Z");)" :
                                    R"(Seed(1);ExeFile("LowPassFilter.HC");)");
  constexpr std::string_view prompt="PRESS A KEY";
  constexpr std::array colors{BLUE,CYAN,BLACK,RED,GREEN};
  constexpr std::array<uint64_t,5> masks{
      0xBB5AA80304E068C4ULL,0x430D65A1086D8D15ULL,0xAC0D4AE24FF02D3FULL,
      0x7AFDB33F6CAEFC55ULL,0x48DFE6C7C7800F6DULL};
  for (size_t stage=0;stage<colors.size();++stage) {
    test.wait([&](const auto &cells) {
      const auto screen=test.visible(cells);
      size_t hits=0;
      for (size_t at=screen.find(prompt);at!=std::string::npos;
           at=screen.find(prompt,at+prompt.size()))
        ++hits;
      return hits>stage;
    },"LowPassFilter did not reach its next key prompt");
    const auto frame=ReadPhysical<1>(vm,updates)[0];
    test.wait([&](const auto &) {return ReadPhysical<1>(vm,updates)[0]>=frame+2;},
              "LowPassFilter did not redraw its plot");
    const auto filename="low-pass-stage-"+std::to_string(stage+1);
    const auto rgb=CaptureDemoVGA(test,filename.c_str());
    const auto &ink=vga_colors[colors[stage]];
    uint64_t mask=14695981039346656037ULL;
    for (size_t y=48;y<440;++y)
      for (size_t x=32;x<608;++x) {
        const bool pixel=std::equal(ink.begin(),ink.end(),rgb.begin()+3*(y*640+x));
        mask=(mask^pixel)*1099511628211ULL;
      }
    Check(mask==masks[stage],"LowPassFilter plot differs from stock TempleOS");
    test.key("spc");
  }
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(R"(F64 lp=LowPass1(.75,-1.25,2.25,.5);)");
  test.enter_setup(R"("LowPass1 bits %016X\n",lp(I64);)");
  test.wait_text("LowPass1 bits BFC3E7D532C5CBC5");
  std::cout << "LowPassFilter matched all five plots and the stock LowPass1 result\n";
}

static void VerifySpriteRaw(CCharacterGraphicsTest &test)
{
  EnterGraphicsDemo(test);
  test.cmd("DocClear(,1);0;");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(test.reference ? R"(ExeFile("SpriteRaw.HC.Z");)" :
                                    R"(ExeFile("SpriteRaw.HC");)");

  test.wait([&](const auto &) {
    const auto rgb=CaptureDemoVGA(test,"sprite-raw");
    uint64_t mask=14695981039346656037ULL;
    // The 101-by-101 crop covers the triangle below the command line.
    for (size_t y=32;y<=132;y++)
      for (size_t x=8;x<=108;x++) {
        const auto &green=vga_colors[GREEN];
        const bool pixel=std::equal(green.begin(),green.end(),
                                    rgb.begin()+(y*640+x)*3);
        mask=(mask^pixel)*1099511628211ULL;
      }
    return mask==0x1CE23C5602732DF0ULL;
  },"SpriteRaw did not render the reference triangle");
  test.enter_setup(R"("SpriteRaw result %d\n",6*7;)");
  test.wait_text("SpriteRaw result 42");
  std::cout << "SpriteRaw matched the stock 3,925-pixel triangle and returned to the prompt\n";
}

static void VerifySpritePlot3D(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("PLOT %X %X %X\n",&Fs->draw_it,&winmgr.updates,Fs;)");
  const auto draw=test.addresses("PLOT ")[0];
  const auto original=ReadPhysical<1>(vm,draw)[0];
  test.enter_setup(test.reference ? R"(ExeFile("SpritePlot3D.HC.Z");)" :
                                    R"(ExeFile("SpritePlot3D.HC");)");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]!=original;},
            "SpritePlot3D did not install its draw callback");

  auto footprint = [](const Bytes &rgb) {
    uint64_t hash=14695981039346656037ULL;
    for (size_t y=96;y<328;y++)
      for (size_t x=80;x<330;x++)
        for (size_t c=0;c<3;c++)
          hash=(hash^rgb[(y*640+x)*3+c])*1099511628211ULL;
    return hash;
  };
  const auto first=footprint(CaptureDemoVGA(test,"sprite3d-first"));
  test.wait([&](const auto &) {
    return footprint(CaptureDemoVGA(test,"sprite3d-moving"))!=first;
  },"SpritePlot3D did not animate the sprite");
  test.key("esc");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,draw)[0]==original;},
            "SpritePlot3D did not restore its draw callback");

  test.enter_setup(R"(CDC *sd=DCNew(400,400);Mat4x4IdentEqu(glbl_r);)");
  test.enter_setup("Seed(0x76543210);DrawIt(Fs,sd);");
  test.enter_setup(R"("MESH %X %X %X\n",sd->body,sd,Fs;)");
  const auto body=test.addresses("MESH ",{400*400,sizeof(CDC),1})[0];
  constexpr std::array<uint64_t,2> stock{0x99cd5011fe4cdd64,0x113ca94fce84fc3d};
  for (size_t frame=0;frame<stock.size();frame++) {
    if (frame) {
      test.enter_setup("DCFill(sd);Mat4x4RotX(glbl_r,0.7853981633974483);");
      test.enter_setup("Seed(0x76543210);DrawIt(Fs,sd);");
      test.enter_setup(R"("Tilted sprite %d\n",42;)");
      test.wait_text("Tilted sprite 42");
    }
    const auto path=test.dir/("sprite3d-"+std::to_string(frame)+".bin");
    const auto pixels=CaptureCompilerMemory(vm,path,body,400*400);
    uint64_t hash=14695981039346656037ULL;
    for (auto pixel:pixels)
      hash=(hash^pixel)*1099511628211ULL;
    Check(hash==stock[frame],"SpritePlot3D raster differs from the stock frame");
  }
  test.enter_setup("DCDel(sd);");
  std::cout << "SpritePlot3D animated, matched two stock frames and restored its callback\n";
}

static void VerifySpeedlineDemo(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("POINTER %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("POINTER ",{16,1,1});
  test.enter_setup(R"("LINE %X %X %X\n",&Fs->win_inhibit,Fs,&winmgr.updates;)");
  const auto inhibit=test.addresses("LINE ",{4,1,8})[0];
  const auto previous=uint32_t(ReadPhysical<1>(vm,inhibit)[0]);
  test.enter_setup(test.reference ? R"(ExeFile("Speedline.HC.Z");)" :
                                    R"(ExeFile("Speedline.HC");)");
  test.wait([&](const auto &) {
    return uint32_t(ReadPhysical<1>(vm,inhibit)[0])!=previous;
  },"Speedline did not enter drawing mode");
  test.move_pointer(140,200,mouse);
  const auto before=CaptureDemoVGA(test,"speedline-before");
  test.pointer_button(true,mouse);
  test.move_pointer(310,220,mouse);
  test.pointer_button(false,mouse);
  test.wait([&](const auto &) {
    const auto after=CaptureDemoVGA(test,"speedline-drag");
    for (size_t x=150;x<300;x++) {
      bool ink=false;
      for (size_t y=194;y<226;y++) {
        const size_t p=(y*640+x)*3;
        ink|=!(after[p]|after[p+1]|after[p+2]) &&
             (before[p]|before[p+1]|before[p+2]);
      }
      if (!ink)
        return false;
    }
    return true;
  },"Speedline did not draw a continuous black stroke",100);
  test.key("esc");
  test.wait([&](const auto &) {
    return uint32_t(ReadPhysical<1>(vm,inhibit)[0])==previous;
  },"Speedline did not restore the window settings");
  test.enter_setup(R"("Speedline result %d\n",6*7;)");
  test.wait_text("Speedline result 42");
  std::cout << "Speedline drew a continuous stroke and returned to the prompt\n";
}

static void VerifyWaitCursor(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("POINTER %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("POINTER ",{16,1,1});
  test.move_pointer(410,255,mouse);
  test.enter_setup("CDC *wd=DCNew(32,24);wd->thick=5;wd->color=ROP_XOR|LTGREEN;");
  test.enter_setup("DrawWaitMs(wd,16,12);");
  test.enter_setup(R"("CUR %X %X %X\n",&wd->thick,&wd->color,wd->body;)");
  const auto [thick,color,pixels]=test.addresses("CUR ",{4,4,32*24});
  Check(uint32_t(ReadPhysical<1>(vm,thick)[0])==5 &&
        uint32_t(ReadPhysical<1>(vm,color)[0])==(ROPB_XOR<<8|LTGREEN),
        "DrawWaitMs changed the pen width or color");
  const auto cursor=CaptureCompilerMemory(vm,test.dir/"wait-cursor-canvas.bin",
                                          pixels,32*24);
  Check(std::ranges::count(cursor,RED)==52 && std::ranges::count(cursor,LTRED)==140,
        "DrawWaitMs canvas differs from the stock cursor colors");
  test.enter_setup("DCDel(wd);gr.fp_draw_ms=&DrawWaitMs;ms.show=TRUE;");
  test.wait([&](const auto &) {
    const auto rgb=CaptureDemoVGA(test,"wait-cursor");
    size_t red=0, light_red=0;
    for (size_t y=246;y<265;y++)
      for (size_t x=401;x<420;x++) {
        auto pixel=rgb.begin()+(y*640+x)*3;
        red+=std::equal(vga_colors[RED].begin(),vga_colors[RED].end(),pixel);
        light_red+=std::equal(vga_colors[LTRED].begin(),vga_colors[LTRED].end(),pixel);
      }
    return red>=15 && light_red>=15;
  },"The window manager did not render the wait cursor",100);
  test.enter_setup("gr.fp_draw_ms=&DrawStdMs;");
  std::cout << "DrawWaitMs rendered as a HolyC window-manager callback\n";
}
