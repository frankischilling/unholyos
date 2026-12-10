#pragma once

static void VerifyDictionaryMarker(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(170s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd(R"(while(!acd.word_lst)Yield;"Dict ready %d\n",1;)");
  test.wait_text_at_column("Dict ready 1",1);
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/DictionaryMarkerProbe.HC"),true);
  else
    test.cmd(R"(ExeFile2("::/Linux/Fixtures/DictionaryMarkerProbe.HC");)");
  auto result=[&](std::string_view prefix) {
    std::string line;
    test.wait([&](const auto &cells) {
      const auto screen=test.visible(cells);
      for (size_t row=0;row<60;row++) {
        const auto text=std::string_view(screen).substr(row*81+1,79);
        if (text.starts_with(prefix) && text.find(" DONE")!=text.npos) {
          line=text.substr(0,text.find_last_not_of(' ')+1);
          return true;
        }
      }
      return false;
    },"Dictionary lookup results differ");
    std::cout<<line<<std::endl;
  };
  result("DICT marker CC2BEF5A802CB965 ");

  test.enter_setup("I64 dmi,dms=0;F64 dmt;");
  test.enter_setup(R"(U8 *dmwords[4]={"Albatros","dictionary","Horse","Zygomatic"};)");
  test.cmd("dmt=tS;for(dmi=0;dmi<32768;dmi++)dms+=ACDWordPtAt(dmwords[dmi&3])[1];dmt=tS-dmt;");
  test.cmd(R"("DICT live %d %d DONE\n",dms,ToI64(dmt*1000000);)");
  result("DICT live 2416640 ");

  test.cmd(test.reference ?
      R"(ExeFile("T:/Demo/SuggestSpelling.HC.Z");"Spelling done %d\n",6*7;)" :
      R"(ExeFile("T:/Demo/SuggestSpelling.HC");"Spelling done %d\n",6*7;)");
  test.wait_text_at_column("Word:",1);
  test.type("Albatros");
  test.key("ret");
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    const auto word=screen.find("Albatross ");
    return word!=screen.npos && screen.find("Word:",word)!=screen.npos;
  },"SuggestSpelling did not find Albatross and return to its input");
  test.key("ret");
  test.wait_text_at_column("Spelling done 42",1);
  std::cout<<"SuggestSpelling found Albatross and returned to the HolyC prompt\n";
  test.cmd("ACScanProbe;");
  result("AC scan 2047 2051 2051 8D5EB8099C9CF2B3 ");
}
