#pragma once

uint64_t *FontStdInit();

static bool BootScreenHas(const fs::path &screen,std::string_view text,
                          uint8_t background=255,size_t columns=80,
                          std::string_view preceding={})
{
  static const uint64_t *const font=FontStdInit();
  std::ifstream file(screen,std::ios::binary);
  std::string magic;
  int width,height,depth;
  if (!(file >> magic >> width >> height >> depth) || magic!="P6" ||
      width!=640 || height!=480 || depth!=255 || file.get()!='\n')
    return false;
  Bytes rgb(width*height*3);
  Check(bool(file.read(reinterpret_cast<char *>(rgb.data()),rgb.size())),
        "Incomplete reference screen capture");
  bool ready=preceding.empty();
  for (int y=0;y<height;y+=8) {
    std::array<uint64_t,80> row{};
    for (int x=0;x<width;x++) {
      for (int dy=0;dy<8;dy++) {
        auto offset=((y+dy)*width+x)*3;
        if (rgb[offset]!=background || rgb[offset+1]!=background ||
            rgb[offset+2]!=background)
          row[x/8]|=uint64_t{1}<<(dy*8+(x&7));
      }
    }
    const auto end=row.begin()+std::min(columns,row.size());
    const auto has=[&](std::string_view marker) {
      return std::search(row.begin(),end,marker.begin(),marker.end(),
          [](uint64_t glyph,unsigned char ch) {return glyph==font[ch];})!=end;
    };
    if (ready && has(text)) return true;
    if (!ready && has(preceding)) ready=true;
  }
  return false;
}

static void AnswerReferenceDVD(CMonitor &vm,const fs::path &dir,bool ram_boot=false,
                               bool optional_tour=false)
{
  // These questions block the terminal before the test can read gr.text_base.
  const auto screen=dir/"reference-startup.ppm";
  auto wait_text=[&](std::string_view text,bool allow_home=false) {
    // During startup the DVD read-ahead window can reach the fault sector.
    // Each of the three timed transfers may take over 23 seconds.
    const auto deadline=Clock::now()+(vm.optical_errors?135s:60s);
    do {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                 screen.string()+R"("}})");
      if (BootScreenHas(screen,text))
        return true;
      if (allow_home && BootScreenHas(screen,"T:/Home>",255,40,"Install onto hard drive"))
        return false;
      std::this_thread::sleep_for(200ms);
    } while (Clock::now()<deadline);
    throw std::runtime_error("Missing TempleOS DVD prompt: "+std::string(text));
  };
  if (!ram_boot) {
    wait_text("Install onto hard drive (y or n)?");
    vm.Hmp("mouse_move -220 0");
    std::this_thread::sleep_for(150ms);
    vm.Hmp("mouse_button 1");
    std::this_thread::sleep_for(80ms);
    vm.Hmp("mouse_button 0");
    vm.Hmp("sendkey n 150");
  }
  if (wait_text("Take Tour(y or n)?",optional_tour)) {
    vm.Hmp("sendkey n 150");
    wait_text("Take Tour(y or n)? NO");
  }
}
