// Bitmap and queue state in Terry A. Davis's Kernel/BlkDev/FileSysRedSea.HC.
class CBitmapRun {
  CBitmapRun *next,*last;
  I64 start,size;
};

Bool BitmapCacheHit(CDrv *dv,I64 blk)
{
  U8 buf[512],*p=buf;
  I64 n=1,c=blk;
  U0 (*fetch)(CDrv *drive,U8 **ptr,I64 *block,I64 *count);
  fetch=&RCache;
  (*fetch)(dv,&p,&c,&n);
  return !n && !MemCmp(buf,dv->bd->RAM_dsk+blk*512,512);
}

I64 BitmapRunProbe(Bool large)
{
  CBlkDev *bd=NULL;
  CDrv *dv;
  CBitmapRun *head,*p;
  U8 letter='B',*saved=DirCur,*base,*disk;
  I64 a,b,c,d,n,res=0;
  U8 buf[512];
  U0 (*build)(CDrv *drive),(*drop)(CDrv *drive);
  U0 (*invalidate)(CDrv *drive);
  U0 (*select)(CDrv *drive,I64 cluster,I64 copy);
  U0 (*release)(CDrv *drive,I64 cluster,I64 count);
  build=&RedSeaFreeLstBuild;
  drop=&RedSeaFreeFreeLst;
  invalidate=&DskCacheInvalidate2;
  select=&DrvFATBlkSet;
  release=&RedSeaFreeClus;
  if (Let2Drv(letter,FALSE)) letter='A';
  if (Let2Drv(letter,FALSE) || !saved) goto done;
  bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  if (large) bd->max_blk=8223;
  else bd->max_blk=255;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1) goto done;
  dv=Let2Drv(letter,FALSE);
  if (!dv || !dv->cur_fat_blk) goto done;
  bd->flags&=~BDF_READ_CACHE;
  head=&dv->next_free;
  a=dv->data_area;
  b=dv->root_clus+1;
  disk=bd->RAM_dsk+dv->fat1*512;
  if (large) n=4123;
  else n=a+63-b;
  (*select)(dv,a,3);
  base=dv->cur_fat_blk;
  base[8]|=2;
  dv->fat_blk_dirty|=1;
  try {
    (*build)(dv);
    p=dv->next_free;
    if (p && p!=head && p->start==b && p->size==a+65-b &&
        p->next==dv->last_free && p->next->start==a+66 &&
        p->next->size==dv->size+dv->drv_offset-a-66) res|=1;
    if (large) {
      if (!dv->fat_blk_dirty && disk[8]&2 &&
          dv->cur_fat_blk_num==(dv->drv_offset+dv->size-a-1)/4096)
        res|=2;
    } else if (dv->fat_blk_dirty && !dv->cur_fat_blk_num && !(disk[8]&2))
      res|=2;
    (*drop)(dv);
    (*select)(dv,a,3);
    base[8]|=1;
    dv->fat_blk_dirty|=1;
    c=ClusAlloc(dv,0,n);
    if ((large && c==a+66 || !large && c==b) && !dv->fat_blk_dirty && disk[8]&2 &&
        disk[8]&1 && dv->cur_fat_blk_num==large) res|=4;
    if (large && disk[511]==255 && disk[512]==255 && disk[523]==31 ||
        !large && disk[7]==127 && disk[1]==255) res|=8;
    (*drop)(dv);
    if (large) (*select)(dv,a+4200,3);
    else (*select)(dv,a+128,3);
    if (large) base[13]|=1;
    else base[16]|=1;
    dv->fat_blk_dirty|=1;
    (*release)(dv,c,n);
    if (!dv->fat_blk_dirty && dv->cur_fat_blk==base &&
        dv->cur_fat_blk_num==large && !disk[7] && !disk[511] &&
        disk[8]==3 && (large && !disk[523] && disk[525]&1 ||
        !large && disk[16]&1)) res|=16;
    p=dv->next_free;
    if (p && p!=head && p->start==b && p->size==a+64-b &&
        !dv->owning_task && !bd->owning_task) res|=32;
    // Equal-size holes at a word boundary and a sector boundary.
    (*drop)(dv);
    (*select)(dv,a,3);
    base[7]=0x40;
    base[8]=2;
    if (large) {
      base[511]=0x40;
      dv->fat_blk_dirty|=1;
      (*select)(dv,a+4096,3);
      base[0]=2;
    } else {
      base[15]=0x40;
      base[16]=2;
    }
    dv->fat_blk_dirty|=1;
    c=ClusAlloc(dv,0,2);
    d=ClusAlloc(dv,0,2);
    if (c==a+63 && disk[7]==0xC0 && disk[8]==3 &&
        (large && d==a+4095 && disk[511]==0xC0 && disk[512]==3 ||
         !large && d==a+127 && disk[15]==0xC0 && disk[16]==3)) res|=64;
    (*release)(dv,c,2);
    (*release)(dv,d,2);
    if (disk[7]==0x40 && disk[8]==2 &&
        (large && disk[511]==0x40 && disk[512]==2 ||
         !large && disk[15]==0x40 && disk[16]==2)) res|=128;
    // A cluster update must leave an unrelated cached block resident.
    bd->flags|=BDF_READ_CACHE;
    (*invalidate)(dv);
    if (BlkRead(dv,buf,a+91,1) && BitmapCacheHit(dv,a+91)) {
      c=ClusAlloc(dv,0,2);
      if (BitmapCacheHit(dv,a+91)) res|=256;
      if (BitmapCacheHit(dv,dv->fat1)) res|=512;
      (*invalidate)(dv);
      BlkRead(dv,buf,a+91,1);
      (*release)(dv,c,2);
      if (BitmapCacheHit(dv,a+91) && BitmapCacheHit(dv,dv->fat1)) res|=1024;
    }
  } catch {
    Fs->catch_except=TRUE;
    dv->fat_blk_dirty=0;
  }
done:
  if (saved) Cd(saved);
  if (bd && bd->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(bd);
  Free(saved);
  return res;
}

"RedSea bitmap %X %X DONE\n",BitmapRunProbe(FALSE),BitmapRunProbe(TRUE);
