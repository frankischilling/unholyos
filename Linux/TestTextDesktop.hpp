#pragma once

static void VerifyTextDesktop(CMonitor &vm,const fs::path &dir,
                              std::string_view prompt,bool reference=false)
{
  const std::string boot;
  CCharacterGraphicsTest input{.vm=vm,.dir=dir,.boot=boot,
                               .reference=reference,.tic=false,.breaks=false,
                               .screen_capture=false,.spline=false,.flood_fill=false,
                               .blot=false,.sprite_flood=false,.music_demo=false,
                               .text_probes={},.module_files={},.memory_limit=0,
                               .startup_output={},.stock=CStockStartup::None,
                               .desktop=CDesktopTest::None};
  const auto path=dir/"vga-text.bin";
  constexpr size_t cols=80,rows=25;
  auto wait=[&](std::string_view marker) {
    const auto end=Clock::now()+45s;
    std::string screen;
    do {
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":753664,"size":4000,"filename":")"+
                 path.string()+R"("}})");
      auto cells=FileRead(path);
      Check(cells.size()==cols*rows*2,"Incomplete VGA text memory");
      screen.clear();
      for (size_t i=0;i<cols*rows;i++) {
        const auto ch=cells[2*i];
        screen+=ch>=32 && ch<127 ? char(ch) : ' ';
        if (i%cols==cols-1)
          screen+='\n';
      }
      if (screen.find(marker)!=std::string::npos)
        return cells;
      std::this_thread::sleep_for(80ms);
    } while (Clock::now()<end);
    throw std::runtime_error("Missing VGA text: "+std::string(marker)+"\n"+screen);
  };

  vm.ResetDeadline(150s);
  if (reference) {
    wait("Install onto hard drive");
    vm.Hmp("mouse_move -220 -95");
    std::this_thread::sleep_for(150ms);
    vm.Hmp("mouse_button 1");
    std::this_thread::sleep_for(80ms);
    vm.Hmp("mouse_button 0");
    input.key("n",150ms,200ms);
    wait("Take Tour(y or n)?");
    input.key("n",150ms,200ms);
    wait("Take Tour(y or n)? NO");
  }
  wait(prompt);
  if (reference) {
    input.cmd("while(!Bt(&sys_run_level,RLf_AUTO_COMPLETE))Yield;TaskWait(adam_task);"
              "WinToTop;\"Text session %s\\n\",\"ready\";");
    wait("Text session ready");
  }
  input.cmd("WinBorder(ON);WinMax;AutoComplete(0);ms.show=FALSE;");
  input.cmd(R"("Text geometry %d %d %d %d %d %d\n",TEXT_COLS,TEXT_ROWS,Fs->win_left,Fs->win_top,Fs->win_right,Fs->win_bottom;)");
  const auto cells=wait("Text geometry 80 25 1 2 78 23");
  auto glyph=[&](size_t x,size_t y) { return cells[2*(y*cols+x)]; };
  Check(glyph(0,1)==0xC9 && glyph(79,1)==0xBB &&
        glyph(0,24)==0xC8 && glyph(79,24)==0xBC,
        "Maximized text window has the wrong VGA border glyphs");
  input.cmd(R"("Text result %d\n",6*7;)");
  wait("Text result 42");
  vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
             (dir/"text-desktop.ppm").string()+R"("}})");
  std::cout<<"VGA text desktop 80x25, CP437 border, HolyC result 42\n";
}

static int TestTextDesktop(const char *qemu,const fs::path &iso,
                           const fs::path &dir,bool reference)
{
  try {
    fs::create_directories(dir);
    CMonitor vm(qemu,iso,dir,"pc","512",false);
    vm.Connect();
    if (!reference)
      vm.Boot(dir/"serial.log");
    VerifyTextDesktop(vm,dir,"T:/Home>",reference);
    vm.Quit();
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
