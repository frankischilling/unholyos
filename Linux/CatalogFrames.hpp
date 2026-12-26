#pragma once

#include "CatalogInput.hpp"

#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>

struct CCatalogFrame {
  uint64_t address=0,tick=0,updates=0,state=0,hook=0,motion=0;
  std::string status;
  Bytes rgb;
};

static std::array<CCatalogFrame,2> CatalogFrames(const fs::path &dir)
{
  using namespace std::chrono;
  const auto deadline=steady_clock::now()+70s+seconds(CatalogSeconds());
  std::array<CCatalogFrame,2> frames;
  while (steady_clock::now()<deadline) {
    std::ifstream log(dir/"serial.log",std::ios::binary);
    std::string line;
    size_t count=0;
    while (std::getline(log,line) && !log.eof()) {
      if (line.starts_with("VM FAILED"))
        throw std::runtime_error(line);
      if (!line.starts_with("VM FRAME "))
        continue;
      std::istringstream record(line.substr(9));
      size_t index;
      Check((record>>index) && index==count && index<frames.size(),
            "Unexpected catalog frame number");
      auto &f=frames[index];
      Check(bool(record>>std::hex>>f.address>>f.tick>>f.updates>>f.state>>f.hook>>f.motion),
            "Truncated catalog frame record");
      if (++count==frames.size())
        return frames;
    }
    std::this_thread::sleep_for(200ms);
  }
  throw std::runtime_error("Timed out waiting for both catalog frames");
}

template<class Read>
static void CatalogReadFrame(CCatalogFrame &f,const fs::path &name,bool fish,Read &read)
{
  constexpr size_t pixels=640*480,cells=80*60;
  const auto data=read(f.address,pixels+cells+16*8);
  Check(data.size()==pixels+cells+16*8,"Truncated catalog frame");
  std::string text;
  for (size_t i=0;i<cells;i++) {
    auto c=data[pixels+i];
    text+=c>=32 && c<=126 ? char(c) : ' ';
    if (i%80==79)
      text+='\n';
  }
  std::ofstream screen(name.string()+".txt",std::ios::binary);
  screen<<text;
  screen.close();
  Check(bool(screen),"Cannot save the catalog screen");
  f.rgb.resize(3*pixels);
  for (size_t i=0;i<pixels;i++) {
    // GrPaletteGet returns sixteen CBGR48 records, in B,G,R order.
    const auto color=pixels+cells+8*(data[i]&15);
    for (size_t j=0;j<3;j++)
      f.rgb[3*i+j]=data[color+5-2*j];
  }
  std::ofstream ppm(name.string()+".ppm",std::ios::binary);
  ppm<<"P6\n640 480\n255\n";
  ppm.write(reinterpret_cast<const char *>(f.rgb.data()),f.rgb.size());
  ppm.close();
  Check(bool(ppm),"Cannot save the catalog image");
  CatalogCheckScreen(text);
  switch (f.state) {
    case 0:f.status=CatalogPrompt(text) ? "returned" : "screen";break;
    case 1:throw std::runtime_error("Program still has a popup or lost focus");
    case 2:f.status=fish ? "wallpaper" : "control";break;
    case 3:f.status="draw";break;
    case 4:f.status="settings";break;
    case 5:f.status="returned";break;
    default:throw std::runtime_error("Invalid catalog frame state");
  }
}

template<class Read>
static void CatalogSample(const fs::path &dir,const fs::path &guest,const std::string &file,Read read)
{
  auto [a,b]=CatalogFrames(guest);
  const bool fish=file=="Demo/Graphics/WallPaperFish";
  CatalogReadFrame(a,dir/"first",fish,read);
  CatalogReadFrame(b,dir/"last",fish,read);
  Check(a.address!=b.address && b.tick>a.tick && b.updates>a.updates,
        "Window updates stopped");
  if (fish || file=="Demo/Graphics/WallPaperCtrl")
    Check(a.state==2 && b.state==2 && a.hook && a.hook==b.hook,"Desktop hook changed");
  if (file=="Demo/Graphics/WallPaperCtrl") {
    // V5.03 gr.dc2 with the two sliders at 29 and 24. The QEMU test
    // reads the VGA output, which has a different palette conversion.
    for (auto *f:{&a,&b}) {
      const size_t x=f->motion%640,y=f->motion/640;
      Check(x>224 && x<=564 && y>=9 && y<=409,"Slider is outside the desktop");
      uint64_t hash=14695981039346656037ULL;
      for (size_t row=y;row<y+70;row++) {
        const auto start=(row*640+x)*3;
        for (size_t i=start;i<start+62*3;i++)
          hash=(hash^f->rgb[i])*1099511628211ULL;
      }
      Check(hash==0xE2A8BBD5F479DF51ULL,"Slider pixels differ from TempleOS");
    }
  }
  const auto changed=CatalogDelta(a.rgb,b.rgb);
  if (fish)
    Check(a.motion!=b.motion && changed,"No visible wallpaper motion");
  const auto status=a.status==b.status ? b.status : a.status+"-"+b.status;
  const auto updates=b.updates-a.updates;
  const double elapsed=(b.tick-a.tick)/1000000.;
  std::ofstream sample(dir/"sample.tsv");
  sample<<file<<".HC\t"<<status<<'\t'<<changed<<'\t'<<updates<<'\t'<<elapsed<<'\n';
  sample.close();
  Check(bool(sample),"Cannot write the catalog record");
  std::cout<<"Catalog "<<file<<".HC "<<status<<" "<<changed<<" changed pixels "
           <<updates<<" window updates in "<<elapsed<<" guest seconds\n";
}
