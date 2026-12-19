// Compare Terry A. Davis's Kernel/KernelC.HH with Kernel/BlkDev exports.
Bool DSRaw(U8 *name,I64 addr)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!e || !(e->type&HTF_IMM) || e->val!=addr) return FALSE;
  return !HashFind(name,Fs->hash_table,HTT_FUN);
}

Bool DSDeclared(U8 *name,I64 addr,Bool pub,U8 *arg,U8 *src)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  CMemberLst *m;
  if (!f || f->exe_addr!=addr || f->arg_cnt!=1 || f->import_name)
    return FALSE;
  m=f->member_lst_and_root;
  return m && !StrCmp(m->str,arg) && !!(f->type&HTF_PUBLIC)==pub &&
        f->idx && !StrCmp(f->idx,"File/System") && f->flags==(1<<Ff_RET1) &&
        f->src_link && StrMatch(src,f->src_link);
}

U0 DiskSymbolsProbe()
{
  I64 bits=0;
  if (DSRaw("DskCacheHash",&DskCacheHash)) bits|=1;
  if (DSRaw("DskCacheQueRem",&DskCacheQueRem)) bits|=2;
  if (DSRaw("DskCacheQueIns",&DskCacheQueIns)) bits|=4;
  if (DSRaw("DskCacheFind",&DskCacheFind)) bits|=8;
  if (DSRaw("DskCacheAdd",&DskCacheAdd)) bits|=16;
  if (DSRaw("DskCacheInvalidate2",&DskCacheInvalidate2)) bits|=32;
  if (DSRaw("RCache",&RCache)) bits|=64;
  if (DSRaw("RedSeaFreeFreeLst",&RedSeaFreeFreeLst)) bits|=128;
  if (DSRaw("RedSeaFreeLstBuild",&RedSeaFreeLstBuild)) bits|=256;
  if (DSRaw("FSetClus",&FSetClus)) bits|=512;
  if (DSDeclared("DskCacheInit",&DskCacheInit,FALSE,"size_in_U8s",
        "Kernel/BlkDev/DskCache.HC.Z,1")) bits|=1024;
  if (DSDeclared("DskCacheInvalidate",&DskCacheInvalidate,TRUE,"dv",
        "Kernel/BlkDev/DskDrv.HC.Z,218")) bits|=2048;
  "Disk symbols %X DONE\n",bits;
}

DiskSymbolsProbe;
