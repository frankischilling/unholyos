#pragma once

static void VerifySearchDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(160s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SearchDemosProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/SearchDemosProbe.HC");)");

  test.cmd("SearchDemoPhoneStart;");
  test.wait_text("Search phone data 42");
  const std::string suffix=test.reference ? ".HC.Z" : ".HC";
  test.cmd("ExeFile(\"T:/Demo/PhoneNumWords"+suffix+"\");\"Phone done %d\\n\",6*7;");
  test.wait_text("Phone Num:");
  test.type("2255-227");
  test.key("ret");
  const auto words=test.visible(test.wait_text("2255Cap"));
  for (const auto *entry:{"Ball227","Call227","2255Bar","2255Cap"})
    Check(words.find(entry)!=words.npos,"PhoneNumWords omitted a dictionary match");
  Check(words.find("Zoo")==words.npos,"PhoneNumWords printed a nonmatching word");
  std::ofstream(test.dir/"phone-words.txt")<<words;
  test.key("ret");
  test.wait_text("Phone done 42");
  test.cmd("SearchDemoPhoneEnd;");

  if (test.reference) {
    test.upload(fs::absolute("Demo/DolDoc/UnusedDefine.HC"),false,false);
    test.cmd("SearchDemoScan(cgprobe,FALSE);Free(cgprobe);");
  } else
    test.cmd(R"(SearchDemoScan("T:/Demo/DolDoc/UnusedDefine.HC");)");
  test.wait([&](const auto &cells) {
    return test.visible(cells).find("Search define ")!=std::string::npos;
  },"UnusedDefine did not finish",3500);
  test.cmd("SearchDemoMeasure;");
  const std::regex result(R"(Search matches 196608 ([0-9]+) DONE)");
  std::smatch match;
  std::string screen;
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,result);
  },"FileOcc did not report the expected label count",2500);
  Check(screen.find("Search define 15 DONE")!=screen.npos,screen.c_str());
  std::cout<<"FileOcc found 196,608 matches in "<<match[1]<<" us\n";
}
