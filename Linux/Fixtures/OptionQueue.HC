// Compiler/CMisc.HC reads Fs->last_cc. Compiler/CMain.HC copies opts
// into ExePutS and ExePutS2, while CmpBuf starts with Lex.HC's defaults.
// CmpHeapFrames already declared CmpBuf when these checks share a task.
#ifndef CmpBuf
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

I64 oq_ids[12]={OPTf_ECHO,OPTf_TRACE,OPTf_WARN_UNUSED_VAR,OPTf_WARN_PAREN,
    OPTf_WARN_DUP_TYPES,OPTf_WARN_HEADER_MISMATCH,OPTf_EXTERNS_TO_IMPORTS,
    OPTf_KEEP_PRIVATE,OPTf_NO_REG_VAR,OPTf_GLBLS_ON_DATA_HEAP,
    OPTf_NO_BUILTIN_CONST,OPTf_USE_IMM64};
I64 oq_mask,oq_defaults,oq_aot;
CCmpCtrl *oq_parent,*oq_child;

I64 OqLeaf()
{
  CCmpCtrl *cc=Fs->last_cc;
  I64 bits=0;
  if (cc!=oq_child && cc->last==oq_child && oq_child->next==cc) bits|=1;
  if (cc->opts==(oq_mask|1<<OPTf_KEEP_PRIVATE) && !cc->pass_trace &&
      !cc->saved_pass_trace) bits|=2;
  if (Option(OPTf_NO_REG_VAR,FALSE) && !GetOption(OPTf_NO_REG_VAR)) bits|=4;
  return bits;
}

I64 OqNested()
{
  CCmpCtrl *cc=Fs->last_cc;
  I64 bits=0;
  oq_child=cc;
  if (cc!=oq_parent && cc->last==oq_parent && oq_parent->next==cc) bits|=1;
  if (cc->opts==oq_mask && !cc->pass_trace && !cc->saved_pass_trace) bits|=2;
  if (!Option(OPTf_KEEP_PRIVATE,TRUE) && GetOption(OPTf_KEEP_PRIVATE)) bits|=4;
  if (ExePutS2("OqLeaf;")==7) bits|=8;
  if (Fs->last_cc==cc && GetOption(OPTf_NO_REG_VAR) &&
      cc->opts==(oq_mask|1<<OPTf_KEEP_PRIVATE)) bits|=16;
  return bits;
}

U0 OqStream()
{
  CCmpCtrl *cc=Fs->last_cc;
  if (cc->last==oq_parent && cc->opts==oq_defaults) oq_aot|=1;
  if (cc->flags&CCF_EXE_BLK && !(cc->flags&CCF_AOT_COMPILE) &&
      cc->htc.next && cc->htc.next->old_flags&CCF_AOT_COMPILE) oq_aot|=2;
  if (!Option(OPTf_NO_BUILTIN_CONST,TRUE)) oq_aot|=4;
  if (StreamExePrint("OQ_LOCAL+2;")==42) oq_aot|=8;
  if (Fs->last_cc==cc && GetOption(OPTf_NO_BUILTIN_CONST)) oq_aot|=16;
}

U0 OqCompile()
{
  I64 err=-1,warn=-1;
  CAOT *a=CmpBuf("#define OQ_LOCAL 40\n#exe {OqStream;}\n42;\n",,&err,&warn);
  CAOTImportExport *ie;
  if (!a) return;
  if (!err && !warn && a->buf && !a->abss && Call(a->buf)==42) oq_aot|=32;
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

U0 OptionQueue()
{
  I64 i,n,all=0,bits=0,prior,old;
  CCmpCtrl *outer=Fs->last_cc,*cc=CmpCtrlNew("",CCF_DONT_FREE_BUF);
  old=outer->opts;
  oq_parent=cc;
  oq_defaults=1<<OPTf_WARN_UNUSED_VAR|1<<OPTf_WARN_HEADER_MISMATCH;
  if (cc->opts==oq_defaults) bits|=1;
  QueIns(cc,outer);
  for (i=0;i<12;i++) {
    n=oq_ids[i];
    prior=Bt(&oq_defaults,n);
    if (GetOption(n)==prior && Option(n,!prior)==prior &&
        cc->opts==(oq_defaults^1<<n) && GetOption(n)==!prior &&
        Option(n,prior)==!prior && cc->opts==oq_defaults)
      all|=1<<i;
    cc->opts=oq_defaults;
  }
  if (!Echo(ON) && Echo(OFF) && !Trace(ON) && Trace(OFF)) bits|=2;
  if (!PassTrace(0x413) && PassTrace(0)==0x413 && !cc->pass_trace &&
      cc->saved_pass_trace==0x413) bits|=4;
  Option(OPTf_WARN_UNUSED_VAR,FALSE);
  Option(OPTf_NO_REG_VAR,TRUE);
  Option(OPTf_USE_IMM64,TRUE);
  Option(OPTf_GLBLS_ON_DATA_HEAP,TRUE);
  oq_mask=cc->opts;
  if (ExePutS("OqNested;")==31) bits|=8;
  if (ExePutS2("OqNested;")==31) bits|=16;
  oq_aot=0;
  OqCompile;
  if (cc->opts==oq_mask && cc->saved_pass_trace==0x413 && Fs->last_cc==cc)
    bits|=32;
  QueRem(cc);
  CmpCtrlDel(cc);
  if (Fs->last_cc==outer && outer->opts==old) bits|=64;
  "Option queue %X %X %X DONE\n",all,bits,oq_aot;
}

OptionQueue;
