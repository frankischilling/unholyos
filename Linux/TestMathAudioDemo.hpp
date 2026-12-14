#pragma once

static void VerifyKeyboardSoundDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.cmd(R"("SKEY %X %X %X\n",&scrncast.ona,Fs,Fs;)");
  const auto ona=test.addresses("SKEY ",{1,1,1})[0];
  const auto note=[&] {return ReadPhysical<1>(test.vm,ona,'b')[0];};
  const auto wait_note=[&](unsigned expected) {
    test.wait([&](const auto &) {return note()==expected;},
              "Unexpected PC speaker note");
  };
  auto run=[&](std::string file) {
    if (test.reference)
      file+=".Z";
    test.cmd("DocClear(,1);");
    test.cmd("try ExeFile(\"T:/Demo/Snd/"+file+"\");catch Fs->catch_except=1;");
  };

  run("ASCIIOrgan.HC");
  test.wait_text("Press keys to make snds");
  test.key("a");
  wait_note(70);
  test.key("z");
  wait_note(95);
  test.key("esc");
  wait_note(0);
  test.cmd(R"("Organ done %d\n",6*7;)");
  test.wait_text_at_column("Organ done 42",1);

  run("MorseCode.HC");
  test.wait_text("Down:");
  // MorseWaitKey measures the time between guest messages. Queue both
  // edges of the dot together and start timing the dash after Snd(74).
  KeyboardEvents(test.vm,KeyboardEvent("a",true)+","+KeyboardEvent("a",false));
  test.wait_text(".E ");
  wait_note(0);
  KeyboardKey(test.vm,"a",true);
  wait_note(74);
  std::this_thread::sleep_for(215ms);
  KeyboardKey(test.vm,"a",false);
  test.wait_text("-T ");
  wait_note(0);
  test.key("esc");
  test.cmd(R"("Morse done %d\n",6*7;)");
  test.wait_text_at_column("Morse done 42",1);
  Check(!note(),"MorseCode left the PC speaker playing");

  test.cmd(R"("FOWL %X %X %X\n",&Fs->draw_it,&Fs->song_task,&winmgr.updates;)");
  const auto [draw,song,updates]=test.addresses("FOWL ");
  const auto old_draw=ReadPhysical<1>(test.vm,draw)[0];
  const auto old_song=ReadPhysical<1>(test.vm,song)[0];
  run("WaterFowl.HC");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,draw)[0]!=old_draw &&
           ReadPhysical<1>(test.vm,song)[0]!=old_song;
  },"WaterFowl did not install its drawing callback and song task");
  wait_note(67);
  const auto before=ReadPhysical<1>(test.vm,updates)[0];
  const auto start=Clock::now();
  std::this_thread::sleep_for(2s);
  const auto sampled=ReadPhysical<1>(test.vm,updates)[0]-before;
  const std::chrono::duration<double> elapsed=Clock::now()-start;
  Check(sampled>0,"WaterFowl did not update the screen");
  std::cout<<"WaterFowl "<<sampled/elapsed.count()<<" window updates/s\n";
  test.snapshot("waterfowl");
  test.key("spc");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,draw)[0]==old_draw &&
           ReadPhysical<1>(test.vm,song)[0]==old_song && !note();
  },"WaterFowl did not restore its drawing callback and stop the song");

  std::cout<<"ASCIIOrgan played both key pitches and MorseCode decoded a dot and dash\n";
}

static void VerifyMathAudioDemo(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  EnterGraphicsDemo(test);
  if (test.reference) {
    test.upload(fs::absolute("Demo/Graphics/MathAudioDemo.HC"),false,false);
    test.cmd(R"(ExePutS(cgprobe);Free(cgprobe);"Waveforms returned %d\n",6*7;)");
  } else
    test.cmd(R"(ExeFile("MathAudioDemo.HC");"Waveforms returned %d\n",6*7;)");

  constexpr const char *labels[]{"Sin","Saw","FullSaw","Cos","Caw","FullCaw",
                                  "Sin","Tri","FullTri"};
  constexpr unsigned colors[]{RED,BLUE,GREEN};
  // FNV-1a of each curve's color mask in the stock DVD capture.
  constexpr uint64_t shape[]{
      0xDDCD57CDAC0B20ADULL,0xB7F16491DD34B365ULL,0x3F9DF2E5E982CAD0ULL,
      0x084D31920FE6F321ULL,0x1ED676B23E8B5C93ULL,0x86DAC5545B1E4200ULL,
      0xDDCD57CDAC0B20ADULL,0xCB9F6202C1734B37ULL,0x54852AA486DB56E5ULL};
  for (size_t phase=0;phase<std::size(labels);phase++) {
    const auto label=std::string(labels[phase]);
    const auto name="waveform-"+std::to_string(phase+1);
    test.wait([&](const auto &cells) {
      const auto terminal=test.visible(cells);
      if (terminal.find(label+" ")==std::string::npos)
        return false;
      const auto frame=CaptureDemoVGA(test,name.c_str());
      const auto &color=vga_colors[colors[phase%3]];
      uint64_t hash=14695981039346656037ULL;
      for (size_t y=140;y<295;y++)
        for (size_t x=120;x<520;x++) {
          const auto pos=3*(y*640+x);
          const bool pixel=std::equal(color.begin(),color.end(),frame.begin()+pos);
          hash=(hash^pixel)*1099511628211ULL;
        }
      return hash==shape[phase];
    },("MathAudioDemo waveform differs for "+label).c_str());
    test.key("x");
  }
  test.wait_text("Waveforms returned 42");
  std::cout<<"MathAudioDemo matched all nine waveform crops and returned to the prompt\n";
}
