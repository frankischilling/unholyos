// Terry A. Davis's Kernel/KMain.HC spawns the mouse driver with one argument.
U0 InputInitProbe()
{
  I64 checks=0;
  Bool (*driver)(I64 arg);
  CFifoU8 *kf=kbd.fifo,*mf=ms_hard.fifo;
  driver=&MsHardDrvrInstall;
  PUSHFD
  CLI
  KbdMsInit;
  if (kbd.fifo!=kf && kbd.fifo->mask==7 && kbd.fifo2->mask==4095 &&
      kbd.scan_code_fifo->mask==4095 && !kbd.cnt && !kbd.irqs_working)
    checks|=1;
  if (ms_hard.fifo!=mf && ms_hard.fifo->mask==7 && ms_hard.fifo2->mask==4095 &&
      ms_hard.scale.x==0.5 && ms_hard.scale.y==0.5 && ms_hard.scale.z==1.0 &&
      ms_hard.prescale.x==640 && ms_hard.prescale.y==480 &&
      ms_hard.pos.x==320 && ms_hard.pos.y==240 &&
      !MemCmp(&ms_hard,&ms_hard_last,sizeof(ms_hard)))
    checks|=2;
  OutU8(0x21,InU8(0x21)|2);
  KbdInit;
  if (!(InU8(0x21)&2))
    checks|=16;
  kbd.rst=TRUE;
  kbd.scan_code=123;
  FifoU8Ins(kbd.fifo2,4);
  FifoU8Ins(ms_hard.fifo2,5);
  FifoI64Ins(kbd.scan_code_fifo,6);
  ms_hard.bttns[4]=TRUE;
  ms_hard.has_ext_bttns=TRUE;
  if ((*driver)(0) && ms_hard.installed && ms_hard.evt &&
      ms_hard.install_attempts==1 && !ms_hard.install_in_progress &&
      !ms_hard.bttns[4] && !ms_hard.has_ext_bttns && ms_hard.pkt_size==4 &&
      !(InU8(0xA1)&0x10))
    checks|=4;
  if (!kbd.rst && !kbd.scan_code && !FifoU8Cnt(kbd.fifo2) &&
      !FifoU8Cnt(ms_hard.fifo2) && !FifoI64Cnt(kbd.scan_code_fifo))
    checks|=8;
  POPFD
  "Input install %X\n",checks;
}
InputInitProbe;
