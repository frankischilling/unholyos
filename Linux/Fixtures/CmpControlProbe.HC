U0 CmpControlProbe()
{
  I64 checks=0,result;
  CCmpCtrl *cc=CmpCtrlNew("40+2;",CCF_DONT_FREE_BUF);
  CLexFile *file=cc->lex_include_stk;

  if (sizeof(CCmpCtrl)==472 && offset(CCmpCtrl.error_cnt)==344 &&
      offset(CCmpCtrl.warning_cnt)==352 && offset(CCmpCtrl.pmt_line)==464)
    checks|=1;
  if (MSize(cc)==472 && MSize2(cc)==488 && MSize(file)==80)
    checks|=2;
  if (CmpCtrlSize(cc)==MSize2(cc)+MSize2(file)+MSize2(file->full_name))
    checks|=4;
  if (!cc->error_cnt && !cc->warning_cnt && !cc->pmt_line)
    checks|=8;
  CmpCtrlDel(cc);

  if (ExePutS("MSize(Fs->last_cc);")==472)
    checks|=16;

  cc=CmpCtrlNew("U0 CmpControlWarnProbe(){return 3;}",
        CCF_DONT_FREE_BUF|CCF_JUST_LOAD);
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  result=ExeCmdLine(cc);
  if (result && !cc->error_cnt && cc->warning_cnt==1)
    checks|=32;
  QueRem(cc);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("CmpControlMissingSymbol;",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  try {
    Lex(cc);
    ExeCmdLine(cc);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt && !cc->warning_cnt)
      checks|=64;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("#exe {throw('CProbe');}\n0;",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  try
    Lex(cc);
  catch {
    if (Fs->except_ch=='CProbe')
      checks|=128;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);
  "Compiler control %X DONE\n",checks;
}
CmpControlProbe;
