// Exercise the boundary between Kernel/Job.HC and Kernel/SerialDev/Message.HC.
U0 JobInputProbe()
{
  I64 flags,bits=0,a,b,res=-1;
  CJob *first,*second,*last;

  FlushMsgs;
  flags=GetRFlags;
  CLI
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'a',30,0);
  first=TaskExe(Fs,Fs,"6*7;",0);
  second=TaskExe(Fs,NULL,"11*3;",0);
  TaskMsg(Fs,NULL,MSG_KEY_UP,'a',30,0);
  last=TaskExe(Fs,Fs,"13*5;",0);
  if (!JobsHndlr(flags) && !JobResScan(first,&res) && !res &&
      !Bt(&first->flags,JOBf_DISPATCHED))
    bits|=1;
  if (ScanMsg(&a,&b,1<<MSG_KEY_DOWN)==MSG_KEY_DOWN && a=='a' && b==30 &&
      !Bt(&first->flags,JOBf_DISPATCHED))
    bits|=2;
  if (ScanMsg(&a,&b,1<<MSG_KEY_UP)==MSG_KEY_UP && a=='a' && b==30 &&
      !Bt(&last->flags,JOBf_DISPATCHED))
    bits|=4;
  if (JobResScan(second,&res) && res==33)
    bits|=8;
  if (JobResScan(first,&res) && res==42)
    bits|=16;
  if (JobsHndlr(flags)==1 && JobResScan(last,&res) && res==65)
    bits|=32;
  if (!(GetRFlags&0x200) && !Bt(&Fs->srv_ctrl.flags,JOBCf_LOCKED))
    bits|=64;
  SetRFlags(flags);
  "Job input %X DONE\n",bits;
}

JobInputProbe;
