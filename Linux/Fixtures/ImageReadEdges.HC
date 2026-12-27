// ImageTransfers gives us two writable RedSea images backed by a RAM disk.
// Check the last three sectors with every arrangement of cache hits.
I64 image_read_edges;

Bool ImageReadEdges(CDrv *inner,CDrv *outer,U8 *buf,U8 *out)
{
  CDrv *base=outer->bd->file_dsk->dv,*cache;
  CBlkDev *a=outer->bd,*b=inner->bd,*bd=base->bd;
  U0 (*add)(CDrv *drive,U8 *data,I64 block,I64 count);
  U0 (*invalidate)(CDrv *drive);
  U8 *raw=MAlloc(3*BLK_SIZE),
     *read=MAlloc(3*BLK_SIZE+2),*expected=MAlloc(3*BLK_SIZE);
  I64 i,j,level,mask,n,blk=b->max_blk-2,tail,at,offset,swaps,required,inner_end,outer_end;
  Bool ok;
  add=&DskCacheAdd;
  invalidate=&DskCacheInvalidate2;
  for (i=0;i<3*BLK_SIZE;i++)
    raw[i]=buf[i&1023]^(i>>6);
  at=Clus2Blk(outer,b->file_dsk->de.clus)+blk;
  a->flags&=~BDF_READ_CACHE;
  ok=BlkWrite(inner,raw,blk,3);
  for (level=0;level<3 && ok;level++) {
    if (!level) {
      cache=inner;
      offset=blk;
    } else if (level==1) {
      cache=outer;
      offset=at;
    } else {
      cache=base;
      offset=Clus2Blk(base,a->file_dsk->de.clus)+at;
    }
    cache->bd->flags|=BDF_READ_CACHE;
    for (mask=0;mask<8;mask++) {
      (*invalidate)(cache);
      MemCpy(expected,raw,3*BLK_SIZE);
      for (i=0;i<3;i++)
        if (Bt(&mask,i)) {
          for (j=0;j<BLK_SIZE;j++)
            out[j]=~raw[i*BLK_SIZE+j];
          (*add)(cache,out,offset+i,1);
          // A hit in the middle alone is overwritten by a single full read.
          if (mask!=2)
            MemCpy(expected+i*BLK_SIZE,out,BLK_SIZE);
        }
      tail=0;
      if (mask&4) tail=1+((mask&2)!=0);
      b->file_dsk->fblk_num=a->file_dsk->fblk_num=0;
      b->last_time=a->last_time=bd->last_time=0;
      MemSet(read,0xAB,3*BLK_SIZE+2);
      PUSHFD
      CLI
      n=Fs->swap_cnter;
      ok=BlkRead(inner,read+1,blk,3);
      swaps=Fs->swap_cnter-n;
      POPFD
      required=4;
      inner_end=blk+3;
      outer_end=at+3;
      if (mask==7) {
        required=level+2;
        if (!level) inner_end=0;
        if (level<2) outer_end=0;
      } else {
        if (!level) inner_end-=tail;
        if (level<2) outer_end-=tail;
      }
      if (ok && swaps==required &&
          !ImageOwners(inner,outer,base) && !MemCmp(expected,read+1,3*BLK_SIZE) &&
          *read==0xAB && read[3*BLK_SIZE+1]==0xAB &&
          b->file_dsk->fblk_num==inner_end && a->file_dsk->fblk_num==outer_end &&
          (b->last_time!=0.0)==(mask!=7 || level>0) &&
          (a->last_time!=0.0)==(mask!=7 || level>1) && (bd->last_time!=0.0)==(mask!=7))
        image_read_edges|=1<<(8*level+mask);
    }
    (*invalidate)(cache);
    cache->bd->flags&=~BDF_READ_CACHE;
  }
  Free(expected);
  Free(read);
  Free(raw);
  return ok;
}

image_read_edges=0;
ImageTransfers(&ImageReadEdges);
"Image read edges %X DONE\n",image_read_edges;
