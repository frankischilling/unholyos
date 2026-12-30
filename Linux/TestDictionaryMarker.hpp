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
  result("DICT offsets 1253930 95293 9EEC0BC44F7E3FC2 ");

  // Keep the prompt and loop on one line. Horizontal scrolling hides the
  // start of the next result on the original desktop.
  test.enter_setup("I64 ix=0,dms=0;F64 dmt;");
  test.enter_setup(R"(U8 *dmw[4]={"Albatros","dictionary","Horse","Zygomatic"};)");
  test.cmd("dmt=tS;for(;ix<32768;ix++)dms+=ACDWordPtAt(dmw[ix&3])[1];dmt=tS-dmt;");
  test.cmd(R"("DICT live %d %d DONE\n",dms,ToI64(dmt*1000000);)");
  result("DICT live 2416640 ");

  // Look up "a" followed by each byte, including NUL and non-ASCII bytes.
  test.enter_setup("U8 dcq[3]={97,0,0};U64 dch=0;U8 *dcl=acd.word_lst;");
  test.cmd("for(ix=0;ix<256;ix++){dcq[1]=ix;dch=dch*257+(ACDWordPtAt(dcq)-dcl);}");
  test.cmd(R"("DICT bytes %016X DONE\n",dch;)");
  result("DICT bytes 53EC6DD53D7AF8CB ");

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
  result("AC memory 3 ");
  if (test.reference) {
    test.upload(fs::absolute("Home/Supplemental/Sup1CodeScraps/ACMisspell.HC"),true);
    test.upload(fs::absolute("Linux/Fixtures/ACReloadProbe.HC"),true);
  } else {
    test.cmd(R"(ExeFile2("::/Home/Supplemental/Sup1CodeScraps/ACMisspell.HC.Z");)");
    test.cmd(R"(DocClear(,1);ExeFile2("::/Linux/Fixtures/ACReloadProbe.HC");)");
  }
  result("AC spelling F ");
  result("AC reload FF ");
  result("AC drive 1FFF ");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/EdPages.HC"),true);
  else
    test.cmd(R"(ExeFile2("::/Linux/Fixtures/EdPages.HC");)");
  result("Ed pages 3F ");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/ACWordFrames.HC"),true);
  else
    test.cmd(R"(ExeFile2("::/Linux/Fixtures/ACWordFrames.HC");)");
  result("AC word frames 1FFFF ");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/ACLargeScan.HC"),true);
  else
    test.cmd(R"(ExeFile2("::/Linux/Fixtures/ACLargeScan.HC");)");
  result("AC large 0 65537 A6A3667174FB61B4 ");
  result("AC large 1 65537 EEB10E464D4F8F5C ");
}

static void VerifyAutoCompleteReset(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(1);");
  test.wait_text("AutoComplete is in StandBy");
  test.cmd("CDoc *ar_doc=DocPut(ac.task);");
  test.cmd(R"("  ACR %X %X %X\n",ac.task,&ar_doc->flags,&ac.partial_len;)");
  const auto [task,flags,partial]=test.addresses("ACR ");
  test.cmd("ar_doc->flags|=DOCF_FORM;ar_doc->flags&=~DOCF_HIDE_CURSOR;");
  test.type("ACDDef");
  test.wait([&](const auto &cells) {
    return test.visible(cells).find("Word:ACDDef")!=std::string::npos &&
           ReadPhysical<1>(test.vm,partial)[0]==6;
  },"AutoComplete did not refresh the active prefix",600);
  const auto doc_flags=ReadPhysical<1>(test.vm,flags)[0];
  const auto right=ReadPhysical<1>(test.vm,task+offsetof(CTask,win_right))[0];
  const auto bottom=ReadPhysical<1>(test.vm,task+offsetof(CTask,win_bottom))[0];
  std::cout<<"AutoComplete reset flags "<<std::hex<<doc_flags<<std::dec
           <<" right "<<right<<" bottom "<<bottom<<"\n";
  Check(!(doc_flags&DOCF_FORM) && (doc_flags&DOCF_SIZE_MIN) &&
        (doc_flags&DOCF_HIDE_CURSOR),"AutoComplete did not reset document flags and hide its cursor");
  test.key("shift-esc");
  test.cmd("AutoComplete(0);6*7;");
  test.wait_text("=42");
}
