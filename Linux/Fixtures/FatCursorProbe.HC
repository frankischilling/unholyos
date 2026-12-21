// Compare the FAT32 cursor in Terry A. Davis's DskCFile.HC on a private disk.
U0 FatCursorProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile *f;
  U8 *name="C:/SUB/Cursor.BIN",*src=MAlloc(8*BLK_SIZE),*out=MAlloc(8*BLK_SIZE);
  I64 flags,bits=0,i,c,next,last,err=0;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 || dv->bd->type!=BDT_ATA ||
      dv->drv_offset!=2048 || dv->size!=132130 || FileFind(name)) goto done;
  bd=dv->bd;
  flags=bd->flags;
  bd->flags&=~BDF_READ_ONLY;
  for (i=0;i<8;i++) MemSet(src+i*BLK_SIZE,0x41+i,BLK_SIZE);
  f=FOpen(name,"w");
  if (!f) goto restore;
  if (!f->de.clus && !FSize(f) && f->clus==INVALID_CLUS &&
      f->file_clus_num==INVALID_CLUS) bits|=1;
  MemCpy(f->clus_buf,src,2*BLK_SIZE);
  try {
    if (FBlkRead(f,out,2,1) && f->fblk_num==3 && f->clus==INVALID_CLUS &&
        f->file_clus_num==INVALID_CLUS && !MemCmp(src,out,BLK_SIZE)) bits|=2;
  } catch
    Fs->catch_except=TRUE;
  try {
    FBlkRead(f,out,0,1);
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (err=='Drv' && !f->clus && !f->file_clus_num && f->fblk_num==3 &&
      !dv->owning_task && !bd->owning_task) bits|=4;
  try {
    if (FBlkRead(f,out,0,2) && !MemCmp(src,out,2*BLK_SIZE) &&
        f->fblk_num==2 && !FSize(f)) bits|=8;
  } catch
    Fs->catch_except=TRUE;
  if (FBlkWrite(f,src+BLK_SIZE,1) && f->de.clus>=2 &&
      f->clus==f->de.clus && !f->file_clus_num && f->fblk_num==2 &&
      FSize(f)==2*BLK_SIZE && f->flags&FF_BUF_DIRTY) bits|=16;
  c=f->de.clus;
  if (!MemCmp(f->clus_buf,src,2*BLK_SIZE) &&
      FBlkRead(f,out,0,2) && !MemCmp(out,src,2*BLK_SIZE)) bits|=32;
  if (FBlkWrite(f,src+6*BLK_SIZE,6,2) && f->file_clus_num==3 &&
      f->fblk_num==8 && FSize(f)==8*BLK_SIZE &&
      f->clus==ClusNumNext(dv,c,3) && ClusNumNext(dv,c,4)==INVALID_CLUS)
    bits|=64;
  if (ClusRead(dv,out,c,1) && !MemCmp(src,out,2*BLK_SIZE)) bits|=128;
  if (FBlkWrite(f,src+2*BLK_SIZE,2,4) && f->file_clus_num==2 &&
      f->fblk_num==6 && f->clus==ClusNumNext(dv,c,2) &&
      !MemCmp(f->clus_buf,src+4*BLK_SIZE,2*BLK_SIZE)) bits|=256;
  FClose(f);
  f=FOpen(name,"w+");
  if (!f) goto remove;
  if (FBlkRead(f,out,0,8) && !MemCmp(src,out,8*BLK_SIZE)) bits|=512;
  next=ClusNumNext(dv,c);
  last=ClusNumNext(dv,c,3);
  // Override only the clean in-memory link, within this file's own chain.
  if (next>=2 && last>=2 && f->clus==last && ClusNumNext(dv,c)==next) {
    dv->cur_fat_blk[c&127]=last;
    // A hit keeps the previous logical index even at another block number.
    if (FBlkWrite(f,src+6*BLK_SIZE,2,2) && f->clus==last &&
        f->file_clus_num==3 && f->fblk_num==4) bits|=1024;
    if (FBlkWrite(f,src,0,4) && f->clus==last && f->file_clus_num==1 &&
        !MemCmp(f->clus_buf,src+2*BLK_SIZE,2*BLK_SIZE)) bits|=8192;
    if (FBlkWrite(f,src+6*BLK_SIZE,2,2) && f->clus==last &&
        f->fblk_num==4) bits|=16384;
    dv->cur_fat_blk[c&127]=next;
    // The full write displaces the old buffer before reaching last again.
    if (FBlkWrite(f,src,0,8) && f->clus==last &&
        f->file_clus_num==3 && f->fblk_num==8 &&
        !MemCmp(f->clus_buf,src+6*BLK_SIZE,2*BLK_SIZE)) bits|=131072;
  }
  FClose(f);
  // Change the device flags after opening. The override stays active
  // while the first two clusters reach the disk and the third stays dirty.
  f=FOpen(name,"w+");
  if (!f) goto remove;
  bd->flags|=BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE;
  MemSet(src,0x71,4*BLK_SIZE);
  if (FBlkWrite(f,src,0,6) && f->fblk_num==6 && f->file_clus_num==2 &&
      f->flags&FF_BUF_DIRTY) bits|=32768;
  if (ClusRead(dv,out,c,2) && !MemCmp(out,src,4*BLK_SIZE)) bits|=65536;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE);
  FClose(f);
  f=FOpen(name,"r");
  if (f && FBlkRead(f,out,0,8) && !MemCmp(src,out,8*BLK_SIZE)) bits|=2048;
  FClose(f);
remove:
  if (Del(name,,,FALSE)==1 && !FileFind(name)) bits|=4096;
restore:
  bd->flags=flags;
done:
  Free(out);
  Free(src);
  "FAT cursor %X Cursor DONE\n",bits;
}
FatCursorProbe;
