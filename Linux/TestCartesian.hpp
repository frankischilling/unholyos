#pragma once

static void VerifyCartesian(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  constexpr size_t screen_width=640,screen_height=480,bytes=screen_width*screen_height;
  constexpr size_t x=40,y=40,width=400,height=240;
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.enter_setup(R"("CART %X %X %X\n",gr.dc->body,Fs,&winmgr.updates;)");
  const auto [canvas,task,updates]=test.addresses("CART ",{bytes,sizeof(CTask),8});
  test.cmd("WinHorz(5,54);WinVert(5,34);WinToTop;");
  test.wait([&](const auto &) {
    return ReadPhysical<6>(vm,task+offsetof(CTask,pix_left))==
           std::array<uint64_t,6>{x,x+width-1,width,y,y+height-1,height};
  },"Cartesian terminal geometry differs from the reference test");

  auto capture=[&](const char *name) {
    const auto file=test.dir/(std::string(name)+".bin");
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
               std::to_string(canvas)+R"(,"size":307200,"filename":")"+
               file.string()+R"("}})");
    const auto pixels=FileRead(file);
    Check(pixels.size()==bytes,"Incomplete Cartesian canvas");
    return pixels;
  };
  const auto empty=capture("cartesian-empty");
  test.enter_setup(R"(Cd("T:/Demo/Graphics");)");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(test.reference
                       ? R"(ExeFile("Cartesian.HC.Z");)"
                       : R"(ExeFile("Cartesian.HC");)");
  test.wait_text("Enter algebraic equation to graph.");
  test.type("x*0.5",true);
  const auto start=Clock::now();
  vm.Hmp("sendkey ret 35");
  const auto end_pixel=canvas+(y+21)*screen_width+x+398;
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,end_pixel,'b')[0]==BLACK;
  },"Cartesian did not plot the typed equation",500);
  const auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
  const auto frame=ReadPhysical<1>(vm,updates)[0];
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,updates)[0]-frame>=2;},
            "Cartesian plot did not reach VGA");
  const auto drawn=capture("cartesian-plot");
  uint64_t hash=14695981039346656037ULL;
  for (const auto value:drawn)
    hash=(hash^value)*1099511628211ULL;
  Check(hash==0xA941C6DB80A21AE4ULL,"Cartesian canvas differs from the stock DVD");

  const auto rgb=CaptureDemoVGA(test,"cartesian-display");
  auto pixel=[&](size_t sx,size_t sy,unsigned color) {
    const auto &match=vga_colors[color];
    return std::equal(match.begin(),match.end(),rgb.begin()+3*(sy*screen_width+sx));
  };
  Check(pixel(x+398,y+21,BLACK) && pixel(x+width/2,y+30,RED) &&
        pixel(x+30,y+height/2,RED),"Cartesian axes or line did not reach VGA");
  test.key("esc");
  test.wait([&](const auto &) {return capture("cartesian-cleared")==empty;},
            "Cartesian did not clear the plot on exit");
  test.cmd(R"("Cartesian result %d\n",6*7;)");
  test.wait_text("Cartesian result 42");
  std::cout<<"Cartesian drew the stock canvas in "<<elapsed
           <<" s and cleared it on exit\n";
}
