U0 KernelMiscProbe()
{
  I64 checks=0,flags=GetRFlags;
  U8 mask,count;
  I64 *debug=&sys_semas[SEMA_DEBUG],saved,marked,*counter,before,reading;
  Bool old_debug,old_mode;

  CLI
  mask=InU8(0x21);
  PortNop;
  if (InU8(0x21)==mask && !(GetRFlags&0x200))
    checks|=1;

  if (!BCnt(0) && BCnt(-1)==64 && BCnt(0x8000000000000000)==1)
    checks|=2;
  if (BCnt(0x0102040810204080)==8 && BCnt(0xFEDCBA9876543210)==32)
    checks|=4;
  count=set_bits_table[0xA7];
  set_bits_table[0xA7]=11;
  if (BCnt(0xA7A7A7A7A7A7A7A7)==88)
    checks|=8;
  set_bits_table[0xA7]=count;

  saved=*debug;
  old_debug=IsSysDbg;
  old_mode=IsDbgMode;
  marked=saved|0x100;
  *debug=marked;
  if (SysDbg(FALSE)==old_debug && !IsSysDbg)
    checks|=16;
  if (!SysDbg(TRUE) && IsSysDbg && SysDbg(TRUE) && *debug==(marked|1))
    checks|=32;
  if (SysDbg(FALSE) && !IsSysDbg && !SysDbg(FALSE) && *debug==(marked&~1))
    checks|=64;
  *debug=saved;
  if (IsSysDbg==old_debug && IsDbgMode==old_mode)
    checks|=128;

  if (cnts.HPET_freq) {
    counter=dev.uncached_alias+HPET_MAIN_CNT;
    before=*counter;
    reading=HPET;
    if (reading && before<=reading<=*counter)
      checks|=256;
  } else
    checks|=256;
  SetRFlags(flags);

  "Kernel misc %X DONE\n",checks;
}

KernelMiscProbe;
