// Check the selected FAT with the test disk's fragmented file and split name.
// FileSysFAT.HC by Terry A. Davis reads each directory and data cluster in turn.
extern Bool RedSeaFileFind(CDrv *dv,I64 cur_dir_clus,U8 *name,
                           CDirEntry *_res,I64 fuf_flags=0);
extern Bool FAT32FileFind(CDrv *dv,I64 cur_dir_clus,U8 *name,
                          CDirEntry *_res,I64 fuf_flags=0);
extern U8 *FAT32FileRead(CDrv *dv,U8 *cur_dir,U8 *filename,
                        I64 *_size,I64 *_attr);

Bool FatFragmentBytes(U8 *buf,I64 size,Bool swap)
{
  I64 i,j;
  if (!buf || size!=2501 || buf[size]) return FALSE;
  for (i=0;i<5*BLK_SIZE;i++) {
    j=i;
    if (swap && i>=1024) {
      if (i<2048) j+=1024;
      else j-=1024;
    }
    if (i!=size && buf[i]!=((j*37+(j>>8)+1)&255)) return FALSE;
  }
  return TRUE;
}

// ClusBlkRead still calls ClusNumNext after reading the last data block.
// Only the sector selection matters once the requested bytes are complete.
I64 FatLastLink(CDrv *dv)
{
  U32 ends[6],*fat=dv->cur_fat_blk;
  I64 bits=0,i,size,attr,saved=fat[7],flags=dv->bd->flags;
  U8 *buf,*last=MAlloc(BLK_SIZE);
  U0 (*invalidate)(CDrv *drive);
  U0 (*select)(CDrv *drive,I64 cluster,I64 selector);
  invalidate=&DskCacheInvalidate2;
  select=&DrvFATBlkSet;
  ends[0]=0;
  ends[1]=1;
  ends[2]=7;
  ends[3]=12;
  ends[4]=0x0FFFFFF7;
  ends[5]=0x10000009;
  for (i=0;i<6;i++) {
    fat[7]=ends[i];
    buf=FAT32FileRead(dv,"/","FRAG.BIN",&size,&attr);
    if (FatFragmentBytes(buf,size,FALSE) && attr==0x20 &&
        !dv->cur_fat_blk_num && fat[7]==ends[i] && !dv->fat_blk_dirty)
      bits|=1<<i;
    Free(buf);
  }
  fat[7]=saved;

  // Redirect only the in-memory link. Cluster 128 starts a new FAT sector.
  if (blkdev.cache_base && BlkRead(dv,last,Clus2Blk(dv,128),1)) {
    (*invalidate)(dv);
    dv->bd->flags|=BDF_READ_CACHE;
    fat[12]=128;
    buf=FileRead("C:/FRAG.BIN",&size,&attr);
    if (buf && size==2501 && !buf[size] && !MemCmp(buf+2048,last,453) &&
        !MemCmp(buf+2502,last+454,58) && dv->cur_fat_blk_num==1 &&
        !fat[0] && !dv->fat_blk_dirty) bits|=64;
    if (blkdev.cache_ctrl->last_lru->dv==dv &&
        blkdev.cache_ctrl->last_lru->blk==dv->fat1+1 &&
        blkdev.cache_ctrl->last_lru->last_lru->blk==Clus2Blk(dv,128))
      bits|=128;
    Free(buf);
    (*invalidate)(dv);
    dv->bd->flags=flags;
    (*select)(dv,2,3);
  }
  Free(last);
  return bits;
}

U0 Fat32WholeProbe()
{
  I64 res=0,size,attr;
  U8 *buf;
  U32 *fat;
  CDrv *dv=Let2Drv('C',FALSE),*dvd;
  CBlkDev *bd;
  CDirEntry de,blank;
  MemSet(&blank,0,sizeof(CDirEntry));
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
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      dv->root_clus!=2 || dv->fat1==dv->fat2 || dv->fat_blk_dirty)
    goto done;
  buf=FAT32FileRead(dv,"/","FRAG.BIN",&size,&attr);
  if (FatFragmentBytes(buf,size,FALSE) && attr&0x20) res|=1;
  Free(buf);
  (*select)(dv,128,3);
  (*select)(dv,2,1);
  fat=dv->cur_fat_blk;
  if (fat[2]!=9 || fat[5]!=12 || fat[12]!=7 || fat[7]<0x0FFFFFF8)
    goto done;
  // Switch only the clean copy in memory. No FAT sector is written.
  fat[5]=7;
  fat[7]=12;
  fat[12]=0x0FFFFFFF;
  if (FileFind("C:/FRAG.BIN",&de) && de.clus==5 && de.size==2501 &&
      fat[5]==7 && !dv->cur_fat_blk_num) res|=2;
  Free(de.full_name);
  buf=FAT32FileRead(dv,"/","FRAG.BIN",&size,&attr);
  if (FatFragmentBytes(buf,size,TRUE)) res|=4;
  Free(buf);
  buf=FileRead("C:/FRAG.BIN",&size,&attr);
  if (FatFragmentBytes(buf,size,TRUE)) res|=8;
  Free(buf);
  if (!dv->cur_fat_blk_num && fat[5]==7 && fat[7]==12 &&
      !dv->fat_blk_dirty) res|=16;
  (*select)(dv,128,3);
  (*select)(dv,2,3);
  if (fat[5]==12 && fat[12]==7 && fat[7]>=0x0FFFFFF8) res|=32;

  // An early end hides the rest of the directory, including a split name.
  fat[2]=0x10000009;
  if (!FileFind("C:/LongNameExample.txt",&de) && fat[2]==0x10000009)
    res|=64;
  Free(de.full_name);
  if (FileFind("C:/SUB/NEST.TXT",&de) && de.clus==8 && de.size==611)
    res|=128;
  Free(de.full_name);
  fat[2]=9;
  if (FileFind("C:/LongNameExample.txt",&de) && de.clus==11) res|=256;
  Free(de.full_name);

  // The declared size only requires three clusters, even with another link.
  fat[7]=128;
  buf=FAT32FileRead(dv,"/","FRAG.BIN",&size,&attr);
  if (FatFragmentBytes(buf,size,FALSE) && !dv->cur_fat_blk_num &&
      fat[7]==128) res|=512;
  Free(buf);
  (*select)(dv,128,3);
  (*select)(dv,2,1);
  if (fat[2]==9 && fat[7]>=0x0FFFFFF8 && !dv->fat_blk_dirty) res|=1024;
  (*select)(dv,128,3);
  buf=FileRead("C:/FRAG.BIN",&size);
  if (FatFragmentBytes(buf,size,FALSE) && !dv->cur_fat_blk_num &&
      fat[7]>=0x0FFFFFF8 && !dv->owning_task && !dv->bd->owning_task)
    res|=2048;
  Free(buf);
  res|=FatLastLink(dv)<<20;
  if (FAT32FileFind(dv,2,"FRAG.BIN",&de,FUF_JUST_FILES) &&
      !de.full_name && !de.next && !de.parent && !de.sub &&
      de.clus==5 && de.size==2501 && !StrCmp(de.name,"FRAG.BIN"))
    res|=4096;
  MemSet(&de,0xAB,sizeof(CDirEntry));
  if (!FAT32FileFind(dv,2,"FRAG.BIN",&de,FUF_JUST_DIRS) &&
      !MemCmp(&de,&blank,sizeof(CDirEntry))) res|=8192;
  if (FAT32FileFind(dv,2,"SUB",&de,FUF_JUST_DIRS) && de.clus==3 &&
      FAT32FileFind(dv,de.clus,"NEST.TXT",&de) && de.size==611 &&
      !de.full_name) res|=16384;
  if (FAT32FileFind(dv,2,"LongNameExample.txt",&de) &&
      de.clus==11 && !StrCmp(de.name,"LongNameExample.txt") &&
      !FAT32FileFind(dv,2,"LONGNA~1.TXT",&de)) res|=32768;
  de.size=123;
  try {
    FAT32FileFind(dv,2,"SUB",&de,FUF_SINGLE);
  } catch {
    if (Fs->except_ch=='FUF' && de.size==123 && !dv->owning_task)
      res|=65536;
    Fs->catch_except=TRUE;
  }
  dvd=Let2Drv('T',FALSE);
  if (!dvd || dvd->fs_type!=FSt_REDSEA) goto done;
  if (RedSeaFileFind(dvd,dvd->root_clus,".",&de,FUF_JUST_DIRS) &&
      de.clus==dvd->root_clus && de.size && !StrCmp(de.name,".") &&
      !de.full_name && !de.next && !de.sub) res|=131072;
  MemSet(&de,0xAB,sizeof(CDirEntry));
  if (!RedSeaFileFind(dvd,dvd->root_clus,".",&de,FUF_JUST_FILES) &&
      !MemCmp(&de,&blank,sizeof(CDirEntry))) res|=262144;
  de.size=456;
  try {
    RedSeaFileFind(dvd,dvd->root_clus,".",&de,FUF_SINGLE);
  } catch {
    if (Fs->except_ch=='FUF' && de.size==456 && !dvd->owning_task)
      res|=524288;
    Fs->catch_except=TRUE;
  }
done:
  "FAT32 whole reads %X DONE\n",res;
}
Fat32WholeProbe;
