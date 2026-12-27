// Keep the same DVD in the tray while its RedSea image is mounted twice.
U0 OpticalImageProbe()
{
  CDrv *source=Let2Drv('T',FALSE),*first,*second;
  CBlkDev *bd=NULL;
  CCacheBlk *(*find)(CDrv *,I64);
  Bool (*validate)(U8 drv_let);
  U0 (*init)(I64);
  U8 *saved=DirCur,*a=NULL,*b=NULL,path[STR_LEN],m=0,n=0;
  I64 asz,bsz,res=0,size=0,flags,root,off,count,last;
  Bool temporary=FALSE;
  find=&DskCacheFind;
  init=&DskCacheInit;
  validate=&RedSeaValidate;
  if (!saved || !source || source->bd->type!=BDT_ATAPI) goto done;
  bd=source->bd;
  flags=bd->flags;
  root=source->root_clus;
  off=source->drv_offset;
  last=bd->max_blk;
  temporary=!blkdev.cache_base || blkdev.cache_size<64*BLK_SIZE;
  if (temporary && blkdev.cache_base) size=MSize(blkdev.cache_base);
  if (temporary) (*init)(0x10000);
  bd->flags|=BDF_READ_CACHE;
  m=MountFile("T:/Embedded.ISO.C");
  if (!m) goto done;
  first=Let2Drv(m,FALSE);
  if (first && first->bd->file_dsk->dv==source &&
      first->bd->lock_fwding==bd && !DrvIsWritable(m)) res|=1;
  n=MountFile("T:/Embedded.ISO.C");
  if (!n || n==m) goto done;
  second=Let2Drv(n,FALSE);
  if (second && second->bd->file_dsk->dv==source && !DrvIsWritable(n)) res|=2;
  StrPrint(path,"%C:/FileBackedRedSeaProbe.HC",m);
  a=FileRead(path,&asz);
  StrPrint(path,"%C:/FileBackedRedSeaProbe.HC",n);
  b=FileRead(path,&bsz);
  if (a && b && asz>0 && asz==bsz && !MemCmp(a,b,asz)) res|=4;
  Free(b);
  b=NULL;
  Cd("T:/Home");
  count=blkdev.read_cnt;
  try {
    DskChg('T');
    if (Fs->cur_dv==source && !StrCmp(Fs->cur_dir,"/")) res|=8;
  } catch
    Fs->catch_except=TRUE;
  if (blkdev.read_cnt>=count+16) res|=64;
  if ((*find)(source,64) && (*find)(source,71) && (*find)(source,75)) res|=128;
  if ((*find)(source,off) && source->root_clus==root &&
      source->drv_offset==off && source->size+off-1==bd->max_blk) res|=256;
  if ((*validate)(m) && (*validate)(n) && (*validate)('T')) res|=512;
  if (DrvLock(source)) {
    source->root_clus=0;
    count=blkdev.read_cnt;
    DskCacheInvalidate(source);
    if (source->root_clus==root && (*find)(source,64) &&
        blkdev.read_cnt>=count+16) res|=1024;
    if (source->owning_task==Fs && bd->owning_task==Fs) res|=2048;
    source->root_clus=root;
    DrvUnlock(source);
  }
  Cd(saved);
  Unmount(m);
  m=0;
  try {
    DskChg('T');
    if ((*validate)(n) && source->root_clus==root) res|=16;
  } catch
    Fs->catch_except=TRUE;
  b=FileRead(path,&bsz);
  if (a && b && asz>0 && asz==bsz && !MemCmp(a,b,asz)) res|=4096;
  if (!source->owning_task && !bd->owning_task && !second->owning_task &&
      second->bd->lock_fwding==bd) res|=8192;
  Unmount(n);
  n=0;
  DskChg('T');
  if (Let2Drv('T',FALSE)==source && (*validate)('T')) res|=32;
  source->root_clus=0;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  DskCacheInvalidate(source);
  if (!source->root_clus && !(*find)(source,64) && !(*find)(source,off)) res|=16384;
  bd->flags&=~BDF_READ_ONLY_OVERRIDE;
  DskCacheInvalidate(source);
  if (source->root_clus==root && source->drv_offset==off &&
      bd->max_blk==last && (*validate)('T')) res|=32768;
  if (DrvEnable('T',FALSE)) res|=65536;
  DskCacheInvalidate(source);
  if (source->fs_type==FSt_REDSEA && (*validate)('T')) res|=131072;
  DrvEnable('T',TRUE);
  bd->flags&=~BDF_READ_CACHE;
  count=blkdev.read_cnt;
  source->root_clus=0;
  DskCacheInvalidate(source);
  if (blkdev.read_cnt>=count+16 && source->root_clus==root &&
      (*find)(source,64)) res|=262144;
  bd->flags|=BDF_READ_CACHE;
  if (DrvEnable('T',FALSE)) res|=524288;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  DskCacheInvalidate(source);
  if (source->fs_type!=FSt_REDSEA && !(*find)(source,64)) res|=1048576;
  bd->flags&=~BDF_READ_ONLY_OVERRIDE;
  DrvEnable('T',TRUE);
  DskChg('T');
  if (source->root_clus==root && source->drv_offset==off &&
      (*find)(source,64) && (*find)(source,off)) res|=2097152;
done:
  if (saved) Cd(saved);
  if (n && Let2Drv(n,FALSE)) Unmount(n);
  if (m && Let2Drv(m,FALSE)) Unmount(m);
  if (temporary) (*init)(size);
  if (bd) bd->flags=flags;
  Free(saved);
  Free(a);
  Free(b);
  "Optical image %X DONE\n",res;
}
OpticalImageProbe;
