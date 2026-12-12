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
}
