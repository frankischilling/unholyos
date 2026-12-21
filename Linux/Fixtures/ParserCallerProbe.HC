// Check the live HolyC callers of Terry A. Davis's compiler diagnostics.
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
extern U0 ParenWarning(CCmpCtrl *cc);
extern Bool AsmStoreNum(CCmpCtrl *cc,CAsmNum2 *n,I64 cnt,Bool U8_avail);
extern U0 AsmResolve(CCmpCtrl *cc,CAsmUnresolvedRef *ref,U8 *label,Bool undefined);

I64 PCValue()
{
  return 42;
}

I64 PCInner(CCmpCtrl *cc)
{
  CAsmNum2 n;
  CAsmUnresolvedRef ref;
  I64 bits=0;
  cc->opts|=1<<OPTf_WARN_PAREN;
  ParenWarning(cc);
  cc->opts&=~(1<<OPTf_WARN_PAREN);
  ParenWarning(cc);
  if (cc->warning_cnt==1) bits|=1;
  MemSet(&n,0,sizeof(CAsmNum2));
  n.U8_cnt=4;
  n.num.i=42;
  n.rel=4;
  if (!AsmStoreNum(cc,&n,2,TRUE) && cc->warning_cnt==2 && cc->aotc->rip==4)
    bits|=2;
  MemSet(&ref,0,sizeof(CAsmUnresolvedRef));
  ref.machine_code=&PCValue;
  ref.rip=4;
  ref.rel_rip=166;
  ref.line_num=37;
  ref.type=IET_REL_I32;
  ref.U8_avail=TRUE;
  AsmResolve(cc,&ref,"near",FALSE);
  if (cc->aotc->bin->body[4]==132 && cc->warning_cnt==2) bits|=4;
  ref.rip=8;
  ref.type=IET_REL_I8;
  ref.rel_rip=171;
  try {
    AsmResolve(cc,&ref,"far",FALSE);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1 && !cc->aotc->bin->body[8])
      bits|=8;
    Fs->catch_except=TRUE;
  }
  return bits;
}

I64 PCOuter(CCmpCtrl *cc)
{
  return PCInner(cc);
}

I64 PCGlobal()
{
  U8 *src="asm {\n JMP I32 PC_NEXT\n NOP\nPC_NEXT::\n RET\n}\n";
  I64 errors=-1,warnings=-1,bits=0;
  CAOT *a=CmpBuf(src,,&errors,&warnings);
  CAOTImportExport *ie;
  if (a) {
    if (!errors && !warnings && a->aot_U8s==7 && a->buf[0]==0xE9 &&
        a->buf[1](U32)==1 && a->buf[5]==0x90 && a->buf[6]==0xC3)
      bits|=16;
    while ((ie=a->next_ie)!=&a->next_ie) {
      QueRem(ie);
      Free(ie->str);
      Free(ie->src_link);
      Free(ie);
    }
    LinkedLstDel(a->abss);
    Free(a->buf);
    QueRem(a);
    Free(a);
  }
  ExePutS(src);
  return bits;
}

U0 ParserCallerProbe()
{
  CCmpCtrl *cc=CmpCtrlNew("test;",CCF_DONT_FREE_BUF);
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  I64 bits;
  Lex(cc);
  cc->aotc=ctrl;
  ctrl->bin=CAlloc(sizeof(CAOTBinBlk));
  ctrl->last_label="scope";
  bits=PCOuter(cc);
  Free(ctrl->bin);
  Free(ctrl);
  CmpCtrlDel(cc);
  bits|=PCGlobal;
  // A redraw during a long diagnostic can pan the document horizontally.
  DocPut->line_start_col=0;
  "Parser callers %X DONE\n",bits;
}
ParserCallerProbe;
