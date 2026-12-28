#pragma once

static void VerifyThinPlotBench(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.type("WinMax;AutoComplete(0);",false);
  test.key("ret");
  test.upload(fs::absolute("Linux/Fixtures/KernelImageEntry.HC"),true,true,true);
  test.upload(fs::absolute("Linux/Fixtures/ThinPlotBench.HC"),true,true,true);
  const auto fields=test.addresses("TPRESULT ",{24,120,40},2000);
  const auto dc=ReadPhysical<3>(test.vm,fields[0]);
  const auto times=ReadPhysical<15>(test.vm,fields[1]);
  const auto results=ReadPhysical<5>(test.vm,fields[2]);
  Check(results[3]==1,"Thin point clipping, depth, extents or repeat checks failed");
  Check(results[4]==!test.reference,"Thin point benchmark must use native export or stock source");
  constexpr uint64_t bytes=128*117;
  constexpr uint64_t hashes[]{0x7AA31437AC4E8686ULL,0xDB699551FB50E848ULL,
                              0xC1BB758D234CD4B8ULL};
  auto capture=[&](const std::string &name,uint64_t addr,uint64_t size,uint64_t expected) {
    Check(test.in_memory(addr,size),"Invalid thin point buffer");
    const auto path=test.dir/(name+".bin");
    CaptureCompilerMemory(test.vm,path,addr,size);
    const auto pixels=FileRead(path);
    uint64_t hash=14695981039346656037ULL;
    for (const auto pixel:pixels)
      hash=(hash^pixel)*1099511628211ULL;
    Check(pixels.size()==size && hash==expected,"Thin point raster differs from TempleOS");
  };
  for (unsigned mode=0;mode<3;mode++) {
    Check(test.in_memory(dc[mode],sizeof(CDC)),"Invalid thin point context");
    const auto body=ReadPhysical<1>(test.vm,dc[mode]+offsetof(CDC,body))[0];
    const auto name="thin-plot-"+std::to_string(mode);
    capture(name,body,bytes,hashes[mode]);
    if (mode==2) {
      const auto depth=ReadPhysical<1>(test.vm,dc[mode]+offsetof(CDC,depth_buf))[0];
      capture(name+"-depth",depth,bytes*4,0x2A28F96DC8B08797ULL);
    }
    Check(results[mode]==65536,"Thin point return count differs from TempleOS");
    std::cout<<name<<" count "<<results[mode]<<" us";
    for (unsigned i=0;i<5;i++)
      std::cout<<' '<<times[mode*5+i];
    std::cout<<'\n';
  }
}

static void VerifyThinLine3Bench(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.type("WinMax;AutoComplete(0);",false);
  test.key("ret");
  test.upload(fs::absolute("Linux/Fixtures/KernelImageEntry.HC"),true,true,true);
  test.upload(fs::absolute("Linux/Fixtures/ThinLine3Bench.HC"),true,true,true);
  const auto fields=test.addresses("TL3RESULT ",{24,72,40},2000);
  const auto dc=ReadPhysical<3>(test.vm,fields[0]);
  const auto times=ReadPhysical<9>(test.vm,fields[1]);
  const auto results=ReadPhysical<5>(test.vm,fields[2]);
  std::cout<<"Thin line checks "<<results[3]<<" native "<<results[4]<<'\n';
  Check(results[3]==1,"Thin line transform, symmetry, clipping, dither or repeat checks failed");
  Check(results[4]==!test.reference,"Thin line benchmark must use native export or stock source");
  constexpr uint64_t bytes=128*117;
  constexpr uint64_t counts[]{3670,4096,4096};
  constexpr uint64_t hashes[]{0x11B9F7ECEDE3E8DCULL,0x24C8EED70BDE47A9ULL,
                              0x809FA31AED1DD834ULL};
  for (unsigned mode=0;mode<3;mode++) {
    Check(test.in_memory(dc[mode],sizeof(CDC)),"Invalid thin line context");
    const auto body=ReadPhysical<1>(test.vm,dc[mode]+offsetof(CDC,body))[0];
    Check(test.in_memory(body,bytes),"Invalid thin line buffer");
    const auto name="thin-line3-"+std::to_string(mode);
    const auto path=test.dir/(name+".bin");
    CaptureCompilerMemory(test.vm,path,body,bytes);
    const auto pixels=FileRead(path);
    uint64_t hash=14695981039346656037ULL;
    for (const auto pixel:pixels)
      hash=(hash^pixel)*1099511628211ULL;
    Check(pixels.size()==bytes && hash==hashes[mode] && results[mode]==counts[mode],
          "Thin line raster or count differs from TempleOS");
    std::cout<<name<<" count "<<results[mode]<<" us";
    for (unsigned i=0;i<3;i++)
      std::cout<<' '<<times[mode*3+i];
    std::cout<<'\n';
  }
}

static void VerifyCoveredSpanBench(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.type("WinMax;AutoComplete(0);",false);
  test.key("ret");
  test.upload(fs::absolute("Linux/Fixtures/CoveredSpanBench.HC"),true,true,true);
  const auto fields=test.addresses("CSPRESULT ",{24,120,32},2000);
  const auto dc=ReadPhysical<3>(test.vm,fields[0]);
  const auto times=ReadPhysical<15>(test.vm,fields[1]);
  const auto counts=ReadPhysical<4>(test.vm,fields[2]);
  Check(counts[3]==1,"Repeated span raster or count changed");
  constexpr uint64_t bytes=128*117;
  for (unsigned mode=0;mode<3;mode++) {
    Check(test.in_memory(dc[mode],sizeof(CDC)),"Invalid span benchmark context");
    const auto body=ReadPhysical<1>(test.vm,dc[mode]+offsetof(CDC,body))[0];
    const auto depth=ReadPhysical<1>(test.vm,dc[mode]+offsetof(CDC,depth_buf))[0];
    Check(test.in_memory(body,bytes) && test.in_memory(depth,bytes*4),
          "Invalid span benchmark buffer");
    const auto name="covered-span-"+std::to_string(mode);
    CaptureCompilerMemory(test.vm,test.dir/(name+"-color.bin"),body,bytes);
    CaptureCompilerMemory(test.vm,test.dir/(name+"-depth.bin"),depth,bytes*4);
    Check(counts[mode]>0,"No pixels accepted in span benchmark");
    std::cout<<name<<" count "<<counts[mode]<<" us";
    for (unsigned i=0;i<5;i++) {
      const auto time=times[mode*5+i];
      Check(time>0 && time<10000000,"Invalid span benchmark time");
      std::cout<<' '<<time;
    }
    std::cout<<'\n';
  }
}

static void VerifyHorizontalLines(CCharacterGraphicsTest &test)
{
  if (std::getenv("THIN_PLOT_BENCH")) {
    VerifyThinPlotBench(test);
    return;
  }
  if (std::getenv("THIN_LINE3_BENCH")) {
    VerifyThinLine3Bench(test);
    return;
  }
  if (std::getenv("COVERED_SPAN_BENCH")) {
    VerifyCoveredSpanBench(test);
    return;
  }
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/HorizontalLinesProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/HorizontalLinesProbe.HC");)");

  const std::regex result(R"((^|\n). *Horizontal lines (6A14D004C93F7AA5) ([0-9]+) DONE)");
  std::smatch match;
  std::string screen;
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,result);
  },"The horizontal line benchmark did not produce the reference checksum",1000);
  Check(screen.find("Horizontal line checks 1F DONE")!=screen.npos,
        "Horizontal lines changed the raster, depth buffer, extents or dither");
  std::cout<<"Horizontal line checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex depth(R"((^|\n). *Horizontal depth (6A14D004C93F7AA5) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,depth);
  },"The depth line benchmark did not produce the reference checksum",1000);
  Check(screen.find("Horizontal depth checks 3F DONE")!=screen.npos,
        "Horizontal spans changed depth tests, interpolation, dither or row padding");
  std::cout<<"Horizontal depth checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex vertical(R"((^|\n). *Vertical lines (411B8D7ACBC50BA5) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,vertical);
  },"The vertical line benchmark did not produce the expected checksum",1000);
  Check(screen.find("Axis line checks 7F DONE")!=screen.npos,
        "Axis lines changed clipping, depth, XOR, extents or dither");
  std::cout<<"Vertical line checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex xor_lines(R"((^|\n). *Axis XOR (BFF773B20ECF6325) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,xor_lines);
  },"The axis XOR benchmark did not produce the expected checksum",1000);
  std::cout<<"Axis XOR checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex gradient_h(R"((^|\n). *Gradient horizontal (3D72FD39F1490325) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,gradient_h);
  },"The horizontal gradient span did not produce the expected checksum",1000);
  Check(screen.find("Depth span checks 7F DONE")!=screen.npos,
        "Depth spans changed clipping, interpolation, depth tests or fallback drawing");
  std::cout<<"Horizontal gradient checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex gradient_v(R"((^|\n). *Gradient vertical (94F3B7CD19817325) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,gradient_v);
  },"The vertical gradient span did not produce the expected checksum",1000);
  std::cout<<"Vertical gradient checksum "<<match[2]<<" in "<<match[3]<<" us\n";
  test.wait_text("Window dither 1 DONE");
  std::cout<<"Window depth dither matched clipped pixels and RNG state\n";
  test.wait_text("Offscreen dither 1 DONE");
  std::cout<<"Offscreen depth dither matched both axes, padding and RNG state\n";
  test.wait_text("Covered depth spans 1 DONE");
  std::cout<<"Covered solid depth spans matched both axes and padded buffers\n";
}
