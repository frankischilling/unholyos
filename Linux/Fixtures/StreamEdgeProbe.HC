// Terry A. Davis's Kernel/BlkDev/DskCFile.HC checks the last requested
// block before returning from an empty transfer. No disk blocks are used.
U0 StreamEdgeProbe()
{
  CFile f,before;
  CDrv dv;
  I64 (*set_clus)(CFile *f,I64 c,I64 blk,Bool read);
  I64 bits=0;
  set_clus=&FSetClus;
  MemSet(&f,0,sizeof(CFile));
  MemSet(&dv,0,sizeof(CDrv));
  dv.spc=4;
  f.dv=Fs->cur_dv;
  f.max_blk=2;
  f.fblk_num=3;
  if (FBlkRead(&f,NULL,,0) && !FBlkRead(&f,NULL,4,0))
    bits|=1;
  if (!FBlkWrite(&f,NULL,,0))
    bits|=2;
  f.flags=FF_WRITE;
  MemCpy(&before,&f,sizeof(CFile));
  if (FBlkRead(&f,NULL,-1,0) && FBlkWrite(&f,NULL,-1,0))
    bits|=4;
  if (FBlkRead(&f,NULL,-2,-1) && FBlkWrite(&f,NULL,-2,-1))
    bits|=8;
  if (FBlkRead(&f,NULL,4,-1) && !FBlkWrite(&f,NULL,5,-1))
    bits|=16;
  if (!FBlkRead(&f,NULL,I64_MIN,0) && !FBlkWrite(&f,NULL,I64_MIN,0))
    bits|=32;
  if (!MemCmp(&before,&f,sizeof(CFile)))
    bits|=64;
  f.dv=&dv;
  if (FBlkRead(&f,NULL,,0) && FBlkWrite(&f,NULL,,0))
    bits|=128;
  f.fblk_num=-1;
  if (FBlkRead(&f,NULL,,0) && FBlkWrite(&f,NULL,,0) && f.fblk_num==-1)
    bits|=256;
  f.clus=8;
  f.file_clus_num=1;
  try {
    if ((*set_clus)(&f,8,12,TRUE)==8 && f.file_clus_num==1)
      bits|=512;
  } catch {
    Fs->catch_except=TRUE;
  }
  try {
    if ((*set_clus)(&f,9,12,FALSE)==9 && f.file_clus_num==3 && f.clus==9)
      bits|=1024;
  } catch {
    Fs->catch_except=TRUE;
  }
  f.clus=10;
  f.flags|=FF_BUF_DIRTY;
  MemCpy(&before,&f,sizeof(CFile));
  try {
    if ((*set_clus)(&f,10,28,FALSE)==10 && !MemCmp(&before,&f,sizeof(CFile)))
      bits|=2048;
  } catch {
    Fs->catch_except=TRUE;
  }
  "Stream edges %X DONE\n",bits;
}
StreamEdgeProbe;
