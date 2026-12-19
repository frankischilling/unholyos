// Exercise the stack entries in Terry A. Davis's KInts.HC, KMisc.HC and KDbg.HC.
I64 irq_vector,irq_code;

I64 InterruptResume(I64 vector,I64 code)
{
  irq_vector=vector;
  irq_code=code;
  return 0;
}

U0 InterruptEntryProbe()
{
  U8 *(*make)(),*stubs,*p,*target,*stk=GetRSP;
  U0 (*tick)(CTask *),(*fault)(I64,I64),(*install)();
  I64 i,bits=0,flags,before,timer,(*saved)(...);
  CTask *owner,*focus,*debugger;
  Bool single;
  make=&IntFaultHndlrsNew;
  tick=&IntCore0TimerHndlr;
  fault=&Fault2;
  install=&IntInit2;
  stubs=(*make)();
  if (stubs && stubs!=dbg.int_fault_code && MSize(stubs)>=256*7) {
    bits|=1;
    p=dbg.int_fault_code;
    target=p+7+p[3](I32);
    for (i=0;i<256;i++) {
      p=stubs+7*i;
      if (p[0]!=0x6A || p[1]!=i || p[2]!=0xE9 || p+7+p[3](I32)!=target)
        break;
    }
    if (i==256) bits|=2;
  }
  Free(stubs);
  flags=GetRFlags;
  CLI
  p=dbg.int_fault_code;
  (*install)();
  if (p==dbg.int_fault_code && IntEntryGet(1)==p+7 && !(GetRFlags&0x200))
    bits|=4;
  before=cnts.jiffies;
  timer=cnts.timer;
  (*tick)(Fs);
  if (cnts.jiffies==before+1 && cnts.timer==timer+SYS_TIMER0_PERIOD+1)
    bits|=8;
  owner=dbg.focus_task;
  focus=sys_focus_task;
  debugger=Fs->dbg_task;
  saved=ext[EXT_DBG_RESUME];
  single=IsSingleUser;
  Fs->dbg_task=adam_task;
  ext[EXT_DBG_RESUME]=&InterruptResume;
  (*fault)(0x1D,0x1234567887654321);
  if (irq_vector==0x1D && irq_code==0x1234567887654321) bits|=16;
  if (!sys_focus_task && single==IsSingleUser && !(GetRFlags&0x200)) bits|=32;
  ext[EXT_DBG_RESUME]=saved;
  Fs->dbg_task=debugger;
  sys_focus_task=focus;
  dbg.focus_task=owner;
  SetRFlags(flags);
  if (GetRSP==stk) bits|=64;
  "Interrupt entries %X DONE\n",bits;
}

InterruptEntryProbe;
