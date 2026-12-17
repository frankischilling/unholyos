// Terry A. Davis's DskCFile.HC uses the starting cluster directly for "c".
U0 FatExtentProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile *f;
  U8 *name="C:/EXTENT.BIN.C",*src=MAlloc(5*BLK_SIZE),*out=MAlloc(5*BLK_SIZE);
  I64 flags,c,i,link,mask=0;
  U0 (*select)(CDrv *drive,I64 cluster,I64 copy);
  select=&DrvFATBlkSet;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 || FileFind(name)) goto done;
  bd=dv->bd;
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE);
  for (i=0;i<5*BLK_SIZE;i++) src[i]=i*7+(i>>8);
  f=FOpen(name,"wc",5);
  if (!f) goto restore;
  c=f->de.clus;
  if (f->max_blk==4 && FBlkWrite(f,src,0,5) && f->fblk_num==5 &&
      !FBlkWrite(f,src) && f->fblk_num==5) mask|=1;
  if (DrvLock(dv)) {
    (*select)(dv,c,3);
    link=dv->cur_fat_blk[c%128];
    // Keep the edit in memory and put the link back before releasing the drive.
    dv->cur_fat_blk[c%128]=0x0FFFFFFF;
    dv->fat_blk_dirty|=1;
    try {
      if (link==c+1 && FBlkRead(f,out,1,4) && f->fblk_num==5 &&
          !MemCmp(src+BLK_SIZE,out,4*BLK_SIZE)) mask|=2;
      if (FBlkWrite(f,src,1,3) && FBlkWrite(f,src+3*BLK_SIZE) &&
          f->fblk_num==5 && !(f->flags&FF_BUF_DIRTY)) mask|=4;
      if (dv->fat_blk_dirty && dv->cur_fat_blk[c%128]==0x0FFFFFFF &&
          dv->owning_task==Fs && bd->owning_task==Fs) mask|=8;
    } catch {
      Fs->catch_except=TRUE;
    }
    dv->cur_fat_blk[c%128]=link;
    dv->fat_blk_dirty&=~1;
    DrvUnlock(dv);
  }
  bd->flags|=BDF_READ_ONLY;
  try {
    FBlkWrite(f,src,3,1);
  } catch {
    if (Fs->except_ch=='BlkDev' && f->fblk_num==5) mask|=16;
    Fs->catch_except=TRUE;
  }
  bd->flags&=~BDF_READ_ONLY;
  if (!dv->owning_task && !bd->owning_task && FBlkRead(f,out,0,1) &&
      FBlkRead(f,out+BLK_SIZE,FFB_NEXT_BLK,4) && !MemCmp(out,src,BLK_SIZE) &&
      !MemCmp(out+BLK_SIZE,src,4*BLK_SIZE)) mask|=32;
  FClose(f);
  f=FOpen(name,"rc");
  if (f && FBlkRead(f,out,1,4) && !MemCmp(out,src,4*BLK_SIZE) &&
      !FBlkWrite(f,src,0,1) && !FBlkRead(f,out)) mask|=64;
  FClose(f);
  Del(name,,,FALSE);
restore:
  bd->flags=flags;
done:
  Free(src);
  Free(out);
  "FAT extent %X DONE\n",mask;
}

FatExtentProbe;
