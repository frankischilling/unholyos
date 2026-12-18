#pragma once

static void VerifyAdamHelp(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"(Ed("HI:Ctrls");)");
  test.wait_text("To create a TempleOS graphic ctrl");
  test.snapshot("ctrls-help");
  test.key("esc");
  test.enter_setup(R"(Ed("HI:God");)");
  test.wait_text("can puppet you.");
  test.snapshot("god-help");
  std::cout<<"Ctrls and God help opened the original documents\n";
}

static void VerifyDolDocHelp(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"("DDH %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("DDH ",{16,1,1});
  test.enter_setup(R"(Ed("HI:DolDoc");)");
  const auto heading=test.visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("DolDoc in memory")!=std::string::npos;
  },"Missing DolDoc help heading",900));
  test.click_cell(heading.find("DolDoc in memory"),mouse);
  test.wait_text("DolDoc Overview");
  test.wait_text("DolDoc is a TempleOS document type");
  test.snapshot("doldoc-overview");
  std::cout<<"DolDoc help opened the original document\n";
  if (test.reference)
    return;
  test.key("shift-esc");
  test.key("shift-esc");
  test.wait_text("/Home>");
  test.enter_setup(R"(Ed("MN:DocGoToLine");)");
  test.wait_text("HOLYC_CPP DocGoToLineHC,DocGoToLineCpp");
  test.snapshot("doldoc-wrapper-link");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:DocUndoDel");)");
  test.wait_text("DocUndoDelHC:");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/DolDoc/DocFind.UCPP,DocGoToLineCpp");)");
  test.wait_text("bool DocGoToLineCpp(CDoc *doc");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Kernel/KMain.HC,StartOS");)");
  test.wait_text("try ExeFile");
  test.snapshot("doldoc-original-source-link");
  test.key("shift-esc");
  test.cmd(R"(CDoc *link_doc=DocRead("::/Doc/Source/Kernel/KLoad.HC.Z");)");
  test.cmd(R"("Archived drive link %d\n",DocLinkChk(link_doc,"FF:D:/Kernel/KStart32.HC,CPatchTableAbsAddr");)");
  test.wait_text("Archived drive link 1");
  test.cmd("DocDel(link_doc);");
  test.enter_setup(R"(Ed("HI:Circular Queue");)");
  test.wait_text("Data Types/Circular Queue");
  test.snapshot("doldoc-source-topic");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ST_LINK_TYPES");)");
  test.wait_text("DefineLstLoadCpp(\"ST_LINK_TYPES\"");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:progress4_max");)");
  test.wait_text("I64 progress4_max;");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ToUpper");)");
  test.wait_text("IC_TOUPPER I64 ToUpper");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:Bsf");)");
  test.wait_text("IC_BSF I64 Bsf(");
  test.key("shift-esc");
  test.cmd("I64 bsf_line,bt_line,len_line;");
  test.cmd(R"(EdLinkCvt("MN:Bsf",,,&bsf_line);EdLinkCvt("MN:Bt",,,&bt_line);)");
  test.cmd(R"(EdLinkCvt("MN:StrLen",,,&len_line);)");
  test.cmd(R"("Source rows %d %d %d\n",bsf_line,bt_line,len_line;)");
  test.wait_text("Source rows 10 14 61");
  test.enter_setup("U8 *source_path;");
  auto verify_source=[&](const std::string &link,const std::string &path) {
    test.cmd("DocClear(,1);");
    test.enter_setup("source_path=DocLinkFile(\""+link+"\");");
    test.cmd(R"("Source path %d %s\n",*source_path==blkdev.boot_drv_let,source_path+1;)");
    auto output=test.visible(test.wait_text("Source path 1 :/"));
    if (output.find("Source path 1 :/"+path)==std::string::npos)
      throw std::runtime_error("Wrong destination for "+link+"\n"+output);
    test.cmd("Free(source_path);");
  };
  verify_source("MN:Bsf","Kernel/KernelB.HH.Z");
  verify_source("MN:progress4_max","Kernel/KernelB.HH.Z");
  verify_source("MN:IC_ADD","Compiler/CompilerA.HH.Z");
  verify_source("MN:KeyDevInit","Kernel/KeyDev.UCPP");
  verify_source("MN:EdInsLink","Adam/DolDoc/DocWidgetWiz.UCPP");
  verify_source("MN:LexGetChar","Compiler/Lex.asm");
  verify_source("FI:::/Kernel/KMain.HC","Doc/Source/Kernel/KMain.HC.Z");
  test.enter_setup(R"(Ed("MN:SysGrInit");)");
  test.wait_text("static bool SysGrInit()");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("MN:ICU8");)");
  test.wait_text("HOLYC_CPP ICU8HC,ICU8Cpp,2");
  test.key("shift-esc");
  verify_source("MN:ChkDskConfirm","Adam/ABlkDev/DskChk.HC");
  verify_source("MN:ROUND_DRV_TO","Adam/ABlkDev/DskPrt.HC");
  verify_source("MN:ChkDsk","Doc/Source/Adam/ABlkDev/ChkDsk.HC.Z");
  verify_source("FI:::/Doc/Source/Adam/Gr/GrMV.HC","Doc/Source/Adam/Gr/GrMV.HC.Z");
  test.enter_setup(R"(Ed("MN:RedSeaUnusedDrvSpace");)");
  test.wait_text("I64 RedSeaUnusedDrvSpace(U8 drv_let=0)");
  test.key("shift-esc");
  verify_source("MN:COptReg","Compiler/CompilerA.UHPP");
  verify_source("MN:CIntermediateCode","Kernel/KernelACompiler.UHPP");
  verify_source("MN:intermediate_code_table","Compiler/CInit.UCPP");
  test.enter_setup(R"(Ed("FF:::/Compiler/Asm.UCPP,PrsAsmInstCpp");)");
  test.wait_text("bool PrsAsmInstCpp(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Compiler/Asm.HC,PrsAsmInst");)");
  test.wait_text("Bool PrsAsmInst(");
  test.key("shift-esc");
  verify_source("MN:EdMoreCB","Adam/DolDoc/DocEd.asm");
  verify_source("MN:DocCaptureUndo","Adam/DolDoc/DocFile.asm");
  verify_source("MN:EdLinkCvt","Adam/DolDoc/DocLink.asm");
  verify_source("MN:CAlloc","Kernel/Mem/MAllocFree.asm");
  verify_source("MN:DocTreeWrite","Kernel/KUtils.asm");
  test.enter_setup(R"(Ed("MN:COptReg");)");
  test.wait_text("struct COptReg");
  test.key("shift-esc");
  verify_source("FI:::/Doc/Source/Kernel/KernelB.HH","Doc/Source/Kernel/KernelB.HH.Z");
  test.enter_setup(R"(Ed("FF:::/Kernel/KernelB.HH,IC_QUE_INS");)");
  test.wait_text("IC_QUE_INS U0 QueIns(");
  test.key("shift-esc");
  test.enter_setup(R"(Ed("FF:::/Adam/TaskSettings.HC,SettingsPush");)");
  test.wait_text("CTaskSettings *SettingsPush(");
  test.key("shift-esc");
  test.cmd("U0 LinkTargetProbe() {}");
  test.cmd(R"(CHashFun *link_sym=HashFind("LinkTargetProbe",Fs->hash_table,HTT_FUN);)");
  test.cmd(R"(U8 *saved_link=link_sym->src_link,*link_word=NULL; I64 link_num;)");
  test.cmd(R"(link_sym->src_link="DN:word,3";)");
  test.cmd(R"(EdLinkCvt("MN:LinkTargetProbe",&link_word,,&link_num);)");
  test.cmd(R"(link_sym->src_link=saved_link;)");
  test.cmd(R"("Nested definition %s %d\n",link_word,link_num;)");
  test.wait_text("Nested definition word 3");
  test.cmd("Free(link_word);");
  test.enter_setup(R"(Ed("FF:::/Doc/ChgLog.DD,Profanity");)");
  const auto change = test.visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("Added chk for Profanity")!=std::string::npos;
  }, "Missing the historical changelog link", 900));
  test.click_cell(change.find("Added chk for Profanity") + sizeof("Added chk for ") - 1,mouse);
  test.wait_text("public I64 Profanity(");
  test.snapshot("doldoc-history-link");
  test.key("shift-esc");
  test.key("shift-esc");
  std::cout<<"DolDoc opened native code, installed HolyC headers and the source archive\n";
}
