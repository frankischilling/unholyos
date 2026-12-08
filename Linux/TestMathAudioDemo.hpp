#pragma once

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
