#pragma once

static void VerifyBitmapPoints(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.type("WinMax;AutoComplete(0);", false);
  test.key("ret");
  test.upload(fs::absolute("Linux/Fixtures/BitmapPointsProbe.HC"), true, true,
              true);
  const auto fields = test.addresses("BPRESULT ", {32, 160, 136}, 2000);
  const auto dc = ReadPhysical<4>(test.vm, fields[0]);
  const auto times = ReadPhysical<20>(test.vm, fields[1]);
  const auto results = ReadPhysical<9>(test.vm, fields[2]);
  const auto window = ReadPhysical<8>(test.vm, fields[2] + sizeof(results));
  // Sheared and scaled GrBlot3 with coverage, DCF_ON_TOP, top task and MONO.
  constexpr std::array<uint64_t, 8> stock{
      0xA7273A224E8F12AF, 0x8087253CDABFD31A, 0x8087253CDABFD31A,
      0x7212DDB33EC66188, 0xB148E149307663E6, 0x6F0CD56A8668EC65,
      0x0B10C8622218C302, 0xA1235686FC263F76};
  Check(window == stock, "Window bitmap rasters differ from TempleOS");
  const char *names[]{"GrPeek", "GrPlot", "GrPlot3", "GrPlot3B"};
  // Stock TempleOS includes padding in the color and signed depth buffers.
  constexpr uint64_t hashes[]{0x73AD83DE76323FA5ULL, 0x624C6690D0C6E6D8ULL,
                              0x76313E98E9A995FAULL, 0x76313E98E9A995FAULL};
  constexpr std::array<uint64_t, 9> expected{25714, 65536, 65536, 65536, 0,
                                             2273,  491,   491,   1};
  constexpr uint64_t bytes = 128 * 117;
  auto capture = [&](std::string name, uint64_t addr, uint64_t size) {
    Check(test.in_memory(addr, size), "Invalid point buffer");
    const auto path = test.dir / (name + ".bin");
    CaptureCompilerMemory(test.vm, path, addr, size);
    const auto pixels = FileRead(path);
    uint64_t hash = 14695981039346656037ULL;
    for (const auto pixel : pixels)
      hash = (hash ^ pixel) * 1099511628211ULL;
    Check(pixels.size() == size, "Short point raster");
    std::cout << " hash " << std::hex << hash << std::dec;
    return hash;
  };
  for (unsigned mode = 0; mode < 4; mode++) {
    Check(test.in_memory(dc[mode], sizeof(CDC)), "Invalid point context");
    const auto body =
        ReadPhysical<1>(test.vm, dc[mode] + offsetof(CDC, body))[0];
    std::cout << names[mode] << " result " << results[mode] << " collisions "
              << results[4 + mode];
    Check(capture(names[mode], body, bytes) == hashes[mode],
          "Point raster differs from TempleOS");
    if (mode >= 2) {
      const auto depth =
          ReadPhysical<1>(test.vm, dc[mode] + offsetof(CDC, depth_buf))[0];
      Check(capture(std::string(names[mode]) + "-depth", depth, bytes * 4) ==
                0x5279D04103370EA7ULL,
            "Point depth buffer differs from TempleOS");
    }
    std::cout << " us";
    for (unsigned i = 0; i < 5; i++)
      std::cout << ' ' << times[mode * 5 + i];
    std::cout << '\n';
  }
  Check(
      results == expected,
      "Point results, collision counts or drawing state differ from TempleOS");
  test.upload(fs::absolute("Linux/Fixtures/PointPensProbe.HC"),true,true,true);
  const auto pens=test.addresses("PENRESULT ",{120,120,120},1200);
  const auto colors=ReadPhysical<15>(test.vm,pens[0]);
  const auto depths=ReadPhysical<15>(test.vm,pens[1]);
  const auto states=ReadPhysical<15>(test.vm,pens[2]);
  // Stock PointPensProbe covers tracking, brushes, transforms, reflection,
  // thick pens on either side of the circle cutoff and aliased depth writes.
  constexpr struct { uint64_t color, depth, state; } pen_results[]={
    {0x8998A45E0F989095,0x5D99CCB949F85AA7,0x182F24DD30DB9D78},
    {0xAC4AB8BC56AB5780,0x7F0AF303A954A880,0xD953AB962715A4FD},
    {0xB26CEB9A6D4E771B,0x7F0AF303A954A880,0x31F3C889A9B85130},
    {0xAADE36EE5CFBC8AC,0xFD37B6A05ED0A73B,0xD4B486DF24656334},
    {0xD565E76F95F2A29D,0xFC8F5E69D8D9B600,0x91CDAA01F060A52F},
    {0xB058EFB444439C72,0x6D5E8737D27345C6,0x30148330CF2359F9},
    {0x1332ADF60E91FCF1,0x0FD64301296536E3,0x931A2693A02E68A0},
    {0x0569B7843767AD2C,0x005C11115F337368,0x1E1EAC3CE8B3A299},
    {0xE0B2BAD174D57E39,0x2504DADA078AB88D,0x2AF339E8DFA6FFB0},
    {0x1282CC4B12FC6462,0x2FAA37F465E6D9AE,0x62B1E96FC85EF723},
    {0x8840DFEF703F74CD,0x5C4E5BA581CF59CB,0x62B1E96F61EEF714},
    {0x55CD6ED15A778B14,0x79E8777675F61732,0x62B1E96F61EEFFC9},
    {0xE283EF0B07F2F76F,0x7F0AF303A954A880,0xD3772EEB2EC69452},
    {0xAA873A8E8F01AFA3,0x7F0AF303A954A880,0x24377D2D6ED185C8},
    {0x0000001A7A2B4200,0x000000069E8AD080,0}
  };
  static_assert(std::size(pen_results)==colors.size());
  for (unsigned i=0;i<colors.size();i++) {
    const auto &expected_pen=pen_results[i];
    if (colors[i]!=expected_pen.color || depths[i]!=expected_pen.depth ||
        states[i]!=expected_pen.state) {
      std::cerr<<"Pen "<<i<<" color, depth and state "<<std::hex<<colors[i]
               <<' '<<depths[i]<<' '<<states[i]<<std::dec<<'\n';
      Check(false,"Point pen differs from TempleOS");
    }
  }
  std::cout<<"Point pens matched all 15 color, depth and state checks\n";
}
