// Exercise the size prompts for KMain.HC and DskAddDev.HC::BlkDevsInitAll.
// KCfgLayouts.HC supplies the layout queries and the size of the cache.
#define REAL_DISK ToI64(Sqr(ToF64(Scale2Mem(256,256))))
#define REAL_PAGES ToI64(2.0`ToF64(Scale2Mem(LAYOUT_GUARD+2,11)))
#define REAL_CACHE ToI64(Ceil(Sqrt(ToF64(LAYOUT_CACHE))*1.28e2-0.25))

U0 BootNumbers()
{
  I64 flags=0;
  if (REAL_DISK==0x10000) flags|=1;
  if (REAL_PAGES==2048) flags|=2;
  if (REAL_CACHE==16384) flags|=4;
  if (ToI64(Min(42.9,Max(42.1,40.0)))==42) flags|=8;
  if (ToI64(Pow(2.0,8.0)*2.0)==BLK_SIZE) flags|=16;
  if (ToI64(Clamp(-1.5,16.0,32.0))==16) flags|=32;
  if (ToI64(Abs(Floor(-3.1))-Sign(1.0))==3) flags|=64;
  if (ToI64(Trunc(4.75)+Round(4.75))==9) flags|=128;
  "Boot numbers %X DONE\n",flags;
}

BootNumbers;
