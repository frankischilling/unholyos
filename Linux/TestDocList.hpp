#pragma once

static void VerifyDocList(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"("DLM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("DLM ",{16,1,1});
  test.enter_setup("U8 dl_items[32];");
  test.enter_setup(R"(StrCpy(dl_items,"Small");StrCpy(dl_items+6,"_Tiny");)");
  test.enter_setup(R"(StrCpy(dl_items+12,"Medium");StrCpy(dl_items+19,"Large");)");
  test.enter_setup(R"(dl_items[6]=64;dl_items[25]=0;DefineLstLoad("DLTEST",dl_items);)");
  test.enter_setup(R"("DLL %d %s\n",DefineCnt("DLTEST"),DefineSub(2,"DLTEST");)");
  test.wait_text("DLL 3 Large");
  test.enter_setup("I64 dl_value=2;CDoc *dl_doc=DocNew;");
  test.enter_setup(R"(CDocEntry *dl_e=DocPrint(dl_doc,"%cLS,D=\"DLTEST\"%c",36,36);)");
  test.enter_setup("dl_e->data=&dl_value;DocDataFmt(dl_doc,dl_e);DocTop(dl_doc);");
  test.enter_setup(R"("DLV %X %X %X\n",&dl_value,&Fs->popup_task,dl_e;)");
  const auto [value,popup,entry]=test.addresses("DLV ",{8,8,sizeof(CDocEntry)});
  Check(ReadPhysical<1>(test.vm,value)[0]==2,"Invalid initial DolDoc list value");
  Check(ReadPhysical<1>(test.vm,entry+offsetof(CDocEntry,data))[0]==value,
        "DolDoc list did not retain its data address");

  auto click=[&](std::string_view text) {
    const auto screen=test.visible(test.wait_text(text));
    test.click_cell(screen.find(text),mouse);
  };
  auto open=[&](std::string_view field,std::string_view item) {
    click(field);
    test.wait_text(item);
    test.wait_text("CANCEL");
    Check(ReadPhysical<1>(test.vm,popup)[0]!=0,
          "DolDoc list did not open in a popup task");
  };
  auto closed=[&](std::string_view field) {
    test.wait([&](const auto &cells) {
      return !ReadPhysical<1>(test.vm,popup)[0] &&
             test.visible(cells).find(field)!=std::string::npos;
    },"DolDoc list did not return to its widget");
  };

  test.cmd("DocEd(dl_doc);");
  open("[Large]","Tiny");
  click("CANCEL");
  closed("[Large]");
  Check(ReadPhysical<1>(test.vm,value)[0]==2,"Cancel changed the DolDoc list value");

  open("[Large]","Tiny");
  click("Tiny");
  closed("[Small]");
  Check(ReadPhysical<1>(test.vm,value)[0]==0,"List alias selected the wrong index");
  test.snapshot("doc-list-alias");
  test.key("esc");
  test.wait_text("T:/Home>");
  test.enter_setup(R"(Cd("T:/Demo/DolDoc");)");
  test.wait_text("T:/Demo/DolDoc>");
  test.enter_setup(test.reference ? R"(ExeFile("Form.HC.Z");)" :
                                    R"(ExeFile("Form.HC");)");
  test.wait_text("Float 1:");
  open("[Teen]","Adult");
  click("Adult");
  closed("[Adult]");
  test.key("esc");
  test.wait_text("ClassRep Example");
  test.wait_text("Type    =Adult");
  test.snapshot("doc-list-form");
  std::cout<<"DolDoc selected an alias, cancelled a picker and saved the original form\n";
}
