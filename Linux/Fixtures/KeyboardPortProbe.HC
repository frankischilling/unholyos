// Direct controller calls from Terry A. Davis's Kernel/SerialDev/Keyboard.HC.
U0 KeyboardPortProbe()
{
  CKbdStateGlbls saved;
  CFifoU8 *packet=FifoU8New(8),*ready=FifoU8New(8);
  U0 (*flush)(),(*read)();
  I64 i,bits=0,flags=GetRFlags;
  U8 cfg,b,*stk=GetRSP;
  flush=&KbdCmdFlush;
  read=&KbdPktRead;
  CLI
  MemCpy(&saved,&kbd,sizeof(saved));
  kbd.fifo=packet;
  kbd.fifo2=ready;
  for (i=0;i<64 && InU8(0x64)&1;i++)
    InU8(0x60);
  OutU8(0x64,0x20);
  cfg=InU8(0x60);
  OutU8(0x64,0x60);
  OutU8(0x60,cfg&~3);
  OutU8(0x64,0xD2);
  OutU8(0x60,0x9E);
  if (InU8(0x64)&1) {
    (*flush)();
    if (!(InU8(0x64)&1)) bits|=1;
  }
  FifoU8Ins(packet,99);
  kbd.timestamp=0;
  OutU8(0x64,0xD2);
  OutU8(0x60,0xE0);
  (*read)();
  if (kbd.timestamp && FifoU8Cnt(packet)==1 && !FifoU8Cnt(ready)) bits|=2;
  OutU8(0x64,0xD2);
  OutU8(0x60,0xC8);
  (*read)();
  if (!FifoU8Cnt(packet) && FifoU8Cnt(ready)==2 &&
      FifoU8Rem(ready,&b) && b==0xE0 && FifoU8Rem(ready,&b) && b==0xC8) bits|=4;
  OutU8(0x64,0x60);
  OutU8(0x60,cfg);
  MemCpy(&kbd,&saved,sizeof(saved));
  if (GetRSP==stk && !(GetRFlags&0x200)) bits|=8;
  SetRFlags(flags);
  FifoU8Del(packet);
  FifoU8Del(ready);
  "Keyboard ports %X DONE\n",bits;
}

KeyboardPortProbe;
