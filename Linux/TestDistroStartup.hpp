#pragma once

static void WaitDistroDesktop(CCharacterGraphicsTest &test,const char *prompt,
                             bool optional_tour=false)
{
  if (test.reference) {
    test.WaitDesktop(prompt,false,optional_tour);
    return;
  }
  Check(test.boot.find("UnholyOS: PS/2 heap FIFOs") == std::string::npos &&
            test.boot.find("UnholyOS: text base") == std::string::npos,
        "Distribution kernel ran fixture instrumentation");
  test.base = ReadPhysical<1>(
      test.vm, ReadBootExport(test.vm,"gr") + offsetof(CGrGlbls, text_base))[0];
  Check(test.in_memory(test.base, sizeof(CCharacterGraphicsTest::Cells)),
        "Invalid distribution graphics text layer");
  test.wait_text(prompt);
}

// The instrumented and account fixtures have their own startup jobs. Read
// just the RedSea root so a renamed distribution still gets the DVD prompts.
static bool DistroOnce(const fs::path &media)
{
  std::ifstream file(media,std::ios::binary|std::ios::ate);
  file.exceptions(std::ios::badbit|std::ios::failbit);
  const uint64_t bytes=file.tellg();
  auto read=[&](uint64_t pos,Bytes &buf) {
    file.seekg(pos);
    file.read(reinterpret_cast<char *>(buf.data()),buf.size());
  };
  Bytes sector(512);
  read(88*512,sector);
  const auto root=ReadLE(sector,24,8);
  Check(root>=89 && root<bytes/512,"Unexpected DVD root");
  read(root*512,sector);
  const auto size=ReadLE(sector,48,8);
  Check(size>=512 && size%512==0 && size<=bytes-root*512,"Invalid DVD root extent");
  Bytes entries(size);
  read(root*512,entries);
  return FindRedSeaEntryOrZero(entries,0,"Once.HC.Z");
}

static void AnswerDistroOnce(CCharacterGraphicsTest &test,bool hard_drive,bool capture)
{
  if (!hard_drive) {
    test.wait_text("Install onto hard drive (y or n)?");
    if (capture) test.snapshot("install-prompt");
    test.key("n");
  }
  test.wait_text("Take Tour(y or n)?");
  if (capture) test.snapshot("tour-prompt");
  test.key("n");
  const auto text=test.visible(test.wait_text("Take Tour(y or n)? NO"));
  if (capture) {
    std::ofstream(test.dir/"once.txt")<<text;
    Check(text.find(hard_drive ? "Tip of the Day" : "Install onto hard drive (y or n)? NO")!=
          text.npos,"Once did not show the boot source prompts");
  }
}

static void DistroStartup(CCharacterGraphicsTest &test,const fs::path &media,
                          std::string_view mode,bool hard_drive,bool capture)
{
  WaitDistroDesktop(test,hard_drive && !test.reference ? "D:/Home>" : "T:/Home>",
                    mode=="--account-home-reference");
  if (test.reference)
    return;
  if (mode=="--original-startup" || mode=="--original-startup-hd")
    capture=true;
  if (hard_drive || DistroOnce(media))
    AnswerDistroOnce(test,hard_drive,capture);
  else
    Check(!capture,"Missing Once.HC.Z on the live DVD");
}

static void VerifyOriginalStartup(CCharacterGraphicsTest &test,bool hard_drive)
{
  Check(test.reference || test.boot.find("UnholyOS: Original StartOS.HC returned")!=std::string::npos,
        "Original StartOS.HC did not return to the kernel");
  test.vm.ResetDeadline(120s);
  test.wait_text("AutoComplete is in StandBy");
  auto command=[&](std::string_view text) {
    TypeTerminalCommand(test.vm,text);
    TerminalEnter(test.vm);
  };
  // Make room for the size and address checks in the first terminal.
  command(R"(AutoComplete(OFF);WinMax;Refresh(2);DocClear;"Adam startup %d %d\n",40+2,Bt(&sys_run_level,RLf_HOME);)");
  test.wait_text("Adam startup 42 1");
  command(R"(Refresh(2);U8 *adam_buf=MAlloc(24);"Adam heap %d %d %d %d\n",)"
           R"(_CFG_HEAP_DBG,sizeof(CMemUsed),sizeof(CMemUnused),MSize2(adam_buf)-MSize(adam_buf);)"
           "Free(adam_buf);");
  const bool debug=!test.reference && sizeof(CMemUsed)==48;
  test.wait_text(debug ? "Adam heap 1 48 40 48" : "Adam heap 0 16 16 16");
  if (hard_drive) {
    command(R"("Adam Tmp %d\n",DrvIsWritable && IsDir("/Tmp");)");
    test.wait_text("Adam Tmp 1");
  }
  command(R"(CHashFun *opt=HashFind("Option",Fs->hash_table,HTT_FUN);)");
  command(R"(Refresh(2);"Option %d %d %d\n",opt->arg_cnt,Bt(&opt->flags,Cf_EXTERN),)"
           R"(Bt(&opt->flags,Ff__EXTERN);)");
  test.wait_text("Option 2 0 0");
  command(R"(CHashGlblVar *gg=HashFind("gr",Fs->hash_table,HTT_GLBL_VAR);)");
  command(R"(CHashGlblVar *dd=HashFind("doldoc",Fs->hash_table,HTT_GLBL_VAR);)");
  command("I64 clean=!gg->flags&&!dd->flags&&!gg->import_name&&!dd->import_name;");
  command(R"(Refresh(2);"Adam globals %d %d %d %d %d\n",gg->data_addr==&gr,dd->data_addr==&doldoc,)"
           R"(gg->size,dd->size,clean;)");
  test.wait_text("Adam globals 1 1 10507 588 1");
  if (!test.reference) {
    command(R"("Shared %d %d\n",&gr==)"+std::to_string(ReadBootExport(test.vm,"gr"))+
             ",&doldoc=="+std::to_string(ReadBootExport(test.vm,"doldoc"))+";");
    test.wait_text("Shared 1 1");
  }
  // TermBttnNew gets these bounds from the sprite in WallPaper.HC.
  command(
      "CCtrl *term_ctrl=CtrlFindUnique(sys_winmgr_task,CTRLT_GENERIC);");
  command(R"("Term %d %d %d %d\n",term_ctrl->left,term_ctrl->top,)"
           "term_ctrl->right,term_ctrl->bottom;");
  const auto cells = test.wait_text("Term 599 455 639 479");
  std::ofstream(test.dir/"original-startup.txt") << test.visible(cells);
  test.snapshot("original-startup");
}
