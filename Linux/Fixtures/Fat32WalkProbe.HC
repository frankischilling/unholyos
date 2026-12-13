// Exercise FBlkRead on the disposable FAT32 snapshot used by test-cluster-entry.
I64 WalkReadError(CFile *f,U8 *out,I64 blk,I64 cnt)
{
  I64 error=0;
  try {
    if (!FBlkRead(f,out,blk,cnt)) error=-1;
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 Fat32WalkProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile *f;
  U8 *name="C:/SUB/Walk.BIN",*src=MAlloc(300*BLK_SIZE),*out=MAlloc(300*BLK_SIZE);
  I64 flags,res=0,c,second,third,tail,i,which,ms=0;
  U32 *fat;
  F64 start;
  U0 (*select)(CDrv *drive,I64 cluster,I64 selector);
  select=&DrvFATBlkSet;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || !src || !out || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      dv->drv_offset!=2048 || dv->size!=132130 ||
      dv->fat1==dv->fat2 || FileFind(name)) goto done;
  flags=dv->bd->flags;
  dv->bd->flags&=~BDF_READ_ONLY;
  for (i=0;i<300*BLK_SIZE;i++)
    src[i]=i*53+(i>>9);
  f=FOpen(name,"w",300);
  if (!f) goto restore;
  if (FBlkWrite(f,src,0,300)) res|=1;
  FClose(f);
  f=FOpen(name,"r");
  if (!f) goto remove;
  c=f->de.clus;
  second=ClusNumNext(dv,c);
  third=ClusNumNext(dv,c,2);
  tail=ClusNumNext(dv,c,149);
  if (c<2 || second<2 || third<2 || tail<2 || c/128==tail/128) goto close;
  if (FBlkRead(f,out,0,1) && !MemCmp(out,src,BLK_SIZE) &&
      dv->cur_fat_blk_num==c/128) res|=2;
  (*select)(dv,tail,3);
  if (FBlkRead(f,out,1,1) && !MemCmp(out,src+BLK_SIZE,BLK_SIZE) &&
      dv->cur_fat_blk_num==tail/128) res|=4;
  if (FBlkRead(f,out,2,1) && f->clus==second &&
      dv->cur_fat_blk_num==second/128) res|=8;
  if (FBlkRead(f,out,298,2) && !MemCmp(out,src+298*BLK_SIZE,2*BLK_SIZE) &&
      f->clus==tail && dv->cur_fat_blk_num==tail/128) res|=16;
  if (FBlkRead(f,out,0,128) && !MemCmp(out,src,128*BLK_SIZE) &&
      dv->cur_fat_blk_num==f->clus/128) res|=32;
  if (FBlkRead(f,out,248,24) && !MemCmp(out,src+248*BLK_SIZE,24*BLK_SIZE) &&
      dv->cur_fat_blk_num==f->clus/128) res|=64;

  // Select the other mirror and change only the clean in-memory link.
  (*select)(dv,tail,3);
  (*select)(dv,c,1);
  fat=dv->cur_fat_blk;
  fat[c%128]=third;
  if (FBlkRead(f,out,2,1) && f->clus==third &&
      !MemCmp(out,src+4*BLK_SIZE,BLK_SIZE)) res|=128;
  if (FBlkRead(f,out,0,4) && !MemCmp(out,src,2*BLK_SIZE) &&
      !MemCmp(out+2*BLK_SIZE,src+4*BLK_SIZE,2*BLK_SIZE)) res|=256;
  if (dv->cur_fat_blk_num==c/128) fat[c%128]=second;
  (*select)(dv,tail,3);
  (*select)(dv,c,3);
  if (ClusNumNext(dv,c)==second && !dv->fat_blk_dirty) res|=512;

  MemSet(out,0,300*BLK_SIZE);
  which=0;
  start=tS;
  for (i=0;i<300;i++) {
    if (!FBlkRead(f,out+i*BLK_SIZE,i,1)) break;
    if (dv->cur_fat_blk_num==f->clus/128) which++;
  }
  ms=ToI64((tS-start)*1000);
  if (which==300) res|=1024;
  if (i==300 && !MemCmp(out,src,300*BLK_SIZE) && f->fblk_num==300 &&
      f->file_clus_num==149 && f->clus==tail) res|=2048;
  // A protected dirty sector fails after the new cluster data arrives.
  dv->fat_blk_dirty|=1;
  dv->bd->flags=(dv->bd->flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  if (WalkReadError(f,out,0,1)=='BlkDev' && !dv->owning_task &&
      !dv->bd->owning_task && dv->cur_fat_blk_num==tail/128 &&
      dv->fat_blk_dirty&1 && f->clus==c && !f->file_clus_num &&
      f->fblk_num==300 && !MemCmp(f->clus_buf,src,2*BLK_SIZE)) res|=4096;
  if (FBlkRead(f,out,0,1) && !MemCmp(out,src,BLK_SIZE) &&
      f->fblk_num==1 && dv->cur_fat_blk_num==tail/128 &&
      dv->fat_blk_dirty&1) res|=8192;
  dv->bd->flags=flags&~BDF_READ_ONLY;
  (*select)(dv,c,3);
  // ClusNumNext compares the full word with the end marker.
  fat[c%128]=second|0x10000000;
  if (DrvLock(dv)) {
    if (WalkReadError(f,out,2,1)=='Drv' && dv->owning_task==Fs &&
        dv->bd->owning_task==Fs && f->clus==-1 &&
        f->file_clus_num==1 && f->fblk_num==1) res|=16384;
    DrvUnlock(dv);
  }
  MemSet(out,0,4*BLK_SIZE);
  if (WalkReadError(f,out,0,4)=='Drv' && !dv->owning_task &&
      !dv->bd->owning_task && f->clus==-1 && f->file_clus_num==1 &&
      f->fblk_num==1 && !MemCmp(out,src,2*BLK_SIZE) &&
      !out[2*BLK_SIZE] && !out[3*BLK_SIZE]) res|=32768;
  // Retrying at the invalid cluster compares equal to the cached sentinel.
  MemSet(out,0,3*BLK_SIZE);
  if (!WalkReadError(f,out,2,3) && !MemCmp(out,src,2*BLK_SIZE) &&
      !MemCmp(out+2*BLK_SIZE,src,BLK_SIZE) && f->fblk_num==5 &&
      f->clus==-1 && f->file_clus_num==1) res|=65536;
  if (!WalkReadError(f,out,6,1) && !MemCmp(out,src,BLK_SIZE) &&
      f->fblk_num==7 && f->clus==-1 && f->file_clus_num==1) res|=131072;
  fat[c%128]=second;
  FClose(f);
  f=FOpen(name,"r");
  if (!f) goto remove;
  (*select)(dv,c,3);
  fat[c%128]=second|0x10000000;
  MemSet(out,0xAB,2*BLK_SIZE);
  MemSet(out+2*BLK_SIZE,0,2*BLK_SIZE);
  if (!WalkReadError(f,out,2,2) && !MemCmp(out,out+2*BLK_SIZE,2*BLK_SIZE) &&
      f->fblk_num==4 && f->clus==-1 && f->file_clus_num==-1) res|=262144;
  fat[c%128]=second;
  if (FBlkRead(f,out,2,2) && !MemCmp(out,src+2*BLK_SIZE,2*BLK_SIZE) &&
      f->fblk_num==4 && f->clus==second && f->file_clus_num==1) res|=524288;
close:
  FClose(f);
remove:
  Del(name,,,FALSE);
restore:
  dv->bd->flags=flags;
done:
  Free(out);
  Free(src);
  "FAT32 single-sector reads %d ms\n",ms;
  "FAT32 stream walk %X DONE\n",res;
}

Fat32WalkProbe;
