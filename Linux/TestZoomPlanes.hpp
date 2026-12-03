#pragma once

static void VerifyZoomPlanes(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  EnterGraphicsDemo(test);
  test.cmd("PaletteSetStd;MsSet(340,240);gr.continuous_scroll=FALSE;");
  test.cmd(R"("Zoom limit %d\n",GR_SCRN_ZOOM_MAX;)");
  test.wait_text("Zoom limit 8");
  test.cmd(R"("ZOOM %X %X %X\n",gr.scrn_zoom_tables[2],gr.scrn_zoom_tables[8],&winmgr.updates;)");
  const auto [double_table,eight_table,updates]=test.addresses("ZOOM ",{512,2048,8});
  const auto doubled=CaptureCompilerMemory(vm,test.dir/"zoom-table-2.bin",double_table,512);
  const auto enlarged=CaptureCompilerMemory(vm,test.dir/"zoom-table-8.bin",eight_table,2048);
  for (unsigned value=0;value<256;value++) {
    unsigned expanded=0;
    for (unsigned bit=0;bit<8;bit++) {
      const bool set=value&(1U<<bit);
      if (set)
        expanded|=3U<<(bit*2);
      Check(enlarged[value+bit*256]==(set?255:0),"Wrong 8x zoom table slice");
    }
    Check(doubled[value]==(expanded&255) && doubled[value+256]==(expanded>>8),
          "Wrong 2x zoom table slices");
  }

  test.cmd("U8 *zsrc=gr.dc->body; I64 zx,zy;");
  test.cmd("for(zy=0;zy<480;zy++) for(zx=0;zx<640;zx++) "
           "zsrc[zy*640+zx]=(zx+(zx>>3)+zy*5)&15;");
  test.cmd(R"("Zoom source %d\n",zsrc[0]+zsrc[32];)");
  test.wait_text("Zoom source 4");

  for (unsigned zoom=2;zoom<=8;zoom++) {
    const auto name="zoom-"+std::to_string(zoom);
    test.cmd("gr.scrn_zoom="+std::to_string(zoom)+";gr.sx=319;gr.sy=217;");
    const auto frame=ReadPhysical<1>(vm,updates)[0];
    test.wait([&](const auto &) {
      if (ReadPhysical<1>(vm,updates)[0]-frame<2)
        return false;
      const auto rgb=CaptureDemoVGA(test,name.c_str());
      const auto width=(80/zoom)*zoom*8,height=(480/zoom)*zoom;
      for (unsigned y=0;y<480;y++)
        for (unsigned x=0;x<640;x++) {
          unsigned color=BLACK;
          if (x<width && y<height) {
            const auto sx=312+x/zoom,sy=217+y/zoom;
            color=(sx+(sx>>3)+sy*5)&15;
          }
          if (!std::equal(vga_colors[color].begin(),vga_colors[color].end(),
                          rgb.begin()+(y*640+x)*3))
            return false;
        }
      return true;
    },("VGA zoom output differs at "+name).c_str(),40);
  }
  const auto first=ReadPhysical<1>(vm,updates)[0];
  const auto start=std::chrono::steady_clock::now();
  uint64_t frames=0;
  test.wait([&](const auto &) {
    frames=ReadPhysical<1>(vm,updates)[0]-first;
    return frames>=30;
  },"VGA zoom stopped updating");
  const auto seconds=std::chrono::duration<double>(
      std::chrono::steady_clock::now()-start).count();
  std::cout << "VGA zoom matched all pixels from 2x through 8x\n";
  std::cout << "8x zoom " << frames/seconds << " window updates/s\n";
}
