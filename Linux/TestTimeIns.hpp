#pragma once

static void VerifyTimeInsLoops(const Bytes &code)
{
  // XOR ESI,ESI; CMP RSI,10000000; JGE exit; INC RSI; JMP compare.
  constexpr uint8_t empty[]{0x33,0xF6,0x48,0x81,0xFE,0x80,0x96,0x98,0x00,
                            0x7D,0x05,0x48,0xFF,0xC6,0xEB,0xF2};
  // The measured loop inserts FLD, FMUL and FSTP before the increment.
  // Only the FLD displacement depends on the surrounding function layout.
  constexpr int measured[]{0x33,0xF6,0x48,0x81,0xFE,0x80,0x96,0x98,0x00,
                           0x7D,0x11,0xDD,0x05,-1,-1,-1,-1,0xDC,0x4D,0xD0,
                           0xDD,0x5D,0xD0,0x48,0xFF,0xC6,0xEB,0xE6};
  const auto overhead=std::search(code.begin(),code.end(),std::begin(empty),std::end(empty));
  Check(overhead!=code.end(),"TimeIns.HC empty loop differs from TempleOS");
  const auto loop=std::search(overhead+sizeof(empty),code.end(),
      std::begin(measured),std::end(measured),
      [](uint8_t byte,int expected) { return expected<0 || byte==expected; });
  Check(loop!=code.end(),"TimeIns.HC multiply loop differs from TempleOS");
  const auto displacement=static_cast<int32_t>(ReadLE(code,loop-code.begin()+13,4));
  const auto constant=loop-code.begin()+17+displacement;
  Check(constant>=0 && static_cast<size_t>(constant)+8<=code.size() &&
        ReadLE(code,constant,8)==0x3FF0000A7C5AC47B,
        "TimeIns.HC multiply loop uses the wrong F64 constant");
}

static void VerifyTimeIns(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(130s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.cmd(test.reference ?
      R"(DocClear(,1);ExeFile2("::/Demo/TimeIns.HC.Z");)" :
      R"(DocClear(,1);ExeFile2("::/Demo/TimeIns.HC");)");
  const std::regex cycle_line(R"((Overhead|Measured) Cycles: *-?[0-9]+\.[0-9]{6})");
  std::string screen;
  test.wait([&](const auto &cells) {
    screen=CCharacterGraphicsTest::visible(cells);
    int overhead=0,measured=0;
    for (std::sregex_iterator i(screen.begin(),screen.end(),cycle_line),end;i!=end;++i)
      if ((*i)[1]=="Overhead")
        ++overhead;
      else
        ++measured;
    return overhead==3 && measured==3;
  },"TimeIns.HC did not report all three measurements",2400);
  std::ofstream(test.dir/"time-ins.txt")<<screen;
  const std::regex multiply(
      R"(DD05[0-9A-F]{8} +FLD[^\n]*\n[^\n]*DC4D([0-9A-F]{2}) +FMUL[^\n]*\n[^\n]*DD5D\1 +FSTP)");
  Check(screen.find("Pass 10:")!=std::string::npos &&
        screen.find("Pass 9:")==std::string::npos &&
        std::regex_search(screen,multiply),
        "TimeIns.HC final trace lacks the expected x87 load, multiply and store");
  test.enter_setup("I64 ti_size=MSize(&TimeIns);");
  test.cmd(R"("Time function %X %X %X\n",&TimeIns,&ti_size,&ti_size;)");
  const auto addresses=test.addresses("Time function ",{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,addresses[1])[0];
  Check(size && size<=8192 && test.in_memory(addresses[0],size),"Invalid TimeIns code range");
  VerifyTimeInsLoops(CaptureCompilerMemory(test.vm,test.dir/"time-ins-code.bin",addresses[0],size));
  std::cout<<"TimeIns.HC matched both loop bodies, traced the x87 multiply and reported three cycle measurements\n";
}
