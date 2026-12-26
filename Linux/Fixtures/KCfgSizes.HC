// KMain.HC evaluates these expressions after the memory pools are ready.
U0 KCfgSizes()
{
  I64 pool,limit,flags=0;
  if (sys_data_bp)
    pool=sys_data_bp->alloced_u8s;
  else
    pool=sys_code_bp->alloced_u8s;
  limit=pool*4;
  if (0<pool<limit)
    flags|=1;
  if (CeilU64(Scale2Mem(4096,65536,limit)+1,BLK_SIZE)==19968)
    flags|=2;
  if (Scale2Mem(0,1024,limit)+Scale2Mem(8,0,limit)==262)
    flags|=4;
  if (Scale2Mem(Scale2Mem(0,256,limit),1024,limit/2)==544)
    flags|=8;
  if (Scale2Mem(1,2,)==Scale2Mem(1,2) && (1||Scale2Mem(1,2)))
    flags|=16;
  if (MinI64(1024,Scale2Mem(16,2048,limit))==524)
    flags|=32;
  if (FloorI64(-Scale2Mem(5,5),4)+8==0)
    flags|=64;
  // The V5.03 compiler keeps the middle value here. Its branch form
  // below takes a different path for the same chained inequality.
  flags|=(!(1<3<Scale2Mem(2,2)) && (Scale2Mem(8,8)!=7!=8))<<7;
  if (Scale2Mem(8,8)!=7!=8)
    flags|=4096;
  if (BCnt(1<<30)+Bsf(1<<30)+Bsr(1<<30)==61)
    flags|=256;
  if (ClampU64(Scale2Mem(-1,13,0),7,limit)==13)
    flags|=512;
  if (Scale2Mem(0,8192,limit)+BLK_SIZE==8192*pool/limit+BLK_SIZE)
    flags|=1024;
  if (CeilU64(Scale2Mem(1<<Bsf(0x20000),+AOT_BIN_BLK_SIZE,1),BLK_SIZE)==0x10000)
    flags|=2048;
  "Boot calculations %X DONE\n",flags;
}
KCfgSizes;
