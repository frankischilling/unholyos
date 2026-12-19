// Terry A. Davis's Kernel/BlkDev/DskAddDev.HC::BlkDevsInitAll.
// Last operation in a disposable DVD boot. No caller uses the new slots.
U0 DriveTableProbe()
{
  CBlkDevGlbls saved;
  CDrv *b,*t,*cur=Fs->cur_dv;
  I64 bits=0,i;
  U8 *stk=GetRSP;
  U0 (*init)();
  init=&BlkDevsInitAll;
  MemCpy(&saved,&blkdev,sizeof(CBlkDevGlbls));
  (*init)();
  if (blkdev.drvs && blkdev.drvs!=saved.drvs &&
      blkdev.blkdevs && blkdev.blkdevs!=saved.blkdevs) bits|=1;
  for (i=0;i<DRVS_NUM;i++)
    if (blkdev.let_to_drv[i]!=&blkdev.drvs[i]) break;
  if (i==DRVS_NUM) bits|=2;
  if (blkdev.cache_base==saved.cache_base &&
      blkdev.home_dir==saved.home_dir && Fs->cur_dv==cur &&
      GetRSP==stk) bits|=4;
  b=Let2Drv('B',FALSE);
  t=Let2Drv(blkdev.boot_drv_let,FALSE);
  if (b && b->bd->type==BDT_RAM && b->fs_type==FSt_REDSEA) bits|=8;
  if (t && t->bd->type==BDT_ATAPI) bits|=16;
  MemCpy(&blkdev,&saved,sizeof(CBlkDevGlbls));
  "Drive table %X DONE\n",bits;
}

DriveTableProbe;
