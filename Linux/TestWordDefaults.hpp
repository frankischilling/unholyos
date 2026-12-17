#pragma once

static void VerifyWordDefaults(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.setup_ram_disk("wdbd",'B',511,"Drv('B');");
  if (test.reference) {
    auto write=[&](const char *source,const std::string &name) {
      auto path=fs::absolute("Linux/Fixtures")/source;
      test.cmd("DocClear(,1);");
      test.upload(path,false,false);
      test.enter_setup("FileWrite(\""+name+"\",cgprobe,"+
                       std::to_string(fs::file_size(path))+");Free(cgprobe);");
    };
    write("WordDefaultProbe.HC","BASE.HC");
    write("IntrinsicDefaults.HC","WORD.HC");
    write("WordDefaults.PRJ","WORD.PRJ");
  } else {
    test.enter_setup(R"(Copy("::/Linux/Fixtures/WordDefaultProbe.HC","BASE.HC");)");
    test.enter_setup(R"(Copy("::/Linux/Fixtures/IntrinsicDefaults.HC","WORD.HC");)");
  }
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
      {"Intrinsic defaults ","Intrinsic defaults 3F DONE"},
      {"WD pointer classes ","WD pointer classes WDRecord WDRecord"},
      {"WD chained classes ","WD chained classes I64i WDRecord"},
      {"WD nested classes ","WD nested classes WDRecord WDRecord"},
      {"WD byte classes ","WD byte classes U8 U8"}};
    for (const auto &[prefix,expected]:classes) {
      const auto begin=screen.find(prefix);
      Check(begin!=std::string::npos,"Missing default argument results");
      auto actual=std::string_view(screen).substr(begin,screen.find('\n',begin)-begin);
      actual=actual.substr(0,actual.find_last_not_of(' ')+1);
      std::cout<<actual<<std::endl;
      Check(actual==expected,"Default argument result differs from TempleOS");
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
