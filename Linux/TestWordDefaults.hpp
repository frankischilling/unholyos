#pragma once

static void VerifyWordDefaults(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd("CBlkDev *wdbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd("wdbd->max_blk=511;BlkDevAdd(wdbd,,0,1);Drv('B');");
  if (test.reference) {
    const auto path=fs::absolute("Linux/Fixtures/WordDefaultProbe.HC");
    test.upload(path,false,false);
    test.enter_setup("FileWrite(\"WORD.HC\",cgprobe,"+std::to_string(fs::file_size(path))+");Free(cgprobe);");
    const auto project=fs::absolute("Linux/Fixtures/WordDefaults.PRJ");
    test.upload(project,false,false);
    test.enter_setup("FileWrite(\"WORD.PRJ\",cgprobe,"+std::to_string(fs::file_size(project))+");Free(cgprobe);");
  } else
    test.cmd(R"(Copy("::/Linux/Fixtures/WordDefaultProbe.HC","WORD.HC");)");
  test.cmd(R"(DocClear(,1);ExeFile("WORD.HC");)");
  const auto line=std::regex(R"(Word defaults ([0-9A-F]+) DONE)");
  auto result=[&]() {
    std::string screen;
    std::smatch match;
    test.wait([&](const auto &cells) {
      screen=test.visible(cells);
      return std::regex_search(screen,match,line);
    },"Missing word default results",800);
    constexpr std::pair<std::string_view,std::string_view> classes[]{
      {"WD pointer classes ","WD pointer classes WDRecord WDRecord"},
      {"WD chained classes ","WD chained classes I64i WDRecord"},
      {"WD nested classes ","WD nested classes WDRecord WDRecord"},
      {"WD byte classes ","WD byte classes U8 U8"}};
    for (const auto &[prefix,expected]:classes) {
      const auto begin=screen.find(prefix);
      Check(begin!=std::string::npos,"Missing lastclass arithmetic results");
      auto actual=std::string_view(screen).substr(begin,screen.find('\n',begin)-begin);
      actual=actual.substr(0,actual.find_last_not_of(' ')+1);
      std::cout<<actual<<std::endl;
      Check(actual==expected,"Pointer arithmetic lastclass differs from TempleOS");
    }
    return match.str();
  };
  const auto jit=result();
  std::cout<<"JIT "<<jit<<std::endl;
  test.cmd(test.reference ? R"(DocClear(,1);"WD compile %d\n",Cmp("WORD.PRJ",,"WORD.BIN");)"
                          : R"(DocClear(,1);"WD compile %d\n",Cmp("WORD.HC",,"WORD.BIN");)");
  test.wait_text("WD compile 0");
  test.cmd(R"(DocClear(,1);Load("WORD.BIN",LDF_SILENT);)");
  const auto aot=result();
  std::cout<<"AOT "<<aot<<std::endl;
  Check(jit=="Word defaults F DONE" && aot==jit,
        "Integer-word string defaults differ from stock TempleOS");
}
