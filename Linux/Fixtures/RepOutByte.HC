// The TempleOS 5.03 distribution faults inside its RepOutU8 entry.
// Exercise the REP OUTSB specified by Kernel/KUtils.HC on UnholyOS.
U0 RepOutByte()
{
  U8 bytes[2];
  I64 flags=GetRFlags,old,first,last;
  bytes[0]=0x51; bytes[1]=0x82;
  CLI
  old=InU8(0x3FF);
  RepOutU8(bytes,1,0x3FF);
  first=InU8(0x3FF);
  RepOutU8(bytes,2,0x3FF);
  RepOutU8(bytes,0,0x3FF);
  last=InU8(0x3FF);
  OutU8(0x3FF,old);
  SetRFlags(flags);
  "RepOutU8 %X %X DONE\n",first,last;
}
RepOutByte;
