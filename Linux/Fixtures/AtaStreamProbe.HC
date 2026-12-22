// Terry A. Davis's DskCFile.HC transfers one cluster at a time.
// Slide a private four-cluster FAT chain across the host's fault sector.
Bool AtaStreamRead(CFile *f,U8 *buf,I64 index,I64 *fault)
{
  CDrv *dv=f->dv;
  I64 i,error=0;
  Bool okay=FALSE;
  dv->data_area=4000-index-2;
  f->clus=f->file_clus_num=INVALID_CLUS;
  f->fblk_num=7;
  MemSet(buf,0xAA,4*BLK_SIZE);
  MemSet(f->clus_buf,0x55,BLK_SIZE);
  try {
    okay=FBlkRead(f,buf,0,4);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (!index) *fault=error;
  if (error!=*fault || error && error!='BlkDev' || !error && !okay)
    return FALSE;
  for (i=0;i<4*BLK_SIZE;i++) {
    if (error && i>=index*BLK_SIZE) {
      if (buf[i]!=0xAA) return FALSE;
    } else if (buf[i]) return FALSE;
  }
  if (f->flags&FF_BUF_DIRTY || dv->cur_fat_blk_num) return FALSE;
  for (i=0;i<BLK_SIZE;i++)
    if (f->clus_buf[i]) return FALSE;
  if (!error)
    return f->fblk_num==4 && f->clus==5 && f->file_clus_num==3;
  if (f->fblk_num!=7 || f->clus!=index+2 || f->file_clus_num!=index)
    return FALSE;
  // The retry hits the attempted cluster and returns its cleared buffer.
  return FBlkRead(f,buf,index,1) && f->fblk_num==index+1 &&
        !MemCmp(buf,f->clus_buf,BLK_SIZE);
}

Bool AtaStreamWrite(CFile *f,U8 *buf,I64 index)
{
  CDrv *dv=f->dv;
  I64 i,j,start=4001-index,expected;
  Bool okay=FALSE;
  dv->data_area=start-2;
  f->clus=f->file_clus_num=INVALID_CLUS;
  f->flags=FF_WRITE;
  f->fblk_num=7;
  f->de.size=0;
  for (i=0;i<4;i++) MemSet(buf+i*BLK_SIZE,0x30+i,BLK_SIZE);
  try {
    okay=FBlkWrite(f,buf,0,4) && f->fblk_num==4 && f->de.size==4*BLK_SIZE &&
          f->clus==5 && f->file_clus_num==3 && f->flags&FF_BUF_DIRTY &&
          !MemCmp(f->clus_buf,buf+3*BLK_SIZE,BLK_SIZE);
    if (okay) ClusWrite(dv,f->clus_buf,f->clus,1);
  } catch {
    Fs->catch_except=TRUE;
    okay=FALSE;
  }
  // Idle ERR completes the command but leaves the failed sector untouched.
  for (i=0;i<4;i++) {
    BlkRead(dv,buf,start+i,1);
    expected=0x30+i;
    if (i==index) expected=0;
    for (j=0;j<BLK_SIZE;j++)
      if (buf[j]!=expected) okay=FALSE;
    if (i!=index) {
      MemSet(buf,0,BLK_SIZE);
      BlkWrite(dv,buf,start+i,1);
    }
  }
  return okay;
}

U0 AtaStreamProbe()
{
  CDrv *drive=Let2Drv('C',FALSE),local,*dv=&local;
  CBlkDev *bd;
  CFile f;
  I64 flags,i,fault=0,reads=0,writes=0;
  U8 *buf;
  if (!drive || !(bd=drive->bd) || bd->type!=BDT_ATA ||
      drive->drv_offset!=3 || drive->size!=11997 || bd->max_blk!=11999) return;
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  MemCpy(dv,drive,sizeof(CDrv));
  dv->fs_type=FSt_FAT32;
  dv->fat1=32;
  dv->fat2=128;
  dv->spc=1;
  dv->cur_fat_blk_num=dv->fat_blk_dirty=0;
  dv->cur_fat_blk=CAlloc(BLK_SIZE);
  for (i=2;i<6;i++) dv->cur_fat_blk[i]=i+1;
  MemSet(&f,0,sizeof(CFile));
  f.dv=dv;
  f.clus_buf=CAlloc(BLK_SIZE);
  f.de.clus=2;
  f.de.size=4*BLK_SIZE;
  f.max_blk=3;
  buf=MAlloc(4*BLK_SIZE);
  for (i=0;i<4;i++) {
    if (i&1) DrvLock(dv);
    if (AtaStreamRead(&f,buf,i,&fault)) {
      if (i&1) {
        if (dv->owning_task==Fs && bd->owning_task==Fs) reads|=1<<i;
      } else if (!dv->owning_task && !bd->owning_task) reads|=1<<i;
    }
    if (i&1) DrvUnlock(dv);
  }
  if (!fault && reads==15)
    for (i=0;i<4;i++)
      if (AtaStreamWrite(&f,buf,i) && !dv->owning_task && !bd->owning_task)
        writes|=1<<i;
  bd->flags=flags;
  Free(buf);
  Free(f.clus_buf);
  Free(dv->cur_fat_blk);
  "ATA stream %X %X DONE\n",reads,writes;
}

AtaStreamProbe;
