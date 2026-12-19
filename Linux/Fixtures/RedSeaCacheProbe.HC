// Check sector writes from Terry A. Davis's FileSysRedSea.HC and DskCFile.HC.
U0 RedSeaCacheProbe()
{
  CDrv *dv;
  CBlkDev *bd;
  CFile *f;
  CDirEntry de;
  U8 name[32];
  CCacheBlk *(*find)(CDrv *dv,I64 blk),*c;
  U0 (*init)(I64 size);
  U0 (*drop)(CDrv *dv);
  U8 *buf=CAlloc(2*BLK_SIZE),*out=MAlloc(BLK_SIZE);
  I64 flags,marker,blk,bits=0,i,t;
  Bool temporary=!blkdev.cache_base;
  find=&DskCacheFind;
  init=&DskCacheInit;
  drop=&DskCacheInvalidate2;
  if (!buf || !out || Let2Drv('A',FALSE)) goto done;
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  BlkDevAdd(bd,,FALSE,TRUE);
  dv=Let2Drv('A');
  flags=bd->flags;
  if (temporary) (*init)(0x10000);
  MemSet(buf,0x51,BLK_SIZE);
  MemSet(buf+BLK_SIZE,0x37,17);
  bd->flags&=~BDF_READ_CACHE;
  t=GetTSC;
  for (i=0;i<16;i++)
    marker=FileWrite("A:/Keep.DD",buf,BLK_SIZE);
  t=(GetTSC-t)*1000000/cnts.time_stamp_freq;
  "RAM writes %d us\n",t;
  if (marker>0 && !(*find)(dv,marker)) bits|=1;
  bd->flags|=BDF_READ_CACHE;
  BlkRead(dv,out,marker,1);
  blk=FileWrite("A:/Two.DD",buf,BLK_SIZE+17);
  if ((c=(*find)(dv,marker)) && !MemCmp(c->body,buf,BLK_SIZE)) bits|=2;
  if ((c=(*find)(dv,blk)) && !MemCmp(c->body,buf,BLK_SIZE)) bits|=4;
  if ((c=(*find)(dv,blk+1)) && !MemCmp(c->body,buf+BLK_SIZE,17)) bits|=8;
  c=(*find)(dv,dv->root_clus);
  if (c && c==blkdev.cache_ctrl->last_lru &&
        !MemCmp(c->body,bd->RAM_dsk+dv->root_clus*BLK_SIZE,BLK_SIZE)) bits|=16;
  buf[0]=0x98;
  blk=FileWrite("A:/Two.DD",buf,BLK_SIZE);
  if ((c=(*find)(dv,blk)) && !MemCmp(c->body,buf,BLK_SIZE) &&
        (*find)(dv,marker)) bits|=32;
  if (Del("A:/Two.DD",,,FALSE)==1 && (*find)(dv,marker)) bits|=64;
  f=FOpen("A:/Stream.DD","w",1);
  if (f) {
    blk=f->de.clus;
    FBlkWrite(f,buf,0,1);
    FClose(f);
    if ((c=(*find)(dv,blk)) && !MemCmp(c->body,buf,BLK_SIZE) &&
          (*find)(dv,marker)) bits|=128;
  }
  if (DirMk("A:/Long",10) && FileFind("A:/Long",&de,FUF_JUST_DIRS)) {
    blk=de.clus;
    if (de.size==2*BLK_SIZE && (c=(*find)(dv,blk)) &&
          !MemCmp(c->body,bd->RAM_dsk+blk*BLK_SIZE,BLK_SIZE)) bits|=256;
    MemSet(out,0,BLK_SIZE);
    if ((c=(*find)(dv,blk+1)) && !MemCmp(c->body,out,BLK_SIZE)) bits|=512;
    Free(de.full_name);
  }
  if (DirMk("A:/Grow")) {
    for (i=0;i<6;i++) {
      StrPrint(name,"A:/Grow/F%d.DD",i);
      if (!FileWrite(name,buf,1)) break;
    }
    if (i==6 && FileFind("A:/Grow",&de,FUF_JUST_DIRS)) {
      blk=de.clus;
      if (de.size==2*BLK_SIZE && (c=(*find)(dv,blk)) &&
            !MemCmp(c->body,bd->RAM_dsk+blk*BLK_SIZE,BLK_SIZE)) bits|=1024;
      if ((c=(*find)(dv,blk+1)) && !MemCmp(c->body,out,BLK_SIZE) &&
            (*find)(dv,marker)) bits|=2048;
      Free(de.full_name);
    }
  }
  (*drop)(dv);
  bd->flags=flags;
  if (temporary) (*init)(0);
  BlkDevDel(bd);
done:
  Free(out);
  Free(buf);
  "RedSea cache %X DONE\n",bits;
}
RedSeaCacheProbe;
