Bool StreamSector(U8 *buf,I64 block,U8 value)
{
  I64 i;
  buf+=block*BLK_SIZE;
  for (i=0;i<BLK_SIZE;i++)
    if (buf[i]!=value) return FALSE;
  return TRUE;
}

I64 StreamReadMatrix(U8 *name,U8 *src,U8 *out)
{
  CFile *f=FOpen(name,"r");
  I64 blk,cnt,warm,seed,i,j,idx,n=0;
  Bool ok;
  if (!f) return 0;
  for (blk=0;blk<7;blk++)
    for (cnt=1;cnt<=7-blk;cnt++)
      for (warm=0;warm<2;warm++) {
        if (warm)
          seed=blk;
        else if (blk<2)
          seed=2;
        else
          seed=0;
        MemSet(out,0xC3,8*BLK_SIZE);
        if (!FBlkRead(f,out,seed,1) || !FBlkRead(f,out,blk,cnt)) goto done;
        idx=(blk+cnt-1)/2;
        if (warm) idx=blk/2;
        ok=f->fblk_num==blk+cnt && f->file_clus_num==idx &&
           f->clus==ClusNumNext(f->dv,f->de.clus,idx) &&
           StreamSector(out,cnt,0xC3);
        for (i=0;i<cnt;i++) {
          j=blk+i;
          if (warm) j=2*idx+j%2;
          if (MemCmp(out+i*BLK_SIZE,src+j*BLK_SIZE,BLK_SIZE))
            ok=FALSE;
        }
        if (ok) n++;
      }
done:
  FClose(f);
  return n;
}

I64 StreamCacheState(U8 *name,U8 *src,U8 *out)
{
  CFile *f=FOpen(name,"r");
  I64 res=0;
  if (!f) return 0;
  if (FBlkRead(f,out,2,2)) {
    MemSet(f->clus_buf,0xE4,2*BLK_SIZE);
    if (FBlkRead(f,out,2,1) && StreamSector(out,0,0xE4)) res|=1;
    if (FBlkRead(f,out,0,4) && !MemCmp(out,src,4*BLK_SIZE) &&
        !MemCmp(f->clus_buf,src+2*BLK_SIZE,2*BLK_SIZE)) res|=2;
  }
  if (FBlkRead(f,out,4,2)) {
    MemSet(f->clus_buf,0xE4,2*BLK_SIZE);
    if (FBlkRead(f,out,0,7) && !MemCmp(out,src,7*BLK_SIZE) &&
        StreamSector(f->clus_buf,1,0x35)) res|=4;
  }
  FClose(f);
  f=FOpen(name,"w+");
  if (!f) return res;
  if (FBlkRead(f,out,6,1) && FBlkRead(f,out,6,4) && f->fblk_num==10 &&
      f->file_clus_num==3 && !MemCmp(out,src+6*BLK_SIZE,2*BLK_SIZE) &&
      !MemCmp(out+2*BLK_SIZE,src+6*BLK_SIZE,2*BLK_SIZE))
    res|=8;
  FClose(f);
  return res;
}

I64 StreamBoundedWrite(U8 *name,U8 *src,U8 *out)
{
  CFile *f;
  I64 res=0,i;
  for (i=0;i<2;i++) {
    f=FOpen(name,"w+",3);
    if (!f) break;
    if (FBlkRead(f,out,0,2) && FBlkWrite(f,src+5*BLK_SIZE,2,1) &&
        StreamSector(f->clus_buf,0,0x35) && StreamSector(f->clus_buf,1,0x31))
      res|=1<<i;
    if (!i)
      FBlkRead(f,out,0,1);
    FClose(f);
    f=FOpen(name,"r");
    if (!f) break;
    if (FSize(f)==7*BLK_SIZE && FBlkRead(f,out,2,2) &&
        StreamSector(out,0,0x35)) {
      if (!i && StreamSector(out,1,0x33)) res|=4;
      if (i && StreamSector(out,1,0x31)) res|=8;
    }
    FClose(f);
  }
  return res;
}

I64 StreamFragment(U8 *name,U8 *src,U8 *out)
{
  U8 *gap="C:/SUB/BufferGap.BIN";
  I64 count=0,c,next;
  CFile *f;
  if (FileFind(gap) || FileFind(name)) return 0;
  f=FOpen(name,"w");
  if (!f) return 0;
  if (FBlkWrite(f,src,0,2) && FileWrite(gap,src,2*BLK_SIZE) &&
      FBlkWrite(f,src+2*BLK_SIZE,2,5)) {
    c=f->de.clus;
    next=ClusNumNext(f->dv,c);
    FClose(f);
    if (next>1 && next!=c+1)
      count=StreamReadMatrix(name,src,out);
  } else
    FClose(f);
  Del(name,,,FALSE);
  Del(gap,,,FALSE);
  return count;
}

U0 Fat32BufferProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile *f;
  U8 *name="C:/SUB/Buffer.BIN",*src=MAlloc(8*BLK_SIZE),*out=MAlloc(8*BLK_SIZE);
  I64 i,flags,res=0,c,reads=0,fragment=0,write=0,cache=0;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      dv->drv_offset!=2048 || dv->size!=132130 || FileFind(name)) goto done;
  for (i=0;i<8;i++)
    MemSet(src+i*BLK_SIZE,0x30+i,BLK_SIZE);
  flags=dv->bd->flags;
  dv->bd->flags&=~BDF_READ_ONLY;
  f=FOpen(name,"w",8);
  if (!f) goto restore;
  if (FBlkWrite(f,src,0,8)) res|=1;
  f->de.size=7*BLK_SIZE;
  FClose(f);
  f=FOpen(name,"r");
  if (!f) goto remove;
  if (f->max_blk==6 && FBlkRead(f,out,0,7) && !MemCmp(src,out,7*BLK_SIZE) &&
      f->fblk_num==7 && f->file_clus_num==3) res|=2;
  if (StreamSector(f->clus_buf,0,0x36) && StreamSector(f->clus_buf,1,0x35))
    res|=4;
  if (FBlkRead(f,out,2,1) && StreamSector(out,0,0x32)) res|=8;
  c=f->clus;
  if (FBlkRead(f,out,2,4) && !MemCmp(src+2*BLK_SIZE,out,2*BLK_SIZE) &&
      !MemCmp(src+2*BLK_SIZE,out+2*BLK_SIZE,2*BLK_SIZE)) res|=16;
  if (f->clus==c && f->file_clus_num==1 && f->fblk_num==6) res|=32;
  if (FBlkRead(f,out) && StreamSector(out,0,0x36) &&
      f->file_clus_num==3 && f->fblk_num==7) res|=64;
  if (FBlkRead(f,out,2,1) && FBlkRead(f,out,3,4) &&
      StreamSector(out,0,0x33) && StreamSector(out,1,0x32) &&
      StreamSector(out,2,0x33) && StreamSector(out,3,0x32) &&
      f->clus==c && f->file_clus_num==1 && f->fblk_num==7) res|=128;
  if (FBlkRead(f,out,0,5) && !MemCmp(src,out,5*BLK_SIZE) &&
      f->file_clus_num==2 && f->fblk_num==5) res|=256;
  if (!FBlkRead(f,out,5,3) && f->fblk_num==5 && f->file_clus_num==2)
    res|=512;
  FClose(f);
  f=FOpen(name,"r");
  if (!f) goto remove;
  MemSet(f->clus_buf,0xA5,2*BLK_SIZE);
  if (FBlkRead(f,out,6,1) && StreamSector(out,0,0x36) &&
      StreamSector(f->clus_buf,1,0xA5)) res|=1024;
  FClose(f);
  f=FOpen(name,"w+");
  if (!f) goto remove;
  MemSet(src,0x6A,BLK_SIZE);
  if (FBlkWrite(f,src,0,1) && FBlkRead(f,out,1,4) &&
      StreamSector(out,0,0x31) && StreamSector(out,1,0x6A) &&
      StreamSector(out,2,0x31) && StreamSector(out,3,0x6A)) res|=2048;
  if (f->flags&FF_BUF_DIRTY && !f->file_clus_num && f->fblk_num==5)
    res|=4096;
  if (FBlkRead(f,out,2,1) && StreamSector(out,0,0x32) &&
      !(f->flags&FF_BUF_DIRTY) && f->file_clus_num==1) res|=8192;
  FClose(f);
  f=FOpen(name,"r");
  if (f && FBlkRead(f,out,0,7) && !MemCmp(src,out,7*BLK_SIZE))
    res|=16384;
  FClose(f);
  reads=StreamReadMatrix(name,src,out);
  cache=StreamCacheState(name,src,out);
  write=StreamBoundedWrite(name,src,out);
  fragment=StreamFragment("C:/SUB/BufferFrag.BIN",src,out);
remove:
  Del(name,,,FALSE);
restore:
  dv->bd->flags=flags;
done:
  Free(src);
  Free(out);
  "FAT32 stream buffer %X %d %d %X %X DONE\n",res,reads,fragment,write,cache;
}

Fat32BufferProbe;
