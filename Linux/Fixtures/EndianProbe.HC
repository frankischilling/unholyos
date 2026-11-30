U0 EndianProbe()
{
  I64 res=0,d=0x01020304050607FE;
  U16 w=0x12FE;
  U32 l=0x123456FE;
  if (EndianU16(w)==0xFE12 && EndianU16(0xFEDC12FE)==0xFE12)
    res|=1;
  if (EndianU32(l)==0xFE563412 &&
      EndianU32(0xFEDCBA98123456FE)==0xFE563412)
    res|=2;
  if (EndianI64(d)==0xFE07060504030201 && EndianI64(d)<0)
    res|=4;
  if (EndianU16(EndianU16(w))==w && EndianU32(EndianU32(l))==l &&
      EndianI64(EndianI64(d))==d)
    res|=8;
  "Endian %X DONE\n",res;
}

EndianProbe;
