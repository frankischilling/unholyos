// Compare the CFile buffer and block cursor across a short final ISO sector.
U0 ISO1StreamProbe(CDrv *dv)
{
  U8 *buf=MAlloc(5*BLK_SIZE),*name="T:/Stream.BIN";
  CFile *f;
  I64 res=0,i;
  f=FOpen(name,"r");
  if (f) {
    if (!f->flags && f->max_blk==4 && FSize(f)==DVD_BLK_SIZE+17 &&
        f->clus==INVALID_CLUS && f->file_clus_num==INVALID_CLUS) res|=1;
    if (FBlkRead(f,buf,0,5) && f->clus==20 && f->file_clus_num==1 &&
        f->fblk_num==5 && *f->clus_buf==0x44 && f->clus_buf[BLK_SIZE]==0x41 &&
        f->clus_buf[DVD_BLK_SIZE-1]==0x43) res|=2;
    for (i=0;i<5*BLK_SIZE;i++)
      if (buf[i]!=0x40+i/BLK_SIZE) break;
    if (i==5*BLK_SIZE && !FBlkRead(f,buf) && f->fblk_num==5) res|=4;
    if (FBlkRead(f,buf,1,2) && *buf==0x41 && buf[BLK_SIZE]==0x42 &&
        f->clus==19 && !f->file_clus_num && f->fblk_num==3) res|=8;
    // FSetClus returns the same cluster on a hit, even across a boundary.
    if (FBlkRead(f,buf,,2) && *buf==0x43 && buf[BLK_SIZE]==0x40 &&
        f->clus==19 && !f->file_clus_num && f->fblk_num==5) res|=16;
    if (FBlkRead(f,buf,4) && *buf==0x44 && f->clus==20 &&
        f->file_clus_num==1) res|=32;
    FClose(f);
  }
  f=FOpen("T:/Across.BIN.C","rc");
  if (f && f->flags==FF_CONTIGUOUS && FBlkRead(f,buf,4) && *buf==7 &&
      f->clus==INVALID_CLUS && f->file_clus_num==INVALID_CLUS) res|=64;
  FClose(f);
  try {
    f=FOpen(name,"rc");
    FClose(f);
  } catch {
    if (Fs->except_ch=='File') res|=128;
    Fs->catch_except=TRUE;
  }
  if (Clus2Blk(dv,19)==76 && ClusNumNext(dv,19,2)==21 &&
      ClusBlkRead(dv,buf,19,5)==21 && *buf==0x40 &&
      buf[5*BLK_SIZE-1]==0x44) res|=256;
  f=FOpen("T:/Empty.TXT","r");
  if (f && f->max_blk==-1 && FBlkRead(f,buf,0,0) && !FBlkRead(f,buf) &&
      !f->fblk_num && f->clus==INVALID_CLUS) res|=512;
  FClose(f);
  Free(buf);
  "ISO stream %X DONE\n",res;
}

ISO1StreamProbe(Let2Drv('T'));

#ifdef ISO1_NATIVE
// Caller names can put the last letter beyond the terminal's right edge.
I64 ISO1ErrorCount()
{
  U8 *doc=DocSave(DocPut),*p=doc,*msg="File System Not Supported";
  I64 n=0;
  while (p=StrMatch(msg,p)) {
    n++;
    p+=StrLen(msg);
  }
  Free(doc);
  return n;
}

// The C drive here is the disposable FAT32 test image.
U0 ISO1CopyProbe(CDrv *dv)
{
  U8 *src="T:/Stream.BIN",*dst="C:/Stream.BIN",*buf;
  CDrv *fat=Let2Drv('C');
  I64 flags=fat->bd->flags,res=0,i,size,errors;
  fat->bd->flags&=~BDF_READ_ONLY;
  if (CopySingle(src,dst)) {
    buf=FileRead(dst,&size);
    if (buf && size==DVD_BLK_SIZE+17) {
      for (i=0;i<size;i++)
        if (buf[i]!=0x40+i/BLK_SIZE) break;
      if (i==size) res|=1;
    }
    Free(buf);
    Del(dst,,,FALSE);
  }
  fat->bd->flags=flags;
  errors=ISO1ErrorCount;
  if (!Del(src,,,FALSE) && FileFind(src) && Fs->cur_dv==dv) res|=2;
  if (ISO1ErrorCount==errors+1) res|=16;
  buf=MAlloc(DVD_BLK_SIZE);
  DrvLock(dv);
  try {
    ClusBlkWrite(dv,buf,19,1);
  } catch {
    if (Fs->except_ch=='Drv' && dv->owning_task==Fs) res|=4;
    Fs->catch_except=TRUE;
  }
  DrvUnlock(dv);
  if (ClusRead(dv,buf,19,1)==20 && *buf==0x40 &&
      buf[DVD_BLK_SIZE-1]==0x43 && !dv->owning_task) res|=8;
  Free(buf);
  "ISO copy %X DONE\n",res;
}

ISO1CopyProbe(Let2Drv('T'));
#endif
