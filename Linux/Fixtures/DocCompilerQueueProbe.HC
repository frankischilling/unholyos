I64 DocQueueValue()
{
  if (!GetOption(OPTf_WARN_UNUSED_VAR))
    return 42;
  return -1;
}

U0 DocCompilerQueueProbe()
{
  I64 checks=0;
  CCmpCtrl *head=&Fs->next_cc,*parent=Fs->last_cc,*cc;
  CDoc *doc=DocNew;
  CLexFile *file;

  if (offset(CTask.next_cc)==0x400 && offset(CTask.last_cc)==0x408 &&
      offset(CCmpCtrl.next)==0 && offset(CCmpCtrl.last)==8 &&
      offset(CCmpCtrl.opts)==320)
    checks|=1;
  DocPrint(doc,"DocQueueValue();\n");
  DocRecalc(doc);
  cc=CmpCtrlNew(,CCF_DONT_FREE_BUF);
  cc->opts=parent->opts&~(1<<OPTf_WARN_UNUSED_VAR);
  QueIns(cc,parent);
  if (Fs->last_cc==cc && cc->next==head && cc->last==parent &&
      parent->next==cc)
    checks|=2;
  file=cc->lex_include_stk;
  Free(file->full_name);
  LexAttachDoc(cc,file,doc);
  Lex(cc);
  if (ExeCmdLine(cc)==42 && Fs->last_cc==cc)
    checks|=4;
  QueRem(cc);
  CmpCtrlDel(cc);
  if (Fs->last_cc==parent && parent->next==head &&
      doc->doc_signature==DOC_SIGNATURE_VAL)
    checks|=8;
  DocDel(doc);

  cc=CmpCtrlNew("I64 DocQueueLoaded() {return 29;}\nthrow('DocQueue',TRUE);",
      CCF_DONT_FREE_BUF|CCF_JUST_LOAD);
  QueIns(cc,parent);
  Lex(cc);
  if (ExeCmdLine(cc)==TRUE && ExePutS("DocQueueLoaded();")==29)
    checks|=16;
  QueRem(cc);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("throw('DocQueue',TRUE);",CCF_DONT_FREE_BUF);
  QueIns(cc,parent);
  try {
    Lex(cc);
    ExeCmdLine(cc);
  } catch {
    if (Fs->except_ch=='DocQueue' && Fs->last_cc==cc)
      checks|=32;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);
  if (Fs->last_cc==parent && parent->next==head)
    checks|=64;

  cc=CmpCtrlNew("I64 =;",CCF_DONT_FREE_BUF|CCF_JUST_LOAD);
  QueIns(cc,parent);
  try {
    Lex(cc);
    ExeCmdLine(cc);
  } catch {
    if (Fs->except_ch=='Compiler' && Fs->last_cc==cc)
      checks|=128;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);
  if (RLf_DOC==13 && RLF_DOC==1<<RLf_DOC && Bt(&sys_run_level,RLf_DOC) &&
      RLf_FULL_HEAPS==7 && RLF_FULL_HEAPS==0x50)
    checks|=256;
  "Doc compiler queue %X DONE\n",checks;
}

DocCompilerQueueProbe;
