#pragma once

static void VerifyPCIInterrupts(CCharacterGraphicsTest &test,
                                std::string_view cpus)
{
  test.vm.ResetDeadline(110s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/PCIInterruptsProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/PCIInterruptsProbe.HC");)");
  test.cmd("PCIProbeSave;");
  const std::regex before("PCI before ([0-9A-F]+) "+std::string(cpus)+" ");
  std::string screen;
  std::smatch match;
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,before);
  },"PCI probe did not report the I/O APIC version and expected CPU count");
  const auto version=std::stoul(match[1].str(),nullptr,16);
  Check((version&0xFF) && ((version>>16)&0xFF)>=3,
        "The I/O APIC did not report four redirection entries");

  const std::string path=test.reference ? "T:/Demo/Lectures/PCIInterrupts.HC.Z"
                                        : "T:/Demo/Lectures/PCIInterrupts.HC";
  test.cmd("ExeFile(\""+path+"\");\"PCI returned %d\\n\",6*7;");
  for (unsigned i=0;i<5;i++)
    test.key("shift");

  const std::regex counts(R"(IntA:([0-9]+) IntB:([0-9]+) IntC:([0-9]+) IntD:([0-9]+))");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return screen.find("PCI returned 42")!=screen.npos &&
        std::regex_search(screen,match,counts);
  },"PCIInterrupts did not report the four interrupt counts",1200);
  const auto keys=std::stoul(match[2].str());
  const auto ticks=std::stoul(match[3].str());
  Check(match[1]=="0" && match[4]=="0", "Unexpected interrupt on an inactive pin");
  Check(2<=keys && keys<=11,"The keyboard pin did not receive the injected events");
  Check(850<=ticks && ticks<=1150,"The timer pin did not receive roughly one second of ticks");
  std::cout<<cpus<<" vCPUs "<<match[0]<<'\n';
  std::ofstream(test.dir/"pci-lecture.txt")<<screen;
  test.cmd("PCIProbeCheck;");
  const std::regex result(
      R"(PCI after ([0-9A-F]+) (-?[0-9]+) (-?[0-9]+) (-?[0-9]+) (-?[0-9]+) )");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,result);
  },"PCI probe did not report the route checks and final counters");
  Check(match[1]=="FFF",screen.c_str());
  const auto keyboard=std::stol(match[3].str());
  const auto timer=std::stol(match[4].str());
  // The remote local APIC can have one interrupt in service and one pending
  // per vector when the lecture masks the pins and clears the counters.
  const long outstanding=cpus=="1" ? 0 : 2;
  Check(match[2]=="0" && match[5]=="0" &&
            0<=keyboard && keyboard<=outstanding &&
            0<=timer && timer<=outstanding,screen.c_str());
  std::cout<<match[0].str()<<'\n';
  test.snapshot("pci-lecture");
}
