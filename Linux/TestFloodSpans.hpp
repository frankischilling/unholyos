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
}
