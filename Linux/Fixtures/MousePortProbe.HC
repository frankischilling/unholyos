// Terry A. Davis's Kernel/SerialDev/Mouse.HC. Drive the controller with IRQs masked.
U0 MousePortProbe()
{
  CMsHardStateGlbls saved;
  CKbdStateGlbls ks;
  CFifoU8 *packet=FifoU8New(8),*ready=FifoU8New(8),*keys=FifoU8New(8);
  CFifoI64 *scans=FifoI64New(8);
  U0 (*read)(),(*type)(),(*flush)();
  Bool (*reset)();
  I64 i,flags=GetRFlags,bits=0,cfg;
  U8 b,*stk=GetRSP;
  read=&MsHardPktRead;
  type=&MsHardGetType;
  reset=&MsHardRst;
  flush=&KbdMsRst;
  CLI
  MemCpy(&saved,&ms_hard,sizeof(saved));
  MemCpy(&ks,&kbd,sizeof(ks));
  for (i=0;i<64 && InU8(0x64)&1;i++)
    InU8(0x60);
  OutU8(0x64,0x20);
  cfg=InU8(0x60);
  OutU8(0x64,0x60);
  OutU8(0x60,cfg&~3);
  ms_hard.fifo=packet;
  ms_hard.fifo2=ready;
  kbd.fifo2=keys;
  kbd.scan_code_fifo=scans;
  ms_hard.installed=FALSE;
  ms_hard.timestamp=0;
  ms_hard.pkt_size=3;
  FifoU8Ins(packet,42);
  for (i=0;i<3;i++) {
    OutU8(0x64,0xD3);
    OutU8(0x60,8+i);
    (*read)();
    if (i==0 && ms_hard.timestamp && FifoU8Cnt(packet)==1 && !FifoU8Cnt(ready))
      bits|=1;
  }
  if (!FifoU8Cnt(packet) && FifoU8Cnt(ready)==3 &&
      FifoU8Rem(ready,&b) && b==8 && FifoU8Rem(ready,&b) && b==9 &&
      FifoU8Rem(ready,&b) && b==10) bits|=2;
  FifoU8Ins(packet,31);
  FifoU8Ins(ready,32);
  FifoU8Ins(keys,33);
  FifoI64Ins(scans,34);
  kbd.scan_code=35;
  kbd.rst=TRUE;
  (*flush)();
  if (!kbd.rst && !kbd.scan_code && !FifoU8Cnt(ready) && !FifoU8Cnt(keys) &&
      !FifoI64Cnt(scans) && FifoU8Rem(packet,&b) && b==31) bits|=4;
  ms_hard.has_ext_bttns=TRUE;
  if ((*reset)() && ms_hard.has_wheel && !ms_hard.has_ext_bttns &&
      ms_hard.pkt_size==4) bits|=8;
  OutU8(0x64,0x20);
  if ((InU8(0x60)&0x32)==2) bits|=16;
  ms_hard.has_wheel=FALSE;
  (*type)();
  if (ms_hard.has_wheel && !ms_hard.has_ext_bttns) bits|=32;
  // Leave a release code for the pending keyboard interrupt.
  OutU8(0x64,0xD2);
  OutU8(0x60,0x9E);
  InU8(0x60);
  OutU8(0x64,0x60);
  OutU8(0x60,cfg);
  MemCpy(&kbd,&ks,sizeof(ks));
  MemCpy(&ms_hard,&saved,sizeof(saved));
  if (GetRSP==stk && !(GetRFlags&0x200)) bits|=64;
  SetRFlags(flags);
  FifoU8Del(packet);
  FifoU8Del(ready);
  FifoU8Del(keys);
  FifoI64Del(scans);
  "Mouse ports %X DONE\n",bits;
}

MousePortProbe;
