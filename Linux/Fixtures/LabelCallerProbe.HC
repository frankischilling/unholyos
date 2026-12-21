// Label cleanup in Terry A. Davis's Compiler/PrsLib.HC and PrsStmt.HC.
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
extern U0 COCInit(CCmpCtrl *cc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);

I64 LCDelete(CCmpCtrl *cc)
{
  CCodeMisc *lb;
  COCInit(cc);
  lb=COCMiscNew(cc,CMT_GOTO_LABEL);
  lb->str=StrNew("lc_first");
  lb=COCMiscNew(cc,CMT_ASM_LABEL);
  lb->str=StrNew("lc_asm");
  lb->flags=CMF_DEFINED;
  lb=COCMiscNew(cc,CMT_GOTO_LABEL);
  lb->str=StrNew("lc_last");
  try {
    COCDel(cc,&cc->coc);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Compiler' && cc->warning_cnt==1 && cc->error_cnt==1)
      return 1;
  }
  return 0;
}

I64 LCQueue(CCmpCtrl *cc)
{
  return LCDelete(cc);
}

I64 LCProject(U8 *src,I64 warnings)
{
  I64 errors=-1,cnt=-1;
  CAOT *a=CmpBuf(src,,&errors,&cnt);
  return !a && errors==1 && cnt==warnings;
}

U0 LabelCallerProbe()
{
  CCmpCtrl *cc=CmpCtrlNew("test;",CCF_DONT_FREE_BUF);
  I64 bits;
  Lex(cc);
  bits=LCQueue(cc);
  CmpCtrlDel(cc);
  if (LCProject("I64i LCBad(I64i n){if(n) goto lc_x;lc_free: goto lc_y;return n;}\n",1))
    bits|=2;
  if (LCProject("I64i LCDup(){lc_d: lc_d: return 1;}\n",0))
    bits|=4;
  ExePutS("I64 LCGood(I64 n){lc_a: n++;lc_b: return n;}\n");
  if (ExePutS("LCGood(41);")==42)
    bits|=8;
  if (LCProject("I64i LCIf(){if(1) goto 7;return 0;}\n",0))
    bits|=16;
  if (LCProject("I64i LCWhile(){while(1) goto 8;return 0;}\n",0))
    bits|=32;
  if (LCProject("I64i LCDo(){do goto 9;while(1);return 0;}\n",0))
    bits|=64;
  if (LCProject("I64i LCFor(){for(;1;) goto 10;return 0;}\n",0))
    bits|=128;
  if (LCProject("I64i LCSwitch(){switch(1){case 1: goto 11;}return 0;}\n",0))
    bits|=256;
  ExePutS("U0 LCTry(){try return 12;catch return 13;}\n");
  if (LCProject("I64i Invalid(I64i n){if(n) goto missing1;unused1: n++;unused2: goto missing2;return n;}",1))
    bits|=512;
  DocPut->line_start_col=0;
  "Label callers %X DONE\n",bits;
}
LabelCallerProbe;
