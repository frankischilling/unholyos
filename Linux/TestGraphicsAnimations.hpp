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

static void VerifyVGASpriteAnimations(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  EnterGraphicsDemo(test);
  auto run=[&](std::string name) {
    if (test.reference)
      name+=".Z";
    test.enter_setup("ExeFile(\""+name+"\");\"Animation done %d\\n\",6*7;");
  };

  run("Balloon.HC");
  auto balloon_row=[&]() {
    const auto rgb=CaptureDemoVGA(test,"balloon-live");
    // Byte 0x1000 of an 80-byte VGA scanline maps to pixel (128,51).
    constexpr size_t x=128;
    for (size_t y=151;y<=200;y++) {
      uint32_t rows[2]{};
      for (size_t r=0;r<2;r++)
        for (size_t col=0;col<24;col++) {
          const auto pos=((y+r)*640+x+col)*3;
          const bool yellow=rgb[pos]>=170 && rgb[pos+1]>=170 && rgb[pos+2]<160;
          rows[r]=(rows[r]<<1)|yellow;
        }
      if (rows[0]==0x007F00 && rows[1]==0x01FFC0)
        return y;
    }
    return size_t{0};
  };
  size_t first=0;
  test.wait([&](const auto &) {return (first=balloon_row())!=0;},
            "Balloon did not draw its VGA bitmap",30);
  test.wait([&](const auto &) {return balloon_row()>first;},
            "Balloon did not move down the VGA screen",30);
  test.wait_text_at_column("Animation done 42",1);

  test.cmd(R"("ANIM %X %X %X\n",&Fs->draw_it,&Fs->song_task,&winmgr.updates;)");
  auto [draw,song,updates]=test.addresses("ANIM ");
  const auto old_draw=ReadPhysical<1>(test.vm,draw)[0];
  const auto old_song=ReadPhysical<1>(test.vm,song)[0];
  run("Elephant.HC");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,draw)[0]!=old_draw &&
           ReadPhysical<1>(test.vm,song)[0]!=old_song;
  },"Elephant did not start drawing and playing music");
  auto footprint=[](const Bytes &rgb) {
    std::vector<bool> gray;
    for (size_t y=195;y<420;y++)
      for (size_t x=175;x<390;x++) {
        const auto pos=(y*640+x)*3;
        gray.push_back(rgb[pos]<=200 &&
                       rgb[pos]==rgb[pos+1] && rgb[pos]==rgb[pos+2]);
      }
    return gray;
  };
  std::vector<bool> initial;
  test.wait([&](const auto &) {
    initial=footprint(CaptureDemoVGA(test,"elephant-first"));
    return std::ranges::count(initial,true)>500;
  },"Elephant did not draw its lower body");
  test.wait([&](const auto &) {
    const auto frame=footprint(CaptureDemoVGA(test,"elephant-moving"));
    if (std::ranges::count(frame,true)<=500)
      return false;
    size_t changes=0;
    for (size_t i=0;i<frame.size();i++)
      changes+=initial[i]!=frame[i];
    return changes>=12;
  },"Elephant did not animate its sprite");
  const auto before=ReadPhysical<1>(test.vm,updates)[0];
  const auto start=Clock::now();
  std::this_thread::sleep_for(2s);
  const auto sampled=ReadPhysical<1>(test.vm,updates)[0]-before;
  const std::chrono::duration<double> elapsed=Clock::now()-start;
  std::cout<<"Elephant "<<sampled/elapsed.count()<<" window updates/s\n";
  test.key("esc");
  test.wait_text_at_column("Animation done 42",1);
  Check(ReadPhysical<1>(test.vm,draw)[0]==old_draw &&
        ReadPhysical<1>(test.vm,song)[0]==old_song,
        "Elephant did not restore its draw callback and prior song task");
}

static void VerifyOutlineAttachments(CCharacterGraphicsTest &test,const char *run)
{
  auto &vm=test.vm;
  struct COutlineAttachment { uint32_t size; uint64_t hash; };
  // Attachment lengths and byte hashes captured on the stock DVD.
  constexpr COutlineAttachment stock[]{
      {618,0x20B949F2B837659B}, {418,0x11E22216CA73A4A9}, {450,0x280261ED221A1F44},
      {482,0x162E9A46EBBB4DE6}, {498,0xF638C12E61A3670A}, {498,0x61612D4DC32EB5B2},
      {618,0x9850CA1BF909AA4B}, {418,0x5BA6C71999D6B9F5}, {450,0x42A61252C86B4CDA},
      {482,0xE1E7FBC656C4FC4C}, {498,0x9AAC7B918022A3B6}, {498,0x16B4BA0390840302},
  };
  const std::string marker=std::string(run)+" ";
  test.cmd("\""+marker+"%X %X %X\\n\",DocPut,1,Fs;");
  const auto doc=test.addresses(marker,{1,1,1})[0];
  Check(test.in_memory(doc,sizeof(CDoc)),"Invalid EdSprite output document");
  const auto head=doc+offsetof(CDoc,bin_head);
  auto bin=ReadPhysical<1>(vm,head)[0],prev=head;
  uint32_t first=0;
  for (unsigned n=1;n<=std::size(stock);++n) {
    Check(bin!=head && test.in_memory(bin,sizeof(CDocBin)),
          "EdSprite output ended before twelve sprites");
    const auto words=ReadPhysical<7>(vm,bin);
    const auto number=uint32_t(words[4]);
    const auto size=uint32_t(words[5]);
    if (n==1)
      first=number;
    Check(words[1]==prev && first && number==first+n-1 && (words[5]>>32) &&
              test.in_memory(words[6],size),"Invalid EdSprite output attachment");
    if (size!=stock[n-1].size)
      throw std::runtime_error("EdSprite attachment "+std::to_string(n)+" has "+
                               std::to_string(size)+" bytes");
    const auto sprite=CaptureCompilerMemory(vm,test.dir/(std::string(run)+"-"+std::to_string(n)+".bin"),
                                             words[6],size);
    uint64_t hash=14695981039346656037ULL;
    for (auto b:sprite)
      hash=(hash^b)*1099511628211ULL;
    if (hash!=stock[n-1].hash)
      throw std::runtime_error("EdSprite attachment "+std::to_string(n)+
                               " differs from the stock DVD");
    prev=bin;
    bin=words[0];
  }
  Check(bin==head,"EdSprite printed more than twelve sprites");
  test.wait_text("T:/Demo/Graphics>");
}

static void VerifySpriteOutline(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  vm.ResetDeadline(150s);
  EnterGraphicsDemo(test);
  const auto source=FileRead("Demo/Graphics/EdSprite.HC");
  test.cmd(R"(I64 ed_n;U8 *ed_p=FileRead("EdSprite.HC",&ed_n);)");
  test.cmd(R"("EDS %X %X %X\n",ed_p,ed_n,Fs;)");
  const auto [address,size,task]=test.addresses("EDS ",{1,1,1});
  Check(task && size==source.size() && test.in_memory(address,size),
        "Invalid EdSprite source extent");
  Check(CaptureCompilerMemory(vm,test.dir/"outline-source.HC",address,size)==source,
        "EdSprite source differs from the DVD file");
  test.cmd("Free(ed_p);");
  test.cmd(R"(DocClear(,1);ExeFile("EdSprite.HC");)");
  VerifyOutlineAttachments(test,"EDJIT");
  std::cout<<"Original EdSprite.HC produced twelve matching bitmap attachments\n";
  vm.ResetDeadline(240s);
  test.cmd("Cd(\"T:/\");");
  test.wait_text("T:/>");
  test.setup_ram_disk("edbd",'B',511);
  test.upload_file("Linux/Fixtures/EdSprite.PRJ","B:/EdSprite.PRJ");
  test.enter_setup(R"(U8 *ed_src="B:/EdSprite.PRJ";)");
  test.enter_setup(R"(U8 *ed_bin="B:/EdSprite.BIN";)");
  test.enter_setup(R"("EDCMP %d DONE\n",Cmp(ed_src,,ed_bin);)");
  test.wait_text("EdSprite.HC,0053");
  test.wait_text("2 Warns:0 Code:0 Size:0");
  test.wait_text("2 DONE");

  // Both compilers reject a bare binary token at the start of an array
  // initializer. Parenthesize the tokens in a separate copy for the load test.
  std::string copy(source.begin(),source.end());
  size_t pos=copy.find("U8 *in_img[NUM]={");
  Check(pos!=std::string::npos,"Missing EdSprite input array");
  for (unsigned i=1;i<=12;i++) {
    const auto token="$IB,\"<"+std::to_string(i)+">\",BI="+std::to_string(i)+"$";
    pos=copy.find(token,pos);
    Check(pos!=std::string::npos,"Missing EdSprite input token");
    copy.replace(pos,token.size(),"("+token+")");
    pos+=token.size()+2;
  }
  const auto path=test.dir/"Outline.HC";
  std::ofstream file(path,std::ios::binary);
  file<<copy;
  file.close();
  Check(bool(file),"Could not write the parenthesized EdSprite fixture");
  test.upload_file(path,"B:/Outline.HC");
  test.enter_setup(R"(I64 ed_len;U8 *ed_prj=FileRead(ed_src,&ed_len);)");
  test.enter_setup(R"(StrCpy(StrMatch("::/Demo",ed_prj),"B:/Outline.HC\"\n");)");
  test.enter_setup(R"(FileWrite(ed_src,ed_prj,StrLen(ed_prj));Free(ed_prj);)");
  test.enter_setup(R"("EDALT %d OK\n",Cmp(ed_src,,ed_bin);)");
  test.wait_text("0 OK");
  test.cmd(R"(Cd("T:/Demo/Graphics");)");
  test.cmd(R"(DocClear(,1);Load("B:/EdSprite.BIN");)");
  VerifyOutlineAttachments(test,"EDAOT");
  std::cout<<"EdSprite.BIN produced the same twelve attachments\n";
}

static void MeasureCleanVGA(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.enter_setup("I64 vga_i;F64 vga_start;");
  std::array<int64_t,5> times{};
  for (auto &time:times) {
    test.cmd(R"(DocClear(,1);Refresh;GrUpdateVGAGraphics;vga_start=tS;for(vga_i=0;vga_i<2000;vga_i++)GrUpdateVGAGraphics;"Clean VGA %d us\n",ToI64((tS-vga_start)*1000000);)");
    const auto terminal=test.visible(test.wait([&](const auto &cells) {
      const auto visible=test.visible(cells);
      const auto pos=visible.rfind("Clean VGA ");
      return pos!=std::string::npos && pos+10<visible.size() &&
             visible[pos+10]>='0' && visible[pos+10]<='9';
    },"Clean VGA benchmark did not report its time"));
    time=std::stoll(terminal.substr(terminal.rfind("Clean VGA ")+10));
  }
  std::ranges::sort(times);
  std::cout<<"2000 clean VGA transfers took "<<times[2]<<" us (median of 5)\n";
}

static void MeasureDirtyVGA(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/VGADirtyBench.HC"),true);
  const auto terminal=test.visible(test.wait_text("Dirty VGA done"));
  const std::regex sample(R"(Dirty VGA ([0-9]+) us)");
  std::sregex_iterator next(terminal.begin(),terminal.end(),sample),end;
  std::array<int64_t,5> times{};
  for (auto &time:times) {
    Check(next!=end,"Missing dirty VGA timing sample");
    time=std::stoll((*next)[1]);
    ++next;
  }
  std::ranges::sort(times);
  std::cout<<"2000 sparse VGA transfers took "<<times[2]<<" us (median of 5)\n";
}

static void VerifyDCCallbackIdentity(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/DCCallbackIdentityProbe.HC"),true);
  const auto screen=test.visible(test.wait_text("DCID DONE"));
  for (auto expected:{"DCID new 1 1","DCID alias 1 1","DCID screen 1 1",
                      "DCID seen 1 transform 1 lighting 1 call 1"})
    Check(screen.find(expected)!=std::string::npos,("Unexpected default DC callback:\n"+screen).c_str());
  std::cout<<"Default DC callbacks matched the public functions in window drawing\n";
}

static void MeasureScreenOverlay(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.enter_setup("CDC *ob_dst=DCNew(640,480),*ob_src=DCNew(640,480);");
  test.enter_setup("I64 ob_i,ob_pixels=640*480;");
  // The stock menu can cover the first few columns of a result line.
  test.cmd(R"hc("        OB %X %X %X\n",ob_dst->body,ob_src->body,&DCBlotColor8;)hc");
  constexpr size_t pixels=640*480;
  const auto fields=test.addresses("OB ",{pixels,pixels,1});
  if (!test.reference)
    Check(fields[2] == ReadBootExport(test.vm,"DCBlotColor8"),
          "Screen overlay did not resolve to the native entry");
  const auto capture=[&](const std::string &name,uint64_t address) {
    return CaptureCompilerMemory(test.vm,test.dir/(name+".bin"),address,pixels);
  };
  test.cmd("U0 OBTime(I64 n){I64 i;F64 start=tS;"
           "for(i=0;i<400;i++)DCBlotColor8(ob_dst,ob_src);"
           R"hc("        Overlay %d %d us\n",n,ToI64((tS-start)*1000000);})hc");
  struct COverlayPattern {
    const char *name;
    std::string_view setup;
    uint8_t (*pixel)(size_t);
  };
  constexpr COverlayPattern patterns[]{
      {"Sparse", "for(ob_i=0;ob_i<ob_pixels;ob_i+=128)ob_src->body[ob_i]=12;",
       [](size_t i) -> uint8_t { return i%128 ? 0xFF : 12; }},
      {"Mixed", "for(ob_i=0;ob_i<ob_pixels;ob_i++)ob_src->body[ob_i]=ob_i&255;",
       [](size_t i) -> uint8_t { return i&255; }},
      {"Opaque", "MemSet(ob_src->body,6,ob_pixels);",[](size_t) -> uint8_t { return 6; }}};
  unsigned sample=0;
  for (const auto &pattern : patterns) {
    test.cmd("DocClear(,1);");
    test.enter_setup("MemSet(ob_src->body,TRANSPARENT,ob_pixels);");
    test.enter_setup("MemSet(ob_dst->body,0x45,ob_pixels);");
    test.enter_setup(pattern.setup);
    test.cmd(R"hc(DCBlotColor8(ob_dst,ob_src);"        Overlay pixels %s\n","ready";)hc");
    test.wait_text("Overlay pixels ready");
    const std::string name=pattern.name;
    const auto source=capture(name+"-source",fields[1]);
    const auto result=capture(name+"-destination",fields[0]);
    for (size_t i=0;i<pixels;i++) {
      const auto pixel=pattern.pixel(i);
      if (source[i]!=pixel)
        throw std::runtime_error(name+" overlay input differs at byte "+std::to_string(i));
      if (result[i]!=(pixel==255 ? 0x45 : pixel))
        throw std::runtime_error(name+" screen overlay differs at byte "+std::to_string(i));
    }

    std::array<int64_t,5> times{};
    for (auto &time:times) {
      const auto number=std::to_string(++sample);
      const auto marker="Overlay "+number+" ";
      test.cmd("OBTime("+number+");");
      auto terminal=test.visible(test.wait([&](const auto &cells) {
        const auto screen=test.visible(cells);
        const auto pos=screen.rfind(marker);
        return pos!=screen.npos && pos+marker.size()<screen.size() &&
               screen[pos+marker.size()]>='0' && screen[pos+marker.size()]<='9';
      },"Screen overlay benchmark did not report its time",500));
      time=std::stoll(terminal.substr(terminal.rfind(marker)+marker.size()));
    }
    std::ranges::sort(times);
    std::cout<<pattern.name<<" overlay took "<<times[2]
             <<" us for 400 blits (median of 5)\n";
  }
  // Every transparency mask in an eight-pixel word, including adjacent
  // 0xFE and 0xFF bytes where a carry into the next pixel would show up.
  test.cmd("DocClear(,1);");
  test.enter_setup("MemSet(ob_dst->body,0x45,ob_pixels);");
  test.enter_setup("for(ob_i=0;ob_i<2048;ob_i++)"
                   "ob_src->body[ob_i]=254+((ob_i>>3)>>(ob_i&7)&1);");
  test.cmd(R"hc(DCBlotColor8(ob_dst,ob_src);"        Overlay masks %s\n","ready";)hc");
  test.wait_text("Overlay masks ready");
  const auto source = capture("Masks-source", fields[1]);
  const auto masks = capture("Masks-destination", fields[0]);
  for (size_t i = 0; i < 2048; ++i) {
    const auto transparent = (i >> 3) & (1U << (i & 7));
    if (source[i] != (transparent ? 0xFF : 0xFE))
      throw std::runtime_error("Overlay input mask differs at byte " + std::to_string(i));
    if (masks[i] != (transparent ? 0x45 : 0xFE))
      throw std::runtime_error("Overlay mask differs at byte " + std::to_string(i));
  }
  std::cout << "Verified all 256 overlay masks\n";
  test.cmd("DCDel(ob_src);DCDel(ob_dst);");
}

static void MeasureGlyphs(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.prepare_graphics_upload();
  test.upload(fs::absolute("Linux/Fixtures/KernelImageEntry.HC"),true,true,true);
  test.upload(fs::absolute("Linux/Fixtures/GlyphBench.HC"),true,true,true);
  const auto fields=test.addresses("GLYPHRESULT ",{24,120,32},2000);
  const auto dc=ReadPhysical<3>(test.vm,fields[0]);
  const auto times=ReadPhysical<15>(test.vm,fields[1]);
  const auto counts=ReadPhysical<4>(test.vm,fields[2]);
  Check(counts[3]==1,"Glyph mask semantics or repeated raster changed");
  Check(test.visible(test.wait([](const auto &cells) {
          return CCharacterGraphicsTest::visible(cells).find("GLYPHRESULT ")!=std::string::npos;
        },"Missing glyph result")).find(test.reference ? "GLYPHNATIVE 0" :
                                        "GLYPHNATIVE 1")!=std::string::npos,
        "Glyph benchmark must use the native export or stock source");
  constexpr uint64_t bytes=128*117;
  constexpr uint64_t hashes[]{0xAD4953A37374DA32ULL,0xB70AC25F9B125A5BULL,
                              0x85A31E8632617AF0ULL};
  for (unsigned mode=0;mode<3;mode++) {
    Check(test.in_memory(dc[mode],sizeof(CDC)),"Invalid glyph benchmark context");
    const auto body=ReadPhysical<1>(test.vm,dc[mode]+offsetof(CDC,body))[0];
    Check(test.in_memory(body,bytes),"Invalid glyph benchmark buffer");
    const auto name="glyph-"+std::to_string(mode);
    CaptureCompilerMemory(test.vm,test.dir/(name+".bin"),body,bytes);
    const auto pixels=FileRead(test.dir/(name+".bin"));
    uint64_t hash=14695981039346656037ULL;
    for (const auto pixel:pixels)
      hash=(hash^pixel)*1099511628211ULL;
    Check(pixels.size()==bytes && hash==hashes[mode] && counts[mode]==32768,
          "Glyph raster or count differs from TempleOS");
    std::cout<<name<<" count "<<counts[mode]<<" hash "<<std::hex<<hash
             <<std::dec<<" us";
    for (unsigned i=0;i<5;i++)
      std::cout<<' '<<times[mode*5+i];
    std::cout<<'\n';
  }
}

static void MeasureScreenCompose(CCharacterGraphicsTest &test)
{
  if (std::getenv("GLYPH_BENCH")) {
    MeasureGlyphs(test);
    return;
  }
  test.vm.ResetDeadline(180s);
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/ScreenComposeBench.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("T:/Linux/Fixtures/ScreenComposeBench.HC");)");
  const auto terminal=test.visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("Compose done")!=std::string::npos;
  },"Missing screen composition results",2000));
  const std::regex checks(R"(Screen compose F 738E218562952285)");
  std::smatch result;
  Check(std::regex_search(terminal,result,checks),"Screen conversion differs from scalar pixels");
  std::cout<<result.str()<<'\n';
  const std::regex sample(R"(Compose time ([0-5]) ([0-9]+) us)");
  std::sregex_iterator next(terminal.begin(),terminal.end(),sample),end;
  constexpr const char *names[]{"Background","Foreground","Clean pack","Sparse pack",
                                "Dense pack","Composition"};
  for (unsigned mode=0;mode<6;mode++) {
    std::array<int64_t,5> times{};
    for (auto &time:times) {
      Check(next!=end && std::stoul((*next)[1])==mode,"Missing screen timing sample");
      time=std::stoll((*next)[2]);
      ++next;
    }
    std::ranges::sort(times);
    std::cout<<names[mode]<<": "<<times[2]<<" us for 200 calls (median of 5)\n";
  }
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

  test.enter_setup("DocClear(,1);");
  test.enter_setup("CDC *sdc=DCNew(9,2);U8 *sbm=DC2Sprite(sdc);");
  test.enter_setup(R"("Bitmap sprite size %d\n",SpriteSize(sbm);)");
  test.wait_text("Bitmap sprite size 50");
  test.enter_setup("Free(sbm);DCDel(sdc);");

  test.enter_setup(test.reference ? R"(ExeFile("SpritePlot.HC.Z");)" :
                                    R"(ExeFile("SpritePlot.HC");)");
  test.wait_text("Image size:167");
  test.wait([&](const auto &) {
    const auto rgb=CaptureDemoVGA(test,"sprite-plot-final");
    uint64_t hash=14695981039346656037ULL;
    // The crop contains the final sprite below the terminal output.
    for (size_t y=180;y<336;y++)
      for (size_t x=66;x<212;x++)
        for (size_t c=0;c<3;c++)
          hash=(hash^rgb[(y*640+x)*3+c])*1099511628211ULL;
    return hash==0x3075C87F5D54D9F4ULL;
  },"SpritePlot raster differs from the final DVD frame");
  test.key("spc");
  test.wait_text("T:/Demo/Graphics>");
  std::cout << "SpriteRaw matched the stock 3,925-pixel triangle, DC2Sprite preserved row padding, "
               "and SpritePlot matched the final DVD frame and returned to the prompt\n";
}

static void VerifySpritePlot3D(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("PLOT %X %X %X\n",&Fs->draw_it,&winmgr.updates,Fs;)");
  const auto addresses=test.addresses("PLOT ");
  const auto draw=addresses[0],updates=addresses[1];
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
  const auto before_sample=ReadPhysical<1>(vm,updates)[0];
  const auto started=Clock::now();
  std::this_thread::sleep_for(std::chrono::seconds(2));
  const auto sampled=ReadPhysical<1>(vm,updates)[0]-before_sample;
  const std::chrono::duration<double> duration=Clock::now()-started;
  std::cout << "SpritePlot3D " << sampled/duration.count() << " window updates/s\n";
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
  // Time the original callback at the second pose, independently of refresh.
  vm.ResetDeadline(180s);
  test.enter_setup("I64 sprite3d_us;");
  test.cmd("U0 Sprite3DTime(){I64 i;F64 start=tS;"
           "for(i=0;i<64;i++){DCFill(sd);Seed(0x76543210);DrawIt(Fs,sd);}"
           "sprite3d_us=ToI64(1000000*(tS-start));}");
  test.enter_setup("Sprite3DTime;");
  test.cmd(R"("SPR3TIME %X %X %X\n",&sprite3d_us,sd->body,sd->depth_buf;)");
  constexpr size_t pixels=400*400,depth_bytes=pixels*sizeof(int32_t);
  const auto timed=test.addresses("SPR3TIME ",{8,pixels,depth_bytes});
  const auto raster=CaptureCompilerMemory(vm,test.dir/"sprite3d-timed-color.bin",timed[1],pixels);
  const auto depth=CaptureCompilerMemory(vm,test.dir/"sprite3d-timed-depth.bin",timed[2],depth_bytes);
  auto hash=[](const Bytes &bytes) {
    uint64_t result=14695981039346656037ULL;
    for (auto byte:bytes)
      result=(result^byte)*1099511628211ULL;
    return result;
  };
  Check(hash(raster)==stock[1],"Repeated SpritePlot3D raster differs from the stock frame");
  Check(hash(depth)==0xd76ef2c651446f56ULL,
        "Repeated SpritePlot3D depth differs from the stock frame");
  std::cout << "Rendered 64 SpritePlot3D frames in " << ReadPhysical<1>(vm,timed[0])[0]
            << " us; depth hash " << std::hex << hash(depth) << std::dec << '\n';
  if (std::getenv("SPRITE3D_PROFILE")) {
    test.cmd("U0 Sprite3DProfile(){I64 i;Prof(0);for(i=0;i<8;i++)Sprite3DTime;LBtr(&pf_prof_active,0);}");
    test.cmd(R"(Sprite3DProfile;"Sprite3D profile %d DONE\n",pf_buf_in_ptr;)");
    test.wait([&](const auto &cells) {
      return std::regex_search(test.visible(cells),std::regex(R"(Sprite3D profile [0-9]+ DONE)"));
    },"Missing SpritePlot3D profile completion",1600);
    test.cmd(R"("SPR3PF %X %X %X\n",pf_array,&pf_buf_in_ptr,&GrHLine;)");
    const auto samples=test.addresses("SPR3PF ",{1,8,1});
    const auto count=ReadPhysical<1>(vm,samples[1])[0];
    Check(count && count<1000000,"Missing SpritePlot3D profiler samples");
    CaptureCompilerMemory(vm,test.dir/"sprite3d-profile.bin",samples[0],count*8);
    std::cout << "Profiled " << count << " SpritePlot3D instruction samples\n";
  }
  test.enter_setup("DCDel(sd);");
  std::cout << "SpritePlot3D animated, matched two stock frames and restored its callback\n";
}

static void VerifySpriteCollision(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("CLLIVE %X %X %X\n",&Fs->draw_it,&winmgr.updates,Fs;)");
  const auto live=test.addresses("CLLIVE ");
  const auto draw=live[0],updates=live[1];
  const auto original=ReadPhysical<1>(vm,draw)[0];
  test.cmd(test.reference ? R"(ExeFile("Collision.HC.Z");)" :
                            R"(ExeFile("Collision.HC");)");
  test.wait([&](const auto &) { return ReadPhysical<1>(vm,draw)[0]!=original; },
            "Collision.HC did not install its draw callback");
  const auto before=ReadPhysical<1>(vm,updates)[0];
  const auto start=Clock::now();
  std::this_thread::sleep_for(2s);
  const auto frames=ReadPhysical<1>(vm,updates)[0]-before;
  const auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
  Check(frames!=0,"The window manager did not redraw Collision.HC");
  test.snapshot("collision-live");
  test.key("esc");
  test.wait([&](const auto &) { return ReadPhysical<1>(vm,draw)[0]==original; },
            "Collision.HC did not restore its draw callback");
  test.wait_text("T:/Demo/Graphics>");

  test.enter_setup("CDC *cd=DCNew(Fs->pix_width,Fs->pix_height);");
  test.enter_setup("I64 cx=Fs->pix_left+(Fs->pix_width>>1);");
  test.enter_setup("I64 cy=Fs->pix_top+(Fs->pix_height>>1);");
  test.enter_setup(R"("CLDC %X %X %X\n",cd->body,&cd->collision_cnt,cd;)");
  const auto [body,count,dc]=test.addresses("CLDC ",{1,8,sizeof(CDC)});
  const auto [width,stride,height]=ReadPhysical<3>(vm,dc+offsetof(CDC,width),'w');
  Check(64<width && width<=stride && stride<=640 && 64<height && height<=480,
        "Invalid Collision.HC raster extent");
  Check(test.in_memory(body,stride*height),"Invalid Collision.HC raster address");
  struct CCollisionCase
  {
    int offset;
    uint64_t count,hash;
  };
  constexpr CCollisionCase stock[]{{96,0,0x86EF9627CFF8F782},
                                   {0,236,0x95611FD02F06C21B}};
  for (const auto &sample:stock) {
    const auto offset=sample.offset;
    test.enter_setup("MsSet(cx+"+std::to_string(offset)+",cy);DCFill(cd,WHITE);DrawIt(Fs,cd);");
    test.enter_setup(R"("Collision case %d\n",)"+std::to_string(offset)+";");
    test.wait_text("Collision case "+std::to_string(offset));
    const auto n=ReadPhysical<1>(vm,count)[0];
    const auto path=test.dir/("collision-"+std::to_string(offset)+".bin");
    const auto pixels=CaptureCompilerMemory(vm,path,body,stride*height);
    uint64_t hash=14695981039346656037ULL;
    for (const auto pixel:pixels)
      hash=(hash^pixel)*1099511628211ULL;
    std::cout<<"Collision.HC offset "<<offset<<", count "<<n
             <<", raster "<<std::hex<<hash<<std::dec<<'\n';
    Check(n==sample.count && hash==sample.hash,
          "Collision.HC collision count or raster differs from stock TempleOS");
  }
  test.enter_setup("DCDel(cd);");
  std::cout<<"Collision.HC "<<frames/elapsed<<" window updates/s\n";
}

static void VerifyLattice(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.enter_setup(R"("LAT %X %X %X\n",&Fs->draw_it,&winmgr.updates,&Fs->cur_menu;)");
  const auto [draw,updates,menu]=test.addresses("LAT ");
  const auto original=ReadPhysical<1>(vm,draw)[0];
  const auto original_menu=ReadPhysical<1>(vm,menu)[0];
  const char *alias_probe[]{
      "I64 la_size,la_site=0,la_ok=-1;",
      "U0 (*la_old)(CTask *,CDC *)=Fs->draw_it;",
      "U0 LASize(){CDC *dc=DCAlias(gr.dc2,Fs);",
      "la_size=MSize(dc);DCDel(dc);}",
      "U0 LAProbe(CTask *t,CDC *dc){",
      "I64 i,off;CHash *h;",
      R"(U8 *name="GrUpdateTaskWin\0GrUpdateTasks\0GrUpdateScrn\0")",
      R"(         "WinMgrSleep\0WinMgrTask";)",
      "for(i=0;i<5;i++){",
      "h=FunSegFind(Caller(i+1),&off);",
      "if (h) if (off>0 && !StrCmp(h->str,name)) la_site|=1<<i;",
      "name+=StrLen(name)+1;}",
      "la_ok=MSize(dc)==la_size && MHeapCtrl(dc)==t->data_heap",
      " && dc->alias==gr.dc2 && dc->win_task==t && dc->mem_task==t;",
      "t->draw_it=la_old;}",
      R"("LATA %X %X %X\n",&la_ok,&la_site,Fs;)",
      "LASize;Fs->draw_it=&LAProbe;"};
  if (test.reference) {
    const auto path=test.dir/"LatticeAliasProbe.HC";
    std::ofstream source(path);
    for (const auto *line:alias_probe)
      source<<line<<'\n';
    source.close();
    Check(bool(source),"Could not save the window alias probe");
    test.upload(path,true);
  } else
    for (const auto *line:alias_probe)
      test.cmd(line);
  const auto alias=test.addresses("LATA ");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,alias[0])[0]!=UINT64_MAX &&
           ReadPhysical<1>(vm,draw)[0]==original;
  },"Window manager did not complete the alias check");
  Check(ReadPhysical<1>(vm,alias[0])[0]==1,
        "Window draw alias differs in allocation size, heap, or backing context");
  Check(ReadPhysical<1>(vm,alias[1])[0]==31,
        "Unexpected callers between the drawing callback and WinMgrTask");
  test.enter_setup(R"("LMP %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("LMP ",{16,1,1});
  test.cmd(test.reference ? R"(ExeFile("Lattice.HC.Z");)" : R"(ExeFile("Lattice.HC");)");
  test.wait([&](const auto &) { return ReadPhysical<1>(vm,draw)[0]!=original; },
            "Lattice.HC did not install its draw callback");

  auto trail_hash=[](const Bytes &rgb) {
    uint64_t hash=14695981039346656037ULL;
    for (size_t y=100;y<380;++y)
      for (size_t x=210;x<480;++x)
        for (unsigned channel=0;channel<3;++channel)
          hash=(hash^rgb[3*(y*640+x)+channel])*1099511628211ULL;
    return hash;
  };
  auto wait_controls=[&](const char *name,const char *speed,const char *width,uint64_t raster=0) {
    const auto path=test.dir/(std::string(name)+".ppm");
    test.wait([&](const auto &) {
      test.snapshot(name);
      return BootScreenHas(path,speed) && BootScreenHas(path,width) &&
             (!raster || trail_hash(ReadVGA(path))==raster);
    },"Lattice.HC did not display the expected controls and drawing");
  };
  // The controls can appear before the old terminal pixels leave the screen.
  constexpr uint64_t stock_idle=0x1B446204245E1DD5;
  wait_controls("lattice-idle","Layer:5 Speed:0","Width:0",stock_idle);
  for (int i=0;i<6;++i)
    test.key("shift-equal");
  for (int i=0;i<5;++i)
    test.key("up");
  test.key("right");
  test.key("7");
  wait_controls("lattice-active","Layer:7 Speed:10","Width:6");

  const auto preview=trail_hash(ReadVGA(test.dir/"lattice-active.ppm"));
  test.key("spc");
  test.wait([&](const auto &) {
    return trail_hash(CaptureDemoVGA(test,"lattice-step"))!=preview;
  },"Lattice.HC did not draw a trail after Space");
  const auto before=ReadPhysical<1>(vm,updates)[0];
  const auto start=Clock::now();
  std::this_thread::sleep_for(2s);
  const auto frames=ReadPhysical<1>(vm,updates)[0]-before;
  const auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
  Check(frames!=0,"The window manager did not redraw Lattice.HC");
  const auto trail=trail_hash(CaptureDemoVGA(test,"lattice-trail"));

  test.move_pointer(270,200,mouse,0);
  test.pointer_button(true,mouse);
  test.pointer_button(false,mouse);
  test.wait([&](const auto &) {
    return trail_hash(CaptureDemoVGA(test,"lattice-place"))!=trail;
  },"Lattice.HC did not move the turtle to the left click");
  const auto placed=trail_hash(ReadVGA(test.dir/"lattice-place.ppm"));
  test.move_pointer(300,230,mouse,0);
  test.pointer_button(true,mouse,true);
  test.move_pointer(324,246,mouse,0);
  test.pointer_button(false,mouse,true);
  test.wait([&](const auto &) {
    return trail_hash(CaptureDemoVGA(test,"lattice-aim"))!=placed;
  },"Lattice.HC did not aim the turtle with the right drag");
  const auto aimed=trail_hash(ReadVGA(test.dir/"lattice-aim.ppm"));
  constexpr uint64_t stock_preview=0x3172AE953D0F1270,stock_trail=0x135C09E640364D3A,
                     stock_placed=0xA29DE2C42A50DD45,stock_aimed=0x59557FE24322D6FD;
  Check(preview==stock_preview && trail==stock_trail && placed==stock_placed &&
            aimed==stock_aimed,"Lattice.HC drawing differs from stock TempleOS");

  test.key("ret");
  wait_controls("lattice-reset","Layer:5 Speed:0","Width:0",stock_idle);
  test.key("esc");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,draw)[0]==original &&
           ReadPhysical<1>(vm,menu)[0]==original_menu;
  },"Lattice.HC did not restore its draw callback and menu");
  test.wait_text("T:/Demo/Graphics>");
  std::cout<<"Lattice.HC matched five stock rasters and restored the idle frame, "<<frames/elapsed
           <<" window updates/s while drawing\n";
}

static void VerifyCommonAncestor(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup("MsSet(320,240);ms.show=FALSE;Seed(12345);");
  test.enter_setup("I64*tree_busy=&sys_semas["+
                   std::to_string(SEMA_REFRESH_IN_PROGRESS)+"];");
  test.enter_setup(R"("TREEADDR %X %X %X\n",&winmgr.updates,tree_busy,&Fs->scroll_x;)");
  const auto [updates,busy,scroll]=test.addresses("TREEADDR ");
  test.cmd(R"(ExeFile("::/Demo/Graphics/CommonAncestor.HC");)");
  test.wait_text("PRESS A KEY");

  const auto before=CaptureDemoVGA(test,"tree-before-pan");
  const auto origin=ReadPhysical<2>(vm,scroll);
  KeyboardKey(vm,"ctrl",true);
  std::this_thread::sleep_for(125ms);
  MouseButton(vm,"left",true);
  std::this_thread::sleep_for(125ms);
  MouseMove(vm,98,70);
  std::this_thread::sleep_for(350ms);
  MouseButton(vm,"left",false);
  KeyboardKey(vm,"ctrl",false);
  const auto after=CaptureDemoVGA(test,"tree-after-pan");
  Check(before!=after && origin!=ReadPhysical<2>(vm,scroll),
        "CommonAncestor did not respond to window pan");

  const auto first=ReadPhysical<1>(vm,updates)[0];
  const auto start=Clock::now();
  unsigned samples=0,refreshing=0;
  while (Clock::now()<start+1500ms) {
    refreshing+=ReadPhysical<1>(vm,busy)[0]&1;
    std::this_thread::sleep_for(std::chrono::milliseconds(7+samples%13));
    samples++;
  }
  const auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
  const auto frames=ReadPhysical<1>(vm,updates)[0]-first;
  Check(frames,"CommonAncestor stalled the window manager");
  std::cout << "CommonAncestor " << frames/elapsed << " window updates/s, "
            << refreshing << '/' << samples << " samples during refresh\n";
  test.key("q");
  test.wait_text("T:/Home>");
}

static void VerifyRotateTank(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  const auto source=FileRead("Demo/Graphics/RotateTank.HC");
  const std::string name=test.reference ? "RotateTank.HC.Z" : "RotateTank.HC";
  test.enter_setup("I64 tank_len;");
  test.enter_setup("U8 *tank_src=FileRead(\""+name+"\",&tank_len);");
  test.enter_setup(R"("TANK %X %X %X\n",tank_src,&tank_len,&winmgr.updates;)");
  const auto [file,len,updates]=test.addresses("TANK ",{1,8,8});
  const auto size=ReadPhysical<1>(vm,len)[0];
  Check(size>0 && size<=64*1024 && test.in_memory(file,size),
        "Invalid RotateTank source in guest memory");
  Check(CaptureCompilerMemory(vm,test.dir/"rotate-tank-source.bin",file,size)==source,
        "Guest RotateTank source differs from the pinned file");
  test.enter_setup("Free(tank_src);");
  // Count completed demo frames, not unrelated window-manager updates.
  const bool frame_profile=std::getenv("TANK_FRAME_PROFILE")!=nullptr;
  const bool frame_bench=frame_profile || std::getenv("TANK_FRAME_BENCH");
  test.enter_setup("I64 tank_rendered=0;");
  test.enter_setup("U0 (*tank_refresh)(I64 cnt,Bool force);");
  test.enter_setup("tank_refresh=&Refresh;");
  uint64_t frame_result=0,rendered=0;
  if (frame_bench) {
    test.enter_setup(frame_profile ? "Bool frame_profile=TRUE;" :
                                     "Bool frame_profile=FALSE;");
    test.upload(fs::absolute("Linux/Fixtures/WindowRefreshBench.HC"),true);
    const auto counters=test.addresses("TANKBENCH ",{16,8,1});
    frame_result=counters[0];
    rendered=counters[1];
    test.cmd(R"(U8 *tank_time_def=MStrPrint("%cdefine tS TankPoseTime\n",35);)");
    test.cmd("ExePutS(tank_time_def);Free(tank_time_def);");
  } else {
    test.enter_setup("U0 TankRefresh(){tank_refresh(1,FALSE);tank_rendered++;}");
    test.enter_setup(R"("  TANKCOUNT %X %X %X\n",&tank_rendered,&winmgr.updates,Fs;)");
    rendered=test.addresses("TANKCOUNT ")[0];
  }
  test.enter_setup(R"(U8 *tank_def=MStrPrint("%cdefine Refresh TankRefresh\n",35);)");
  test.enter_setup("ExePutS(tank_def);Free(tank_def);");
  test.enter_setup("ExeFile(\""+name+"\");");

  auto sample=[&](const char *label) {
    const auto rgb=CaptureDemoVGA(test,label);
    uint64_t hash=14695981039346656037ULL;
    unsigned colored=0;
    for (size_t y=154;y<334;y++)
      for (size_t x=234;x<414;x++) {
        const auto i=(y*640+x)*3;
        auto r=rgb[i],g=rgb[i+1],b=rgb[i+2];
        colored+=r!=g || g!=b;
        hash=(hash^r)*1099511628211ULL;
        hash=(hash^g)*1099511628211ULL;
        hash=(hash^b)*1099511628211ULL;
      }
    return std::pair{hash,colored};
  };
  uint64_t first=0;
  test.wait([&](const auto &cells) {
    const auto output=test.visible(cells);
    if (output.find("Compiler Parse Error")!=std::string::npos ||
        output.find("Except:Compiler")!=std::string::npos)
      throw std::runtime_error("RotateTank failed to compile\n"+output);
    const auto [hash,colored]=sample("rotate-tank-first");
    first=hash;
    return colored>100;
  },"RotateTank did not draw its mesh");
  const auto frames=ReadPhysical<1>(vm,updates)[0];
  const auto rendered_before=ReadPhysical<1>(vm,rendered)[0];
  const auto start=Clock::now();
  unsigned changed=0;
  for (unsigned i=1;i<=8;i++) {
    std::this_thread::sleep_until(start+i*250ms);
    const auto [hash,colored]=sample("rotate-tank-moving");
    if (colored>100 && hash!=first) {
      changed++;
      first=hash;
    }
  }
  const auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
  const auto count=ReadPhysical<1>(vm,updates)[0]-frames;
  const auto completed=ReadPhysical<1>(vm,rendered)[0]-rendered_before;
  Check(changed>=3,"RotateTank did not show a moving mesh across the samples");
  Check(completed>0,"RotateTank did not complete a measured frame");
  std::cout << "RotateTank showed " << changed
            << " changed mesh samples, " << completed/elapsed
            << " completed demo frames/s, " << count/elapsed
            << " window updates/s\n";

  if (frame_bench) {
    vm.ResetDeadline(180s);
    test.wait([&](const auto &) {
      return ReadPhysical<1>(vm,rendered)[0]>=136;
    },"RotateTank did not finish the forced refresh sample",1000);
    const auto sample=ReadPhysical<2>(vm,frame_result);
    Check(sample[0]>0 && sample[1]>=128,"Incomplete RotateTank frame measurement");
    std::cout<<"RotateTank 128 complete forced frames in "<<sample[0]
             <<" us ("<<sample[0]/128.0<<" us/frame, "<<sample[1]
             <<" window updates)\n";
  }

  test.key("esc");
  test.wait_text("T:/Demo/Graphics>");
  test.cmd("WinMax;");
  // The stock compiler expands the macro name in an #undef directive.
  if (frame_bench) {
    test.enter_setup("RestoreFrameMacros;");
    test.wait_text("TANKUNDEF 1");
    test.wait_text("TANKTIMEUNDEF 1");
  } else {
    // Refresh still names the frame counter. Use the saved routine for
    // the screen update until the original symbol is visible again.
    test.raw_cmd(R"(CHash *tank_macro=HashSingleTableFind("Refresh",Fs->hash_table,HTT_DEFINE_STR);)");
    test.raw_cmd("tank_refresh(2,FALSE);if(tank_macro)\"TANKUNDEF %d\\n\",HashRemDel(tank_macro,Fs->hash_table);");
    test.wait_text("TANKUNDEF 1");
  }
  test.cmd(R"("  TANKRESTORE %d\n",&Refresh==tank_refresh;)");
  test.wait_text("TANKRESTORE 1");
  test.enter_setup(R"("  Tank result %d\n",6*7;)");
  test.wait_text("Tank result 42");
  if (frame_profile) {
    test.cmd(R"("  TANKFPF %X %X %X\n",pf_array,&pf_buf_in_ptr,Fs;)");
    const auto samples=test.addresses("TANKFPF ",{1,8,1});
    const auto count=ReadPhysical<1>(vm,samples[1])[0];
    Check(count && count<1000000,"Missing complete frame profiler samples");
    CaptureCompilerMemory(vm,test.dir/"tank-frame-profile.bin",samples[0],count*8);
    std::cout<<"Profiled "<<count<<" complete frame instruction samples\n";
  }

  vm.ResetDeadline(180s);
  test.enter_setup("CDoc *tank_doc=DocRead(\""+name+"\");");
  test.enter_setup("CDocBin *tank_bin=tank_doc->bin_head.next;");
  test.enter_setup("CDC *tank_dc=DCNew(200,200);DCDepthBufAlloc(tank_dc);");
  test.enter_setup("tank_dc->flags|=DCF_TRANSFORMATION;");
  test.enter_setup("tank_dc->x=100;tank_dc->y=100;");
  test.enter_setup("tank_dc->z=GR_Z_ALL;");
  // A long command scrolls the stock terminal past the start of its reply.
  test.enter_setup("CDC *tfd=tank_dc;U8 *tfb=tank_bin->data;");
  constexpr size_t pixels=200*200,depth_bytes=pixels*sizeof(int32_t);
  constexpr std::array<uint64_t,2> color_hash{0x6d02bd401a9d31f5,0xede5655b2f903dc9};
  constexpr std::array<uint64_t,2> depth_hash{0x7487ff9ff8b33f45,0x9e90947ef4f0f3ee};
  auto hash=[](const Bytes &data) {
    uint64_t result=14695981039346656037ULL;
    for (auto byte:data)
      result=(result^byte)*1099511628211ULL;
    return result;
  };
  for (size_t frame=0;frame<color_hash.size();frame++) {
    test.enter_setup("DCFill(tank_dc,TRANSPARENT);DCDepthBufRst(tank_dc);");
    test.enter_setup("Mat4x4IdentEqu(tank_dc->r);");
    if (frame) {
      test.enter_setup("Mat4x4RotX(tank_dc->r,0.25);");
      test.enter_setup("Mat4x4RotY(tank_dc->r,1.0);");
      test.enter_setup("Mat4x4RotZ(tank_dc->r,-0.5);");
    }
    test.enter_setup("Mat4x4Scale(tank_dc->r,0.75);");
    test.enter_setup("DCMat4x4Set(tank_dc,tank_dc->r);");
    test.enter_setup("Seed(0x76543210);Sprite3(tank_dc,0,0,0,tank_bin->data);");
    const auto tag="TANKFRAME"+std::to_string(frame)+" ";
    test.enter_setup("\"  "+tag+"%X %X %X\\n\",tfd->body,tfd->depth_buf,tfb;");
    const auto addr=test.addresses(tag,{pixels,depth_bytes,1});
    const auto raster=CaptureCompilerMemory(vm,test.dir/("tank-color-"+std::to_string(frame)+".bin"),
                                             addr[0],pixels);
    const auto z=CaptureCompilerMemory(vm,test.dir/("tank-depth-"+std::to_string(frame)+".bin"),
                                        addr[1],depth_bytes);
    Check(hash(raster)==color_hash[frame],"RotateTank color differs from the seeded DVD pose");
    Check(hash(z)==depth_hash[frame],"RotateTank depth differs from the seeded DVD pose");
  }
  std::cout << "RotateTank matched both seeded DVD poses in color and depth\n";
  if (frame_bench) {
    // The forced-frame mode measures the original animation; the normal test
    // retains the isolated mesh and buffer-fill regressions below.
    test.enter_setup("DCDel(tank_dc);DocDel(tank_doc);");
    return;
  }
  test.enter_setup("I64 tank_mesh_us;");
  test.cmd("U0 TankMeshTime() {I64 i;F64 start=tS;"
           "for(i=0;i<64;i++){DCFill(tank_dc,TRANSPARENT);DCDepthBufRst(tank_dc);"
           "Seed(0x76543210);Sprite3(tank_dc,0,0,0,tank_bin->data);}"
           "tank_mesh_us=ToI64(1000000*(tS-start));}");
  test.enter_setup("TankMeshTime;");
  test.cmd(R"("TANKTIME %X %X %X\n",&tank_mesh_us,tank_dc->body,tank_dc->depth_buf;)");
  const auto timed=test.addresses("TANKTIME ",{8,pixels,depth_bytes});
  const auto timed_color=CaptureCompilerMemory(vm,test.dir/"tank-timed-color.bin",timed[1],pixels);
  const auto timed_depth=CaptureCompilerMemory(vm,test.dir/"tank-timed-depth.bin",timed[2],depth_bytes);
  Check(hash(timed_color)==color_hash[1] && hash(timed_depth)==depth_hash[1],
        "RotateTank repeated mesh rendering differs from the seeded DVD pose");
  std::cout << "Rendered 64 seeded mesh frames in " << ReadPhysical<1>(vm,timed[0])[0] << " us\n";
  if (std::getenv("TANK_PROFILE")) {
    // Stop sampling before returning to the terminal. ProfRep still reports
    // the retained samples, with its normal inactive-profiler notice.
    test.cmd("U0 TankProfile(){I64 i;Prof(0);for(i=0;i<16;i++)TankMeshTime;LBtr(&pf_prof_active,0);}");
    test.cmd(R"(TankProfile;"Tank profile %d DONE\n",pf_buf_in_ptr;)");
    test.wait([&](const auto &cells) {
      return std::regex_search(test.visible(cells),std::regex(R"(Tank profile [0-9]+ DONE)"));
    },"Missing tank profile completion",1600);
    test.cmd(R"("TANKPF %X %X %X\n",pf_array,&pf_buf_in_ptr,&GrHLine;)");
    const auto samples=test.addresses("TANKPF ",{1,8,1});
    const auto count=ReadPhysical<1>(vm,samples[1])[0];
    Check(count && count<1000000,"Missing tank profiler samples");
    CaptureCompilerMemory(vm,test.dir/"tank-profile.bin",samples[0],count*8);
    std::cout<<"Profiled "<<count<<" instruction samples; GrHLine @ "<<std::hex<<samples[2]<<std::dec<<'\n';
    test.enter_setup("CDoc *pdoc=DocNew,*psave=Fs->put_doc;");
    test.enter_setup("Fs->put_doc=pdoc;ProfRep(2);Fs->put_doc=psave;");
    test.enter_setup("I64 dsz;U8 *dout;");
    std::cout<<test.save_diagnostic("tank-profile.txt",false,"pdoc","TPDOC ")<<'\n';
    test.enter_setup("DocDel(pdoc);");
  }
  test.enter_setup("DCDel(tank_dc);DocDel(tank_doc);");

  vm.ResetDeadline(180s);
  test.enter_setup("CDC *dz=DCNew(637,480);DCDepthBufAlloc(dz);");
  test.enter_setup("U8 *tank_fill=MAlloc(80);I64 tank_bad=0;");
  test.cmd("U0 TankCheckBytes(I64 n){I64 i,v;for(i=0;i<80;i++){v=0xA5;"
           "if(i>=1 && i<=n)v=0x34;if(tank_fill[i]!=v)tank_bad++;}}");
  test.cmd("U0 TankFillProbe(){I64 n,i;for(n=0;n<70;n++){"
           "for(i=0;i<80;i++)tank_fill[i]=0xA5;"
           "if(MemSetU8(tank_fill+1,0x1234,n)!=tank_fill+1+n)tank_bad++;"
           "TankCheckBytes(n);}}");
  test.enter_setup("TankFillProbe;");
  test.enter_setup(R"("TANKBAD %d\n",tank_bad;)");
  test.wait_text_at_column("TANKBAD 0 ",1);
  test.enter_setup("Free(tank_fill);I64 tank_fill_us;");
  test.cmd("U0 TankFillTime(){I64 i;F64 start=tS;for(i=0;i<256;i++)DCFill(dz,i);"
           "tank_fill_us=ToI64(1000000*(tS-start));}");
  test.enter_setup("TankFillTime;");
  test.enter_setup(R"("TANKFB %X %X %X\n",dz->body,&tank_fill_us,dz;)");
  const auto fill=test.addresses("TANKFB ",{640*480,8,sizeof(CDC)});
  const auto filled=CaptureCompilerMemory(vm,test.dir/"tank-fill.bin",fill[0],640*480);
  Check(std::all_of(filled.begin(),filled.end(),[](auto b){return b==255;}),
        "Color fill missed a pixel or padding");
  std::cout << "Filled 256 padded color buffers in "
            << ReadPhysical<1>(vm,fill[1])[0] << " us\n";
  test.enter_setup("dz->depth_buf[0]=dz->depth_buf[639]=dz->depth_buf[307199]=0;");
  test.enter_setup("I64 tank_us;");
  test.cmd("U0 TankDepthTime() {I64 i;F64 start=tS;"
           "for(i=0;i<256;i++)DCDepthBufRst(dz);"
           "tank_us=ToI64(1000000*(tS-start));}");
  test.enter_setup(R"(TankDepthTime;"TANKZ %X %X %X\n",dz->depth_buf,&tank_us,dz;)");
  constexpr size_t reset_bytes=640*480*sizeof(int32_t);
  const auto reset=test.addresses("TANKZ ",{reset_bytes,8,sizeof(CDC)});
  const auto z=CaptureCompilerMemory(vm,test.dir/"tank-reset.bin",reset[0],reset_bytes);
  for (size_t i=0;i<z.size();i+=4)
    Check(ReadLE(z,i,4)==0x7FFFFFFF,"Depth reset missed a pixel or padding");
  std::cout << "Reset 256 padded depth buffers in "
            << ReadPhysical<1>(vm,reset[1])[0] << " us\n";
  test.enter_setup("dz->height=1;dz->width_internal=637;");
  test.enter_setup("dz->depth_buf[636]=0;dz->depth_buf[637]=17;");
  test.enter_setup(R"(DCDepthBufRst(dz);"Tank odd %d\n",42;)");
  test.wait_text_at_column("Tank odd 42 ",1);
  const auto tail=ReadPhysical<2>(vm,reset[0]+636*4,'w');
  Check(tail[0]==0x7FFFFFFF && tail[1]==17,"Depth reset crossed an odd-sized row");
  test.enter_setup("DCDel(dz);");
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
