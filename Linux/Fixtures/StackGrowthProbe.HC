CTaskStk *sgo_base,*sgo_outer;
I64 sgo_on_stack;
U64 sgo_flags;

I64 SGFixed(I64 a,I64 b,I64 c)
{
  return 100*a+10*b+c;
}

I64 SGCurrent()
{
  return Fs->stk==sgo_base;
}

I64 SGOnStack(I64 a,I64 b,I64 c)
{
  CTaskStk *stk=Fs->stk;
  U8 *rsp=GetRSP;
  if (stk!=sgo_base && stk->next_stk==sgo_base &&
      &stk->stk_base<=rsp<(&stk->stk_base)(U8 *)+stk->stk_size &&
      (&sgo_base->stk_base)(U8 *)<=sgo_base->stk_ptr<
        (&sgo_base->stk_base)(U8 *)+sgo_base->stk_size && UnusedStk>0)
    sgo_on_stack=1;
  return SGFixed(a,b,c);
}

I64 SGInner()
{
  return Fs->stk!=sgo_outer && Fs->stk->next_stk==sgo_outer;
}

I64 SGNested()
{
  sgo_outer=Fs->stk;
  Yield;
  return Fs->stk==sgo_outer && CallStkGrow(I64_MAX,0x8000,&SGInner) &&
         Fs->stk==sgo_outer;
}

I64 SGFlags()
{
  return (GetRFlags&0x200)==sgo_flags && Fs->stk->next_stk==sgo_base;
}

I64 SGEditLink()
{
  CTaskStk *stk=Fs->stk;
  if (stk==sgo_base || stk->next_stk!=sgo_base)
    return FALSE;
  stk->next_stk=NULL;
  sgo_base->stk_ptr=0;
  return TRUE;
}

I64 SGCaught()
{
  CTaskStk *stk=Fs->stk;
  I64 result=FALSE;
  try {
    throw('SGTest');
  } catch {
    result=Fs->except_ch=='SGTest' && Fs->stk==stk;
    Fs->catch_except=TRUE;
  }
  return result;
}

I64 SGCross()
{
  sgo_outer=Fs->stk;
  throw('SGCross');
  return 0;
}

U0 StackGrowthProbe()
{
  I64 checks=0,rsp,after,result,unused,used,normal_released,base_ptr;
  U64 flags=GetRFlags;
  sgo_base=Fs->stk;

  if (CallStkGrow(0,0,&SGCurrent)) checks|=1;
  rsp=GetRSP;
  result=CallStkGrow(0,0,&SGFixed,4,2,1);
  after=GetRSP;
  if (result==421 && after==rsp) checks|=2;
  else "Fast %d %d\n",result,after-rsp;

  used=TaskMemUsed;
  rsp=GetRSP;
  result=CallStkGrow(I64_MAX,0x8000,&SGOnStack,4,2,1);
  after=GetRSP;
  normal_released=TaskMemUsed==used;
  if (result==421 && sgo_on_stack && Fs->stk==sgo_base && after==rsp) checks|=4;
  else "Grow %d %d %d\n",result,sgo_on_stack,after-rsp;
  if (CallStkGrow(I64_MAX,0x8000,&SGNested) && Fs->stk==sgo_base) checks|=8;
  sgo_flags=GetRFlags&0x200;
  if (CallStkGrow(I64_MAX,0x8000,&SGFlags) &&
      (GetRFlags&0x200)==sgo_flags) checks|=16;
  sgo_flags=0;
  CLI;
  if (CallStkGrow(I64_MAX,0x8000,&SGFlags) && !(GetRFlags&0x200)) checks|=32;
  SetRFlags(flags);
  rsp=GetRSP;
  result=CallStkGrow(I64_MAX,0x8000,&SGCaught);
  after=GetRSP;
  if (result && Fs->stk==sgo_base && after==rsp) checks|=64;
  else "Catch %d %d\n",result,after-rsp;

  unused=UnusedStk;
  if (CallStkGrow(unused-256,0x8000,&SGCurrent) &&
      !CallStkGrow(unused+256,0x8000,&SGCurrent)) checks|=128;
  // The earlier scheduler yield can also change this task's heap use.
  used=TaskMemUsed;
  try {
    CallStkGrow(I64_MAX,0x8000,&SGCross);
  } catch {
    if (Fs->except_ch=='SGCross' && Fs->stk==sgo_outer &&
        Fs->stk->next_stk==sgo_base) checks|=256;
    Fs->catch_except=TRUE;
  }
  if (Fs->stk==sgo_outer) {
    // A catch on the earlier stack skips the callee's return cleanup.
    flags=GetRFlags;
    CLI;
    Fs->stk=sgo_base;
    SetRFlags(flags);
    Free(sgo_outer);
  }
  if (normal_released && TaskMemUsed==used) checks|=512;
  else "Heap %d %d\n",normal_released,TaskMemUsed-used;
  base_ptr=sgo_base->stk_ptr;
  flags=GetRFlags;
  CLI;
  rsp=GetRSP;
  result=CallStkGrow(I64_MAX,0x8000,&SGEditLink);
  after=GetRSP;
  if (result && Fs->stk==sgo_base && !sgo_base->stk_ptr && after==rsp)
    checks|=1024;
  sgo_base->stk_ptr=base_ptr;
  SetRFlags(flags);

  "Stack growth %X DONE\n",checks;
}
StackGrowthProbe;
