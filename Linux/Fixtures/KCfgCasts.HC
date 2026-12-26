// Compare constant folding with the operations that survive in KMain.
// Equal endpoints make Scale2Mem independent of the guest memory pool.
U0 KCfgCasts()
{
  I64 flags=0,n;
  if (0x1FE(U8)==0x1FE && 0x80(I8)==0x80)
    flags|=1;
  if (((-1)(U8)>>60)==15 && ((-1)(I8)>>60)==-1)
    flags|=2;
  if (((-1)(U16)(I16)>>60)==-1 && ((-1)(I32)(U32)>>60)==15)
    flags|=4;
  if (0x1FE(Bool)==510 && ToBool(0x100)==1 && !ToBool(0))
    flags|=8;
  if ((ToI64(U64_MAX)>>60)==-1 && ((-1)(Bool)>>60)==-1)
    flags|=16;
  if (((-3)(U8)%7)==6 && (-3)/2==-1)
    flags|=32;
  if (((-3)(U8)/2)==0x7FFFFFFFFFFFFFFE && (((-1)(U8)<<2)>>60)==-1)
    flags|=64;
  if ((-1)(U32)>0 && (-1)(I32)<0)
    flags|=128;
  n=Scale2Mem(-3,-3)/2;
  if (n==-2) flags|=256;
  n=Scale2Mem(-3,-3)(U8)%7;
  if (n==-3) flags|=512;
  n=Scale2Mem(-3,-3)(U8)>>60>>60;
  if (n==255) flags|=1024;
  n=Scale2Mem(-3,-3)(U16)*2>>60;
  if (!n) flags|=2048;
  n=(Scale2Mem(-3,-3)(U16)*2)>>60;
  if (n==15) flags|=4096;
  n=Scale2Mem(-3,-3)/(-1)(U8);
  if (n==3) flags|=8192;
  n=ToI64(Scale2Mem(-3,-3)(U64))>>60;
  if (n==-1) flags|=16384;
  n=ToBool(Scale2Mem(256,256));
  if (n==1) flags|=32768;
  "Boot casts %X DONE\n",flags;
}
KCfgCasts;
