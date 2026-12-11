Bool Fat32LongStream(Bool create)
{
  I64 blocks=300,bytes=blocks*BLK_SIZE,i,size,attr,stream_ms=0,raw_ms=0;
  U8 *src=MAlloc(bytes),*dst=MAlloc(bytes),*raw;
  CFile *f;
  F64 start;
  Bool okay=src && dst;
  if (okay) {
    for (i=0;i<bytes;i++) src[i]=i*19+(i>>9);
    if (create) {
      f=FOpen("C:/LONG.BIN","w",blocks);
      okay=f && FBlkWrite(f,src,0,128) &&
          FBlkWrite(f,src+128*BLK_SIZE,FFB_NEXT_BLK,128) &&
          FBlkWrite(f,src+256*BLK_SIZE,FFB_NEXT_BLK,blocks-256);
      FClose(f);
    }
    if (okay) {
      f=FOpen("C:/LONG.BIN","r");
      start=tS;
      okay=f && FBlkRead(f,dst,0,blocks);
      stream_ms=ToI64((tS-start)*1000);
      okay=okay && !MemCmp(src,dst,bytes) && f->fblk_num==blocks &&
          f->file_clus_num==(blocks-1)/f->dv->spc &&
          !MemCmp(src+bytes-f->dv->spc*BLK_SIZE,f->clus_buf,f->dv->spc*BLK_SIZE) &&
          FBlkRead(f,dst,127,2) && !MemCmp(src+127*BLK_SIZE,dst,2*BLK_SIZE) &&
          f->fblk_num==129 && f->file_clus_num==128/f->dv->spc &&
          FBlkRead(f,dst,1,blocks-2) && !MemCmp(src+BLK_SIZE,dst,bytes-2*BLK_SIZE) &&
          f->fblk_num==blocks-1 && f->file_clus_num==(blocks-2)/f->dv->spc &&
          FBlkRead(f,dst) && !MemCmp(src+bytes-BLK_SIZE,dst,BLK_SIZE);
      FClose(f);
    }
    if (okay) {
      start=tS;
      raw=FileRead("C:/LONG.BIN",&size,&attr);
      raw_ms=ToI64((tS-start)*1000);
      okay=raw && size==bytes && !MemCmp(src,raw,bytes) && !raw[bytes];
      Free(raw);
    }
  }
  "FAT32 read times %d %d ms\n",stream_ms,raw_ms;
  Free(src);
  Free(dst);
  return okay;
}

U0 Fat32LongStreamProbe()
{
  CBlkDev *bd=Let2BlkDev('C',FALSE);
  I64 flags;
  Bool create,okay=FALSE;
  if (!bd) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    bd=Let2BlkDev('C',FALSE);
  }
  if (bd) {
    flags=bd->flags;
    create=!FileFind("C:/LONG.BIN");
    if (create) bd->flags&=~BDF_READ_ONLY;
    okay=Fat32LongStream(create);
    bd->flags=flags;
  }
  "FAT32 long stream %d\n",okay;
}

Fat32LongStreamProbe;
