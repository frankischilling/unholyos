// Kernel/SerialDev/Keyboard.HC and Mouse.HC choose a packet reader
// at the interrupt gate or polling call. Use private queues and leave
// hardware IRQ delivery disabled until the original queues are back.
U0 PollByte(U8 cmd,U8 b)
{
  OutU8(0x64,cmd);
  OutU8(0x60,b);
}

U0 InputPollProbe()
{
  CKbdStateGlbls ks;
  CMsHardStateGlbls hs;
  CFifoU8 *k=FifoU8New(8),*kr=FifoU8New(8);
  CFifoU8 *m=FifoU8New(8),*mr=FifoU8New(8);
  CFifoI64 *q=FifoI64New(8);
  I64 i,bits=0,**saved;
  U8 cfg,b;
  PUSHFD
  CLI
  saved=keydev.ctrl_alt_ret_addr;
  MemCpy(&ks,&kbd,sizeof(ks));
  MemCpy(&hs,&ms_hard,sizeof(hs));
  kbd.fifo=k; kbd.fifo2=kr; kbd.scan_code_fifo=q;
  ms_hard.fifo=m; ms_hard.fifo2=mr; ms_hard.pkt_size=3;
  ms_hard.installed=TRUE;
  ms_hard.install_in_progress=kbd.rst=FALSE;
  for (i=0;i<64 && InU8(0x64)&1;i++)
    InU8(0x60);
  OutU8(0x64,0x20);
  cfg=InU8(0x60);
  PollByte(0x60,cfg&~3);

  keydev.ctrl_alt_ret_addr=NULL;
  PollByte(0xD3,0x9E);
  INT 0x21
  if (FifoU8Rem(kr,&b) && b==0x9E && !FifoU8Cnt(m)) bits|=1;
  if (keydev.ctrl_alt_ret_addr) bits|=2;
  keydev.ctrl_alt_ret_addr=NULL;
  FifoU8Flush(m); FifoU8Flush(kr);
  PollByte(0xD2,8);
  INT 0x2C
  if (FifoU8Rem(m,&b) && b==8 && !FifoU8Cnt(kr)) bits|=4;
  FifoU8Flush(m); FifoU8Flush(kr);

  // A keyboard poll reads even a byte marked as auxiliary.
  kbd.scan_code=kbd.cnt=0;
  PollByte(0xD3,0x9E);
  KbdMsHndlr(TRUE,FALSE);
  if (kbd.cnt==1 && FifoI64Cnt(q)==1 && !FifoU8Cnt(m)) bits|=8;
  FifoU8Flush(m);
  FifoI64Flush(q);

  // A mouse poll runs first, but only until IRQ12 starts working.
  ms_hard.irqs_working=FALSE;
  PollByte(0xD2,8);
  KbdMsHndlr(TRUE,TRUE);
  if (FifoU8Rem(m,&b) && b==8 && !FifoI64Cnt(q)) bits|=16;
  FifoU8Flush(m);
  FifoI64Flush(q);
  ms_hard.irqs_working=TRUE;
  PollByte(0xD2,0x9E);
  KbdMsHndlr(FALSE,TRUE);
  if (InU8(0x64)&1 && !FifoI64Cnt(q) && !FifoU8Cnt(m)) bits|=32;
  KbdMsHndlr(TRUE,TRUE);
  if (!(InU8(0x64)&1) && FifoI64Cnt(q)==1 && !FifoU8Cnt(m)) bits|=64;
  if (!keydev.ctrl_alt_ret_addr) bits|=128;

  PollByte(0x60,cfg);
  keydev.ctrl_alt_ret_addr=saved;
  MemCpy(&kbd,&ks,sizeof(ks));
  MemCpy(&ms_hard,&hs,sizeof(hs));
  POPFD
  FifoU8Del(k); FifoU8Del(kr);
  FifoU8Del(m); FifoU8Del(mr); FifoI64Del(q);
  "Input polling %X DONE\n",bits;
}
InputPollProbe;
