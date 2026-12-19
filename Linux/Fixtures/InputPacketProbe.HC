// Terry A. Davis's Kernel/SerialDev/Keyboard.HC and Mouse.HC.
// Use the controller output buffers with hardware IRQ delivery disabled.
// Software interrupts then exercise each installed gate exactly once.
U0 PktKbd(U8 b)
{
  OutU8(0x64,0xD2);
  OutU8(0x60,b);
  INT 0x21
}

U0 PktMs(U8 b)
{
  OutU8(0x64,0xD3);
  OutU8(0x60,b);
  INT 0x2C
}

U0 InputPacketProbe()
{
  CKbdStateGlbls ks;
  CMsHardStateGlbls hs;
  CFifoU8 *k=FifoU8New(8),*kr=FifoU8New(4);
  CFifoU8 *m=FifoU8New(8),*mr=FifoU8New(4);
  CFifoI64 *q=FifoI64New(4);
  I64 flags=0,i,**ret_addr,acks=0,ports,queued;
  I64 leds=0,changes=0;
  U8 cfg,b;
  PUSHFD
  CLI
  ret_addr=keydev.ctrl_alt_ret_addr;
  MemCpy(&ks,&kbd,sizeof(ks));
  MemCpy(&hs,&ms_hard,sizeof(hs));
  kbd.fifo=k; kbd.fifo2=kr; kbd.scan_code_fifo=q;
  ms_hard.fifo=m; ms_hard.fifo2=mr; ms_hard.pkt_size=3;
  for (i=0;i<64 && InU8(0x64)&1;i++)
    InU8(0x60);
  OutU8(0x64,0x20);
  cfg=InU8(0x60);
  OutU8(0x64,0x60);
  OutU8(0x60,cfg&~3);
  kbd.irqs_working=kbd.rst=FALSE;
  ms_hard.install_in_progress=ms_hard.installed=TRUE;
  PktKbd(0x1E);
  if (kbd.irqs_working && kbd.rst && !FifoU8Cnt(kr) &&
      InU8(0x64)&1 && InU8(0x60)==0x1E)
    flags|=1;
  if (InU8(0x64)&1) InU8(0x60);
  ms_hard.irqs_working=kbd.rst=FALSE;
  PktMs(8);
  if (ms_hard.irqs_working && kbd.rst && !FifoU8Cnt(m) &&
      InU8(0x64)&1 && InU8(0x60)==8)
    flags|=2;
  if (InU8(0x64)&1) InU8(0x60);
  ms_hard.install_in_progress=ms_hard.installed=kbd.rst=FALSE;
  PktMs(9);
  if (kbd.rst && InU8(0x64)&1 && InU8(0x60)==9)
    flags|=4;
  if (InU8(0x64)&1) InU8(0x60);

  ms_hard.installed=TRUE;
  kbd.scan_code=123;
  FifoU8Ins(kr,1);
  FifoU8Ins(mr,2);
  FifoI64Ins(q,3);
  kbd.rst=TRUE;
  KbdMsHndlr(FALSE,FALSE);
  if (!kbd.rst && !kbd.scan_code && !FifoU8Cnt(kr) &&
      !FifoU8Cnt(mr) && !FifoI64Cnt(q))
    flags|=8;

  FifoU8Flush(k); FifoU8Flush(m);
  FifoU8Ins(kr,1); FifoU8Ins(kr,2);
  PktKbd(0xE0);
  if (FifoU8Cnt(kr)==2 && FifoU8Cnt(k)==1)
    flags|=16;
  PktKbd(0x48);
  if (!FifoU8Cnt(k) && FifoU8Rem(kr,&b) && b==1 &&
      FifoU8Rem(kr,&b) && b==2 && FifoU8Rem(kr,&b) && b==0xE0)
    flags|=32;
  FifoU8Ins(mr,7);
  PktMs(8); PktMs(21);
  if (FifoU8Cnt(mr)==1 && FifoU8Cnt(m)==2)
    flags|=64;
  PktMs(22);
  if (!FifoU8Cnt(m) && FifoU8Rem(mr,&b) && b==7 &&
      FifoU8Rem(mr,&b) && b==8 && FifoU8Rem(mr,&b) && b==21)
    flags|=128;
  FifoU8Ins(m,99);
  ms_hard.timestamp=0;
  PktMs(8);
  if (FifoU8Cnt(m)==1 && FifoU8Rem(m,&b) && b==8)
    flags|=256;

  // HomeLocalize.HC calls KbdTypeMatic(0) at startup.
  FifoU8Flush(kr);
  OutU8(0x64,0xA7);
  OutU8(0x64,0xAD);
  KbdTypeMatic(0);
  for (i=0;i<8 && InU8(0x64)&1;i++)
    acks=(acks<<8)+InU8(0x60);
  queued=FifoU8Cnt(kr);
  OutU8(0x64,0x20);
  ports=InU8(0x60)&0x30;
  OutU8(0x64,0xA8);
  OutU8(0x64,0xAE);
  FifoU8Flush(kr);

  // Caps Lock toggles on release. A second release restores the LEDs.
  kbd.scan_code=ks.scan_code&(SCF_CAPS|SCF_NUM|SCF_SCROLL);
  FifoU8Ins(kr,0xBA);
  KbdMsHndlr(FALSE,FALSE);
  changes=FifoI64Cnt(q);
  for (i=0;i<8 && InU8(0x64)&1;i++)
    leds=(leds<<8)+InU8(0x60);
  FifoU8Ins(kr,0xBA);
  KbdMsHndlr(FALSE,FALSE);
  for (i=0;i<8 && InU8(0x64)&1;i++)
    InU8(0x60);

  // Leave a release code in the data port if a pending IRQ reads it again.
  FifoU8Ins(k,99);
  kbd.timestamp=0;
  PktKbd(0x9E);
  if (!FifoU8Cnt(k) && FifoU8Cnt(kr)==1 && FifoU8Rem(kr,&b) && b==0x9E)
    flags|=512;
  OutU8(0x64,0x60);
  OutU8(0x60,cfg);
  keydev.ctrl_alt_ret_addr=ret_addr;
  MemCpy(&kbd,&ks,sizeof(ks));
  MemCpy(&ms_hard,&hs,sizeof(hs));
  POPFD
  FifoU8Del(k); FifoU8Del(kr);
  FifoU8Del(m); FifoU8Del(mr); FifoI64Del(q);
  "LED replies %X %X DONE\n",leds,changes;
  "Repeat rate %X %X %X DONE\n",acks,ports,queued;
  "Input packets %X DONE\n",flags;
}
InputPacketProbe;
