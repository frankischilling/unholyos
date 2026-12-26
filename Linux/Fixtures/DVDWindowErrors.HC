// DskATA.HC reserves the entire window before checking the count.
// This buffer cannot fit in the 512 MiB test machine.
U0 DVDWindowErrors()
{
  CDrv *dv=Let2Drv('T');
  CBlkDev *copy=MAlloc(sizeof(CBlkDev));
  U0 (*window)(CBlkDev *,U8 *,I64,I64);
  I64 i,n,code,bits=0;
  U8 *buf=MAlloc(BLK_SIZE);

  window=&ATAPIReadBlks;
  MemCpy(copy,dv->bd,sizeof(CBlkDev));
  copy->lock_fwding=dv->bd;
  copy->max_reads=0x100000;
  for (i=-1;i<=1;i++) {
    n=blkdev.read_cnt;
    code=0;
    *buf=0x55;
    try {
      (*window)(copy,buf,64,i);
    } catch {
      code=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    bits<<=4;
    if (code=='OutMem') bits|=1;
    if (blkdev.read_cnt==n) bits|=2;
    if (*buf==0x55) bits|=4;
    if (BlkDevLock(copy) && BlkDevUnlock(copy)) bits|=8;
  }
  Free(copy);
  Free(buf);
  "DVD allocation %X DONE\n",bits;
}
DVDWindowErrors;
