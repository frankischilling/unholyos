// Compare the image packer's integer expressions with Terry A. Davis's
// Kernel/KMathB.HC, Kernel/KUtils.HC and Kernel/Mem/MemPhysical.HC.
I64 ConfigMath()
{
  I64 bits=0;
  if (FloorI64(-5,4)==-8 && RoundI64(-5,4)==-4 &&
      CeilI64(-1,4)==-4 && CeilI64(513,BLK_SIZE)==1024)
    bits|=1;
  if (CeilU64(U64_MAX,4)==0 && FloorU64(1025,BLK_SIZE)==1024 &&
      FloorU64(-1,2)>>63==1)
    bits|=2;
  if (AbsI64(-33)==33 && SignI64(-5)+SignI64(5)+SignI64(0)==0 &&
      SqrI64(-3)==9 && SqrU64(-1)==1)
    bits|=4;
  if (MaxI64(-1,2)==2 && MinI64(-1,2)==-1 &&
      MinU64(-1,2)==2 && MaxU64(-1,2)>>63==1)
    bits|=8;
  if (ClampI64(-1,3,7)==3 && ClampU64(-1,3,7)==7 &&
      ClampI64(0,7,3)==3)
    bits|=16;
  if ((Scale2Mem(4096,2048,))==Scale2Mem(4096,2048,0x80000000) &&
      Scale2Mem(4096,2048,0)==2048 && Scale2Mem(1,3,-1)==3)
    bits|=32;
  return bits;
}

"Config math %X DONE\n",ConfigMath;
