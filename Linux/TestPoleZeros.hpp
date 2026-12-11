#pragma once

static void VerifyPoleZeros(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  constexpr size_t width=640,height=480,bytes=width*height;
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"("POLE %X %X %X\n",gr.dc->body,Fs,&winmgr.updates;)");
  const auto [canvas,task,updates]=test.addresses("POLE ",{bytes,sizeof(CTask),8});
  test.enter_setup(R"("PMOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("PMOUSE ",{16,1,1});
  test.enter_setup(R"(Cd("T:/Demo/Graphics");)");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(test.reference ? R"(ExeFile("PoleZeros.HC.Z");)" :
                                    R"(ExeFile("PoleZeros.HC");)");
  test.wait_text("Drag the poles and zeros with left mouse.");
  const auto okay=test.visible(test.wait_text("OKAY")).find("OKAY")+2;
  test.move_pointer((okay%81)*8+4,(okay/81)*8+4,mouse);
  const auto start=Clock::now();
  test.pointer_button(true,mouse);
  test.pointer_button(false,mouse);

  const auto geometry=task+offsetof(CTask,pix_left);
  auto axis=[&] {
    const auto [left,right,w,top,bottom,h]=ReadPhysical<6>(vm,geometry);
    Check(w && h && right<width && bottom<height,"Invalid PoleZeros task geometry");
    return canvas+(top+20)*width+left+w/2;
  };
  auto wait_plot=[&](const char *name,Clock::time_point begin,uint64_t marker,
                     uint64_t expected) {
    // Poll the raster directly while the guest is rendering the plot.
    const auto deadline=Clock::now()+35s;
    while (ReadPhysical<1>(vm,axis(),'b')[0]!=15) {
      if (Clock::now()>=deadline)
        throw std::runtime_error(std::string("PoleZeros did not finish drawing ")+
                                 name+" axes");
      std::this_thread::sleep_for(100ms);
    }
    const auto elapsed=std::chrono::duration<double>(Clock::now()-begin).count();
    const auto frame=ReadPhysical<1>(vm,updates)[0];
    test.wait([&](const auto &) {return ReadPhysical<1>(vm,updates)[0]-frame>=2;},
              "PoleZeros plot did not reach VGA");
    const auto file=test.dir/(std::string(name)+".raster");
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
               std::to_string(canvas)+R"(,"size":307200,"filename":")"+
               file.string()+R"("}})");
    const auto pixels=FileRead(file);
    Check(pixels.size()==bytes,"Incomplete PoleZeros canvas");
    uint64_t hash=14695981039346656037ULL;
    for (const auto pixel:pixels)
      hash=(hash^pixel)*1099511628211ULL;
    const auto display=CaptureDemoVGA(test,name);
    const auto offset=3*(marker-canvas);
    Check(display[offset]==255 && !display[offset+1] && !display[offset+2],
          "PoleZeros red pixels did not reach VGA");
    std::cout<<name<<" in "<<elapsed<<" s\n";
    Check(hash==expected,"PoleZeros canvas differs from the stock DVD");
  };
  wait_plot("pole-magnitude",start,axis(),0x55925552EC92A66CULL);

  const auto [left,right,w,top,bottom,h]=ReadPhysical<6>(vm,geometry);
  test.move_pointer(left+w/2,top+h/2,mouse);
  auto right_click=[&](bool down) {
    const auto begin=Clock::now();
    MouseButton(vm,"right",down);
    test.wait([&](const auto &) {
      return bool(ReadPhysical<1>(vm,mouse[2],'b')[0])==down &&
             ReadPhysical<1>(vm,axis(),'b')[0]!=15;
    },"PoleZeros did not start redrawing after a right mouse event");
    return begin;
  };
  wait_plot("pole-phase",right_click(true),axis(),0x50074FC509C7DA36ULL);
  wait_plot("pole-released",right_click(false),axis(),0x09DD3F6D2F4DEF44ULL);

  const uint64_t zero_x=left+w/2+10,zero_y=top+h/2;
  constexpr uint64_t dx=36,dy=24;
  const auto moved=canvas+(zero_y+dy-2)*width+zero_x+dx-2;
  test.move_pointer(zero_x,zero_y,mouse,0);
  test.pointer_button(true,mouse);
  test.move_pointer(zero_x+dx,zero_y+dy,mouse,0);
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,moved,'b')[0]==15;},
            "PoleZeros did not draw the dragged zero",500);
  const auto release_start=Clock::now();
  MouseButton(vm,"left",false);
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,axis(),'b')[0]!=15;},
            "PoleZeros did not redraw on releasing the zero");
  wait_plot("pole-dragged",release_start,moved,0x1870E3B4612DD3FAULL);

  test.key("esc");
  test.wait([&](const auto &) {return ReadPhysical<1>(vm,axis(),'b')[0]!=15;},
            "PoleZeros did not clear the plot after Escape");
  test.cmd(R"("PoleZeros result %d\n",6*7;)");
  test.wait_text("PoleZeros result 42");
}
