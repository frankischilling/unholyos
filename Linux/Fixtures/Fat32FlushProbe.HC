// Compare buffered cluster writes with Terry A. Davis's DskCFile.HC.
U0 Fat32FlushProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFile *f;
  CCacheBlk *(*find)(CDrv *dv,I64 blk),*p;
  U0 (*drop)(CDrv *dv);
  U0 (*init)(I64 size);
  U8 *name="C:/SUB/Flush.BIN",*buf=MAlloc(6*BLK_SIZE),*out=MAlloc(6*BLK_SIZE);
  I64 flags,c,blk,i,error=0,bits=0;
  Bool temporary=!blkdev.cache_base;
  find=&DskCacheFind;
  drop=&DskCacheInvalidate2;
  init=&DskCacheInit;
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
        dv->drv_offset!=2048 || dv->size!=132130 || FileFind(name)) goto done;
  bd=dv->bd;
  flags=bd->flags;
  if (temporary) (*init)(0x10000);
  bd->flags=(flags|BDF_READ_CACHE)&~BDF_READ_ONLY;
  for (i=0;i<6;i++) MemSet(buf+i*BLK_SIZE,0x61+i,BLK_SIZE);
  f=FOpen(name,"w",6);
  if (!f) goto restore;
  c=f->de.clus;
  blk=Clus2Blk(dv,c);
  if (ClusNumNext(dv,c)==c+1 && ClusNumNext(dv,c,2)==c+2) bits|=1;
  (*drop)(dv);
  if (FBlkWrite(f,buf,0,6) && f->fblk_num==6 && f->clus==c+2 &&
        f->file_clus_num==2 && f->flags&FF_BUF_DIRTY) bits|=2;
  for (i=0;i<4;i++) {
    p=(*find)(dv,blk+i);
    if (!p || MemCmp(p->body,buf+i*BLK_SIZE,BLK_SIZE)) break;
  }
  if (i==4) bits|=4;
  if (!(*find)(dv,blk+4) && !(*find)(dv,blk+5) &&
        !MemCmp(f->clus_buf,buf+4*BLK_SIZE,2*BLK_SIZE)) bits|=8;
  bd->flags=(bd->flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  try {
    FClose(f);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags&=~BDF_READ_ONLY;
  if (error=='BlkDev') {
    if (f->flags&FF_BUF_DIRTY && f->clus==c+2 &&
          !dv->owning_task && !bd->owning_task) bits|=16;
    FClose(f);
    for (i=4;i<6;i++) {
      p=(*find)(dv,blk+i);
      if (!p || MemCmp(p->body,buf+i*BLK_SIZE,BLK_SIZE)) break;
    }
    if (i==6) bits|=32;
    (*drop)(dv);
    if (BlkRead(dv,out,blk,6) && !MemCmp(buf,out,6*BLK_SIZE)) bits|=64;
  }
  Del(name,,,FALSE);
restore:
  bd->flags=flags;
  if (temporary) (*init)(0);
done:
  Free(out);
  Free(buf);
  "FAT32 flush %X DONE\n",bits;
}
Fat32FlushProbe;
