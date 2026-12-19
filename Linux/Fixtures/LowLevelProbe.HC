// Terry A. Davis's Kernel/KernelC.HH and Kernel/BlkDev/DskBlkDev.HC.
Bool LLDecl(U8 *name,I64 addr,I64 cnt,Bool pub,U8 *file,I64 line,
        U8 *idx="File/Low Level")
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *src=MStrPrint("/%s.HC.Z,%d",file,line);
  I64 flags=0;
  if (cnt) flags=1<<Ff_RET1;
  Bool ok=f && f->exe_addr==addr && f->arg_cnt==cnt && !f->import_name &&
        !!(f->type&HTF_PUBLIC)==pub && f->flags==flags &&
        f->idx && !StrCmp(f->idx,idx) &&
        f->src_link && StrMatch(src,f->src_link);
  Free(src);
  return ok;
}

Bool LLRaw(U8 *name,I64 addr)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return e && e->type&HTF_IMM && e->val==addr &&
        !HashFind(name,Fs->hash_table,HTT_FUN);
}

U0 LowLevelProbe()
{
  I64 bits=0,raw=0;
  if (LLDecl("BlkDevChk",&BlkDevChk,2,TRUE,"DskBlkDev",168)) bits|=1<<0;
  if (LLDecl("BlkDevDel",&BlkDevDel,1,TRUE,"DskBlkDev",159)) bits|=1<<1;
  if (LLDecl("BlkDevLock",&BlkDevLock,1,TRUE,"DskBlkDev",1)) bits|=1<<2;
  if (LLDecl("BlkDevNextFreeSlot",&BlkDevNextFreeSlot,2,TRUE,"DskBlkDev",125)) bits|=1<<3;
  if (LLDecl("BlkDevUnlock",&BlkDevUnlock,2,TRUE,"DskBlkDev",15)) bits|=1<<4;
  if (LLDecl("BlkDevsRelease",&BlkDevsRelease,0,TRUE,"DskBlkDev",114)) bits|=1<<5;
  if (LLDecl("BlkRead",&BlkRead,4,TRUE,"DskBlk",31)) bits|=1<<6;
  if (LLDecl("BlkWrite",&BlkWrite,4,TRUE,"DskBlk",71)) bits|=1<<7;
  if (LLDecl("BlkWriteZero",&BlkWriteZero,3,TRUE,"DskBlk",2)) bits|=1<<8;
  if (LLDecl("Clus2Blk",&Clus2Blk,2,TRUE,"DskClus",31)) bits|=1<<9;
  if (LLDecl("ClusAlloc",&ClusAlloc,4,TRUE,"DskClus",128)) bits|=1<<10;
  if (LLDecl("ClusBlkRead",&ClusBlkRead,4,TRUE,"DskClus",44)) bits|=1<<11;
  if (LLDecl("ClusBlkWrite",&ClusBlkWrite,4,TRUE,"DskClus",86)) bits|=1<<12;
  if (LLDecl("ClusNumNext",&ClusNumNext,3,TRUE,"DskClus",1)) bits|=1<<13;
  if (LLDecl("ClusRead",&ClusRead,4,TRUE,"DskClus",81)) bits|=1<<14;
  if (LLDecl("ClusWrite",&ClusWrite,4,TRUE,"DskClus",123)) bits|=1<<15;
  if (LLDecl("CopySingle",&CopySingle,2,FALSE,"DskCopy",23)) bits|=1<<16;
  if (LLDecl("Drv2Let",&Drv2Let,1,TRUE,"DskDrv",153)) bits|=1<<17;
  if (LLDecl("DrvChk",&DrvChk,2,TRUE,"DskDrv",142)) bits|=1<<18;
  if (LLDecl("DrvDel",&DrvDel,1,TRUE,"DskDrv",69)) bits|=1<<19;
  if (LLDecl("DrvLock",&DrvLock,1,TRUE,"DskDrv",1)) bits|=1<<20;
  if (LLDecl("DrvMakeFreeSlot",&DrvMakeFreeSlot,1,TRUE,"DskDrv",38)) bits|=1<<21;
  if (LLDecl("DrvModelNum",&DrvModelNum,1,TRUE,"DskDrv",303)) bits|=1<<22;
  if (LLDecl("DrvNextFreeLet",&DrvNextFreeLet,1,TRUE,"DskDrv",51)) bits|=1<<23;
  if (LLDecl("DrvSerialNum",&DrvSerialNum,1,TRUE,"DskDrv",288)) bits|=1<<24;
  if (LLDecl("DrvTextAttrGet",&DrvTextAttrGet,1,TRUE,"DskDrv",321)) bits|=1<<25;
  if (LLDecl("DrvUnlock",&DrvUnlock,2,TRUE,"DskDrv",14)) bits|=1<<26;
  if (LLDecl("DrvsRelease",&DrvsRelease,0,TRUE,"DskDrv",27)) bits|=1<<27;
  if (LLDecl("FAT32FreeClus",&FAT32FreeClus,2,FALSE,"FileSysFAT",399)) bits|=1<<28;
  if (LLDecl("Let2BlkDev",&Let2BlkDev,2,TRUE,"DskBlkDev",180)) bits|=1<<29;
  if (LLDecl("Let2BlkDevType",&Let2BlkDevType,1,TRUE,"DskDrv",172)) bits|=1<<30;
  if (LLDecl("Let2Drv",&Let2Drv,2,TRUE,"DskDrv",188)) bits|=1<<31;
  if (LLDecl("Let2Let",&Let2Let,1,TRUE,"DskDrv",161)) bits|=1<<32;
  if (LLDecl("Name2DirClus",&Name2DirClus,2,FALSE,"DskStrB",10)) bits|=1<<33;
  if (LLDecl("Name2ParentDirClus",&Name2ParentDirClus,2,FALSE,"DskStrB",50)) bits|=1<<34;
  if (LLDecl("RedSeaFreeClus",&RedSeaFreeClus,3,FALSE,"FileSysRedSea",248)) bits|=1<<35;
  if (LLDecl("DrvEnable",&DrvEnable,2,TRUE,"DskAddDev",170,"Install")) bits|=1<<36;
  if (LLDecl("BlkDevAdd",&BlkDevAdd,4,FALSE,"DskAddDev",27,"File/System")) bits|=1<<37;
  if (LLRaw("FAT32DirNew",&FAT32DirNew)) raw|=1<<0;
  if (LLRaw("RedSeaDirNew",&RedSeaDirNew)) raw|=1<<1;
  if (LLRaw("RedSeaAllocClus",&RedSeaAllocClus)) raw|=1<<2;
  if (LLRaw("FAT32AllocClus",&FAT32AllocClus)) raw|=1<<3;
  if (LLRaw("FAT32AllocContiguousClus",&FAT32AllocContiguousClus)) raw|=1<<4;
  if (LLRaw("DrvFATBlkAlloc",&DrvFATBlkAlloc)) raw|=1<<5;
  if (LLRaw("DrvFATBlkSet",&DrvFATBlkSet)) raw|=1<<6;
  if (LLRaw("DrvFATBlkClean",&DrvFATBlkClean)) raw|=1<<7;
  if (LLRaw("DrvBlkDevDel",&DrvBlkDevDel)) raw|=1<<8;
  if (LLRaw("BlkDevInit",&BlkDevInit)) raw|=1<<9;
  if (LLRaw("RedSeaFmt",&RedSeaFmt)) raw|=1<<10;
  "Low level %X %X DONE\n",bits,raw;
}

LowLevelProbe;
