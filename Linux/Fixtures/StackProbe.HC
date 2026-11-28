// Exercises Terry A. Davis's stack and caller routines in Kernel/KDbg.HC.
Bool stack_probe_ready,stack_probe_stop;

Bool StackProbeInner()
{
  I64 off;
  U8 *a=Caller(0),*b=TaskCaller,*c=TaskCaller(,1);
  CHash *self=HashFind("StackProbeInner",Fs->hash_table,HTT_FUN);
  CHash *outer=HashFind("StackProbeLive",Fs->hash_table,HTT_FUN);
  return self && outer && FunSegFind(a,&off)==self &&
      FunSegFind(b,&off)==self && FunSegFind(c,&off)==outer;
}

Bool StackProbeLive()
{
  return StackProbeInner;
}

U0 StackProbePause()
{
  U64 words[40];
  words[0]=0xC0FEE;
  stack_probe_ready=TRUE;
  while (!stack_probe_stop)
    Yield;
  if (words[0]!=0xC0FEE)
    stack_probe_ready=FALSE;
}

U0 StackProbeChild(I64)
{
  StackProbePause;
}

Bool StackProbeReport(CTask *child)
{
  CDoc *save=Fs->put_doc,*doc=DocNew;
  CHashTable *old=Fs->hash_table;
  U8 *text;
  Bool okay=FALSE;
  if (!doc)
    return FALSE;
  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  StkRep(child);
  CallerRep(,child);
  Fs->put_doc=save;
  text=DocSave(doc);
  if (text)
    okay=StrMatch("[RSP+0000]: ",text) &&
         StrMatch("[RSP+00F8]: ",text) &&
         StrMatch("CallerRep:",text) &&
         StrMatch("StackProbePause",text) &&
         StrMatch("StackProbeChild",text) && Fs->hash_table==old;
  Free(text);
  DocDel(doc);
  return okay;
}

U0 StackProbe()
{
  CTaskStk *stk=Fs->stk;
  U8 *base=&stk->stk_base,*top=base+stk->stk_size,*rsp,*saved_ip;
  U8 **saved_bp;
  CTask *child;
  I64 i,checks=0,unused,flags=GetRFlags;
  U8 *ret_ip=HashVal(HashFind("_RET",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  if (sizeof(CTaskStk)==24 && offset(CTaskStk.stk_base)==24 &&
      ret_ip && ChkCodePtr(ret_ip) && ChkCodePtr(&StackProbeChild) &&
      !ChkCodePtr(1) && ChkOnStk(base) && !ChkOnStk(ret_ip) &&
      ChkOnStk(base,Fs) && ChkOnStk(top,Fs) &&
      !ChkOnStk(base-1,Fs) && !ChkOnStk(top+1,Fs))
    checks|=1;
  rsp=GetRSP;
  unused=UnusedStk;
  if (ChkOnStk(rsp,Fs) && ChkOnStk(GetRBP,Fs) && unused>0 &&
      unused<=stk->stk_size && (rsp-base)-unused==56)
    checks|=2;
  if (StackProbeLive)
    checks|=4;
  if (!(0x200&(flags^GetRFlags)))
    checks|=0x40;

  stack_probe_ready=stack_probe_stop=FALSE;
  child=Spawn(&StackProbeChild,0,"Stack probe child",,Fs);
  if (child) {
    for (i=0;i<2048 && !stack_probe_ready && TaskValidate(child);i++)
      Yield;
    if (stack_probe_ready && TaskValidate(child)) {
      Suspend(child);
      base=&child->stk->stk_base;
      rsp=child->rsp;
      saved_bp=child->rbp;
      saved_ip=TaskCaller(child,0,TRUE);
      if (child->rip==ret_ip && saved_ip && saved_ip==*(rsp(U8 **)) &&
          saved_ip==TaskCaller(child) && UnusedStk(child)==rsp-base)
        checks|=8;
      if (ChkOnStk(saved_bp,child) && saved_bp[1] &&
          TaskCaller(child,1,TRUE)==saved_bp[1])
        checks|=0x10;
      if (StackProbeReport(child))
        checks|=0x20;
      stack_probe_stop=TRUE;
      Suspend(child,FALSE);
    } else
      stack_probe_stop=TRUE;
  }
  "Stack report checks %X\n",checks;
}
