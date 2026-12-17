#pragma once

static void VerifyFloodBranches(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/FloodBranchesProbe.HC"), true, true,
              true);
  test.cmd("FloodBranches;");
  constexpr size_t stride = 3616, cases = 256;
  const auto [records, fill, ray] =
      test.addresses("FBROWS ", {cases * stride, 1, 1}, 1800);
  if (!test.reference) {
    Check(fill == ReadBootExport(test.vm,"GrFloodFill") &&
              ray == ReadBootExport(test.vm,"GrFloodFillRay"),
          "Branching fills did not resolve to the native entries");
  }
  const auto data = FileRead(CaptureGuestFile(
      test.vm, test.dir / "branches.bin", records, cases * stride));
  for (int i = 0; i < int(cases); ++i) {
    const bool invert = i & 32, screen = i & 64, depth = i & 128;
    const int seed = 8 + (i & 31), left = screen ? 8 : 0;
    const uint32_t z = screen ? 6 : 4;
    std::array<uint8_t, 720> pixels;
    std::array<uint32_t, 720> db;
    pixels.fill(4);
    db.fill(9);
    for (int y = 1; y <= 16; ++y)
      for (int x = 8; x < 40; ++x) {
        const int pos = y * 40 + x, k = x * 5 + y * 3 + (i & 31);
        if (!(y & 3) || (k & 15) < 9 || x == seed)
          pixels[pos] = invert && (k & 1) ? 9 : 15;
        if (y != 8 && k % 11 == 0)
          db[pos] = 1;
      }

    // Follow the recursive version in GrPrimatives.HC one pixel at a
    // time. Only the drawing pass tests depth, even at a color boundary.
    const auto matches = [&](int pos) {
      return invert ? pixels[pos] != 4 : pixels[pos] == 15;
    };
    uint64_t count = 0;
    auto visit = [&](auto &&self, int x, int y) -> void {
      auto paint = [&](int col) {
        const int pos = y * 40 + col;
        if (depth) {
          if (db[pos] < z)
            return false;
          db[pos] = z;
        }
        if (!matches(pos))
          return false;
        pixels[pos] = 4;
        ++count;
        return true;
      };
      int lo = x, hi = x;
      while (hi < 40 && paint(hi))
        ++hi;
      while (lo > left && paint(lo - 1))
        --lo;
      for (int row : {y - 1, y + 1}) {
        if (row < 1 || row > 16)
          continue;
        for (int col = hi - 1; col >= lo;) {
          int start = col;
          while (start >= left && matches(row * 40 + start))
            --start;
          if (start < col)
            self(self, col, row);
          col = start - 1;
        }
      }
    };
    visit(visit, seed, 8);
    const auto offset = i * stride;
    if (ReadLE(data, offset, 8) != count ||
        ReadLE(data, offset + 8, 8) != 0x05060708 ||
        !std::equal(pixels.begin(), pixels.end(), data.begin() + offset + 16))
      throw std::runtime_error("Branching fill differs in case " +
                               std::to_string(i));
    for (size_t p = 0; p < db.size(); ++p)
      if (ReadLE(data, offset + 736 + 4 * p, 4) != db[p])
        throw std::runtime_error("Branching fill depth differs in case " +
                                 std::to_string(i) + " at " +
                                 std::to_string(p));
  }
  test.cmd("Free(fb_rows);7*8;");
  test.wait_text("ans=0x00000038=56");
  std::cout << "Verified 256 branching fills including depth and scroll\n";
}

static void VerifyRayEdges(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/RayEdgesProbe.HC"), true, true,
              true);
  test.cmd("RayEdges;");
  constexpr size_t stride = 96, cases = 4096;
  const auto [records, minus, ray] =
      test.addresses("RAYEDGE ", {cases * stride, 1, 1}, 1800);
  if (!test.reference) {
    Check(minus == ReadBootExport(test.vm,"GrRayLenMinus") &&
              ray == ReadBootExport(test.vm,"GrRayLen"),
          "Horizontal rays did not resolve to the native entries");
  }
  const auto data = FileRead(CaptureGuestFile(
      test.vm, test.dir / "ray-edges.bin", records, cases * stride));
  for (int i = 0; i < int(cases); i++) {
    const bool screen = i & 2048, invert = i & 1024;
    const int origin = screen ? 8 : 0, seed = origin + ((i >> 6) & 15);
    const int left = origin + (i & 7), right = origin + 8 + ((i >> 3) & 7);
    const int target = (i & 1) * 127 + ((i >> 3) & 1) * 128;
    const int other = target ^ (1 << ((i >> 6) & 7));
    std::array<uint8_t, 72> pixels;
    pixels.fill(0x69);
    for (int x = 0; x < 24; ++x)
      pixels[24 + x] = ((left <= x && x <= right) != invert) ? target : other;
    int back = 0, count = 0, end = seed - origin + (screen ? 3 : 0);
    // Only the initial seed is clipped to width 23. An accepted ray
    // may reach the last padding byte before the next cell check.
    if (seed < 23) {
      const auto inside = [&](int x) { return left <= x && x <= right; };
      for (int x = seed; inside(x); --x)
        ++back;
      int x = seed;
      while (inside(x)) {
        pixels[24 + x++] = 5;
        ++count;
      }
      end += count - 1;
      for (x = seed - 1; inside(x); --x) {
        pixels[24 + x] = 5;
        ++count;
      }
    }
    const auto row = stride * i;
    if (ReadLE(data, row, 8) != uint64_t(back) ||
        ReadLE(data, row + 8, 8) != uint64_t(count) ||
        ReadLE(data, row + 16, 8) != uint64_t(end) ||
        !std::equal(pixels.begin(), pixels.end(), data.begin() + row + 24))
      throw std::runtime_error("Horizontal ray differs in case " +
                               std::to_string(i));
  }
  test.cmd("Free(re_rows);6*8;");
  test.wait_text("ans=0x00000030=48");
  std::cout << "Verified 4096 horizontal ray records including padding\n";
}

static void VerifyDitherRays(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/DitherRaysProbe.HC"),true,true,true);
  test.cmd("DitherRays;");
  constexpr int cases=8192,stride=80,bytes=cases*stride+8*24;
  const auto [records,ray,minus]=test.addresses("DITHERROWS ",{bytes,1,1},1800);
  if (!test.reference)
    Check(ray==ReadBootExport(test.vm,"GrRayLen") &&
              minus==ReadBootExport(test.vm,"GrRayLenMinus"),
          "Dithered rays did not resolve to the native entries");
  const auto data=FileRead(CaptureGuestFile(
      test.vm,test.dir/"dither-rays.bin",records,bytes));
  for (int i=0;i<cases;i++) {
    const int left=i&7,right=24+((i>>3)&7),seed=(i>>6)&31,y=(i>>11)&1;
    std::array<uint8_t,64> pixels;
    pixels.fill(0xFE);
    std::fill(pixels.begin()+y*32+left,pixels.begin()+y*32+right+1,0x11);
    int end=seed,count=0;
    if (seed<31) {
      const auto inside=[&](int x){return left<=x && x<=right;};
      auto paint=[&](int x) {
        pixels[y*32+x]=((x^y)&1) ? 0xEB : 0x82;
        count++;
      };
      while (inside(end))
        paint(end++);
      end--;
      for (int x=seed-1;inside(x);x--)
        paint(x);
    }
    const int row=i*stride;
    if (ReadLE(data,row,8)!=uint64_t(count) || ReadLE(data,row+8,8)!=uint64_t(end) ||
        !std::equal(pixels.begin(),pixels.end(),data.begin()+row+16))
      throw std::runtime_error("Dithered ray differs in case "+std::to_string(i));
  }
  for (int i=0;i<8;i++) {
    const int row=cases*stride+i*24;
    std::array<uint8_t,16> pixels;
    pixels.fill(4);
    if (!(i&3))
      std::fill(pixels.begin()+7,pixels.begin()+13,15);
    Check(ReadLE(data,row,8)==((i&3) ? 10U : 4U) &&
              std::equal(pixels.begin(),pixels.end(),data.begin()+row+8),
          "Flood fill ignored a boundary flag byte");
  }
  test.cmd("Free(dr_rows);8*9;");
  test.wait_text("ans=0x00000048=72");
  std::cout<<"Verified 8192 dithered rays including both row parities and padding\n";
}

static void VerifyFloodRays(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.upload(fs::absolute("Linux/Fixtures/FloodRayProbe.HC"), true, true,
              true);
  test.cmd("    FRRun;");
  constexpr size_t row = 2328, bytes = 65 * row;
  const auto [records, fill, ray] =
      test.addresses("FRDATA ", {bytes, 1, 1}, 1800);
  if (!test.reference) {
    Check(fill == ReadBootExport(test.vm,"GrFloodFill") &&
              ray == ReadBootExport(test.vm,"GrFloodFillRay"),
          "Flood fill did not resolve to the native entries");
  }
  const auto data = FileRead(
      CaptureGuestFile(test.vm, test.dir / "rays.bin", records, bytes));
  // Per-case records from the original DVD include the entire padded raster,
  // depth, extents, nearest distance, collision count and final random seed.
  constexpr uint64_t stock[]{
      0x079c92492ece5404ULL, 0x248a43a82766cac7ULL, 0x9f38d729888d7ee7ULL,
      0x65b59ea19c6558f3ULL, 0x0826e152d41bb7c6ULL, 0xa75c3065f732512fULL,
      0x60c462dc1fcdceedULL, 0x079c92492ece5404ULL, 0x2a8686ef94b100a4ULL,
      0x4774384e8d497767ULL, 0xd11e9092cfc28047ULL, 0x98a784d958695cc7ULL,
      0xdda4549cf99db9e6ULL, 0xb70eb84aac539134ULL, 0x58be765ac796e161ULL,
      0x58be765ac796e161ULL, 0xe7f01346dbaef193ULL, 0x04ddc4a5d4476856ULL,
      0xa55e01a0e89f7afeULL, 0x4aa9d9e38c5f8112ULL, 0xff738c251c0b99bdULL,
      0xfc77b9fe61ea0892ULL, 0x60c462dc1fcdceedULL, 0xe7f01346dbaef193ULL,
      0x5db6b56dd54933a7ULL, 0x7aa466cccde1aa6aULL, 0x9f13fc7a48ab5bebULL,
      0x6125bdddfd087690ULL, 0xd1249b8c547d7997ULL, 0xf23c515d5e1aa298ULL,
      0x58be765ac796e161ULL, 0x345f560bfabd763aULL, 0x079c92492ece5404ULL,
      0x248a43a82766cac7ULL, 0x079c92492ece5404ULL, 0x079c92492ece5404ULL,
      0x079c92492ece5404ULL, 0xa75c3065f732512fULL, 0xe8b397be051a30a3ULL,
      0x079c92492ece5404ULL, 0xd79b0b9a14dab96eULL, 0xf488bcf90d733031ULL,
      0xd79b0b9a14dab96eULL, 0xd79b0b9a14dab96eULL, 0xd79b0b9a14dab96eULL,
      0xb70eb84aac539134ULL, 0xe0adab3cace34317ULL, 0xe0adab3cace34317ULL,
      0xe7f01346dbaef193ULL, 0x04ddc4a5d4476856ULL, 0xe7f01346dbaef193ULL,
      0xe7f01346dbaef193ULL, 0xe7f01346dbaef193ULL, 0xfc77b9fe61ea0892ULL,
      0xe8b397be051a30a3ULL, 0xe7f01346dbaef193ULL, 0x0acb3a185572ec71ULL,
      0x27b8eb774e0b6334ULL, 0x0acb3a185572ec71ULL, 0x0acb3a185572ec71ULL,
      0x0acb3a185572ec71ULL, 0xf23c515d5e1aa298ULL, 0xe0adab3cace34317ULL,
      0x345f560bfabd763aULL, 0x95cad87eafff3463ULL};
  static_assert(std::size(stock) * row == bytes);
  for (size_t i = 0; i < std::size(stock); i++) {
    uint64_t hash = 0;
    for (size_t j = 0; j < row; j++)
      hash = hash * 31 + data[i * row + j];
    Check(hash == stock[i],
          ("Flood ray differs in case " + std::to_string(i)).c_str());
  }
  Check(ReadLE(data, 64 * row, 8) == 1 && data[64 * row + 128] == 4,
        "Overlapping depth changed the boundary test");
  std::cout << "Verified 65 flood ray records" << std::endl;
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}

static void VerifyFloodSpans(CCharacterGraphicsTest &test, std::string cpus)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.cmd(R"("Flood CPUs %d DONE\n",mp_cnt;)");
  test.wait_text("Flood CPUs " + cpus + " DONE");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/FloodSpanBench.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/FloodSpanBench.HC");)");
  const auto terminal=test.visible(test.wait([&](const auto &cells) {
    return test.visible(cells).find("Flood benchmark DONE")!=std::string::npos;
  },"Missing flood benchmark result",1600));
  const std::regex sample(R"(Flood ([0-3]) ([0-9]+) ([0-9A-F]+) ([0-9A-F]+) ([0-9]+) us)");
  constexpr std::string_view stock_hash[]{"F1D10E0450E13B25","04B5FA8B2CE658EE",
                                          "07CECA2089AC3CE3","D91D395DAE1B2325"};
  std::sregex_iterator next(terminal.begin(),terminal.end(),sample),end;
  for (unsigned mode=0;mode<4;mode++) {
    Check(next!=end && std::stoul((*next)[1])==mode,"Missing flood span result");
    Check((*next)[2]=="2950000" && (*next)[3].str()==stock_hash[mode] &&
              (*next)[4]==(mode==2 ? "235E6B2C5F752E6E" : "3039"),
          "Flood count, bitmap or RNG state differs from stock TempleOS");
    std::cout<<next->str()<<'\n';
    ++next;
  }
  const std::regex window(R"(Window fill ([0-4]) ([0-9]+) ([0-9A-F]+) ([0-9A-F]+) 1)");
  constexpr std::string_view window_count[]{"736","864","736","736","0"};
  constexpr std::string_view window_hash[]{"7753F6ECE88DFAC5","B02507DADEE84CE5",
                                           "0814D83C7C70F085","1FFCA1BB4259FF45",
                                           "3C133B166B7AD125"};
  next=std::sregex_iterator(terminal.begin(),terminal.end(),window);
  for (unsigned mode=0;mode<5;mode++) {
    Check(next!=end && std::stoul((*next)[1])==mode,"Missing window flood result");
    Check((*next)[2].str()==window_count[mode] && (*next)[3].str()==window_hash[mode] &&
              (*next)[4]==(mode==2 ? "3BA0FEEEBB5EAEFF" : "3039"),
          "Window flood count, bitmap or RNG state differs from stock TempleOS");
    std::cout<<next->str()<<'\n';
    ++next;
  }
  const std::regex skip(R"(Flood skip ([0-1]) ([0-9]+) ([0-9A-F]+))");
  constexpr std::string_view skip_hash[]{"A992A6A367132215","EAF712775AC6FB15"};
  next=std::sregex_iterator(terminal.begin(),terminal.end(),skip);
  for (unsigned mode=0;mode<2;mode++) {
    Check(next!=end && std::stoul((*next)[1])==mode,"Missing rejected-seed flood result");
    Check((*next)[2].str()=="522" && (*next)[3].str()==skip_hash[mode],
          "Rejected-seed flood count or bitmap differs from stock TempleOS");
    std::cout<<next->str()<<'\n';
    ++next;
  }
  VerifyFloodRays(test);
  VerifyRayEdges(test);
  VerifyDitherRays(test);
  VerifyFloodBranches(test);
}
