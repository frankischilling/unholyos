// Direct calls to Terry A. Davis's Kernel/SerialDev/Keyboard.HC.
U0 KeyboardCommandProbe()
{
  U0 (*send)(I64,U8),(*led)(I64),(*ack)(...),(*flush)();
  I64 (*read)(),bits=0,flags=GetRFlags,i;
  U8 cfg,*stk=GetRSP;
  send=&KbdCmdSend;
  read=&KbdCmdRead;
  led=&KbdLEDsSet;
  ack=&KbdMsCmdAck;
  flush=&KbdCmdFlush;
  CLI
  for (i=0;i<64 && InU8(0x64)&1;i++)
    InU8(0x60);
  OutU8(0x64,0x20);
  cfg=InU8(0x60);
  OutU8(0x64,0x60);
  OutU8(0x60,cfg&~3);
  (*send)(0x64,0x20);
  if ((*read)()==(cfg&~3)) bits|=1;
  (*send)(0x64,0xD3);
  (*send)(0x60,0xEC);
  if (InU8(0x64)&0x20 && (*read)()==0xEC) bits|=2;
  (*led)(kbd.scan_code);
  if (InU8(0x64)&1 && (*read)()==0xFA) bits|=4;
  // The second LED acknowledgement can arrive after the first port read.
  (*flush)();
  (*ack)();
  if (!(InU8(0x64)&1) && GetRSP==stk) bits|=8;
  (*ack)(0xE6,0xF3,100,0xF2);
  if (InU8(0x64)&0x20 && (*read)()<=4 && !(InU8(0x64)&1)) bits|=16;
  // A pending IRQ1 can read the last mouse ID as scan code 3 during throw.
  OutU8(0x64,0xD2);
  OutU8(0x60,0x9E);
  (*read)();
  try {
    (*read)();
  } catch {
    Fs->catch_except=TRUE;
    bits|=32;
  }
  OutU8(0x64,0x60);
  OutU8(0x60,cfg);
  if (GetRSP==stk && !(GetRFlags&0x200)) bits|=64;
  SetRFlags(flags);
  "Port commands %X DONE\n",bits;
}

KeyboardCommandProbe;
