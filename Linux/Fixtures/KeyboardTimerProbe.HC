// Kernel/SerialDev/Keyboard.HC uses tS for both of these deadlines.
U0 KeyboardTimerProbe()
{
  U0 (*flush)();
  I64 (*read)(),flags=GetRFlags,freq=cnts.time_stamp_freq,bits=0;
  F64 start;
  U8 cfg;
  flush=&KbdCmdFlush;
  read=&KbdCmdRead;
  CLI
  (*flush)();
  OutU8(0x64,0x20);
  cfg=InU8(0x60);
  OutU8(0x64,0x60);
  OutU8(0x60,(cfg|0x30)&~3);
  if (cnts.HPET_freq) {
    // A stale TSC calibration must not shorten the HPET waits.
    cnts.time_stamp_freq=8;
    start=tS;
    (*flush)();
    if (tS-start>=0.02999) bits|=1;
    start=tS;
    try {
      (*read)();
    } catch {
      Fs->catch_except=TRUE;
      if (!Fs->except_ch) bits|=2;
      if (tS-start>=0.12499) bits|=4;
    }
    cnts.time_stamp_freq=freq;
  }
  OutU8(0x64,0x60);
  OutU8(0x60,cfg);
  SetRFlags(flags);
  "Controller clock %X DONE\n",bits;
}

KeyboardTimerProbe;
