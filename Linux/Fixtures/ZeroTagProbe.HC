// Kernel/KExcept.HC in Terry A. Davis's TempleOS permits a zero exception tag.
I64 ZeroTagRaise()
{
  throw(0,TRUE);
  return 1;
}

U0 ZeroTagProbe()
{
  I64 bits=0;
  CDoc *doc=DocNew;
  CCmpCtrl *cc;
  CMenu *m;
  Bool old;
  try
    ExePrint("ZeroTagRaise;");
  catch {
    if (!Fs->except_ch) bits|=1;
    Fs->catch_except=TRUE;
  }
  old=LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  try
    InStr("ZeroTagRaise;");
  catch {
    if (!Fs->except_ch) bits|=2;
    Fs->catch_except=TRUE;
  }
  LBEqu(&Fs->task_flags,TASKf_INPUT_FILTER_TASK,old);
  try
    EdLinkCvt("AD:ZeroTagRaise");
  catch {
    if (!Fs->except_ch) bits|=4;
    Fs->catch_except=TRUE;
  }
  DocPrint(doc,"ZeroTagRaise;");
  try
    ExeDoc(doc);
  catch {
    if (!Fs->except_ch) bits|=8;
    Fs->catch_except=TRUE;
  }
  DocDel(doc);
  doc=DocNew;
  DocTreeWrite(doc,"Test",TRUE,"ZeroTagRaise;\n");
  try
    DocTreeExe(doc,"Test");
  catch {
    if (!Fs->except_ch) bits|=16;
    Fs->catch_except=TRUE;
  }
  DocDel(doc);
  doc=DocNew;
  DocPrint(doc,"#exe { ZeroTagRaise; };");
  try
    ExeDoc(doc);
  catch {
    if (!Fs->except_ch) bits|=32;
    Fs->catch_except=TRUE;
  }
  DocDel(doc);
  doc=DocNew;
  try {
    if (!DocTreeExe(doc,"Missing") && !ExeDoc(doc)) bits|=64;
    DocPrint(doc,"throw('Break',TRUE);");
    if (!ExeDoc(doc)) bits|=128;
    if (!ExePrint("throw('Compiler',TRUE);")) bits|=256;
    if (ExePrint("40+2;")==42) bits|=512;
  } catch
    Fs->catch_except=TRUE;
  DocDel(doc);
  try
    MenuDel(MenuNew("Root { Item(,ZeroTagRaise()); }"));
  catch {
    if (!Fs->except_ch) bits|=1024;
    Fs->catch_except=TRUE;
  }
  cc=CmpCtrlNew("Item(,,ZeroTagRaise());",CCF_DONT_FREE_BUF);
  Lex(cc);
  try
    MenuDelSub(MenuNewSub(cc,Fs));
  catch {
    if (!Fs->except_ch) bits|=2048;
    Fs->catch_except=TRUE;
  }
  CmpCtrlDel(cc);
  m=MenuNew("Good(,6*7);");
  if (m && m->sub && m->sub->arg1==42) bits|=4096;
  MenuDel(m);
  "Zero tag %X DONE\n",bits;
}

ZeroTagProbe;
