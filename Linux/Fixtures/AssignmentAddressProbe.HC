public I64i _AssignmentAddress()
{
  I64i i,res=0,slots[16],a;
  U8i *bytes=slots;
  F64 color=4.25;
  U16i step=2;
  for (i=0;i<16;i++) slots[i]=0;
  a=0+color=13;
  if (a==13 && color(U64i)==13)
    res|=1;
  a=8+slots[0]=42;
  if (a==42 && slots[0]==0 && slots[1]==42)
    res|=2;
  a=8+slots[0]+=4;
  if (a==46 && slots[0]==0 && slots[1]==46)
    res|=4;
  a=0+bytes[32]=0x1234;
  if (a==0x1234 && slots[4]==0x1234)
    res|=8;
  a=step+bytes[16]=0x123456;
  if (a==0x123456 && slots[2]==0x1234560000 && !slots[3])
    res|=16;
  a=4+4+slots[2]=17;
  if (a==17 && slots[2]==0x1234560000 && slots[3]==17)
    res|=32;
  a=0|slots[4]=37;
  if (a==37 && slots[4]==37)
    res|=64;
  a=1*slots[5]=11;
  if (a==11 && slots[5]==11)
    res|=128;
  i=6;
  a=8+slots[i++]=99;
  if (a==99 && slots[7]==99 && !slots[6] && i==7)
    res|=256;
  return res;
}
