#pragma once

static void VerifyFloodSpans(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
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
}
