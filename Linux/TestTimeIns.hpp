#pragma once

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
  std::cout<<"TimeIns.HC traced the x87 load, multiply and store and reported three cycle measurements\n";
}
