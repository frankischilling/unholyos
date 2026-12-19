// File declarations in Terry A. Davis's Kernel/KernelC.HH and directory
// updates in Kernel/BlkDev/DskDirA.HC and FileSysRedSea.HC.
Bool DFBinding(U8 *name,I64 addr,I64 argc,U8 *src,U8 *idx,Bool pub=TRUE)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  if (!f || f->exe_addr!=addr || !!(f->type&HTF_PUBLIC)!=pub ||
        f->arg_cnt!=argc || f->import_name)
    return FALSE;
  return f->flags==(1<<Ff_RET1) && f->idx && !StrCmp(f->idx,idx) &&
        f->src_link && StrMatch(src,f->src_link);
}

I64 DFNewError(CDrv *dv,CDirEntry *de)
{
  I64 error=0;
  try {
    DirNew(dv,"/",de);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 DirWriteProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  CDirEntry de,found;
  I64 bits=0,flags,error=0;
  U8 *idx="File/Internal",*path="B:/DirTest.BIN";
  if (DFBinding("DirContextDel",&DirContextDel,2,"DskDirContext.HC.Z,1",idx)) bits|=1;
  if (DFBinding("DirContextNew",&DirContextNew,4,"DskDirContext.HC.Z,23",idx)) bits|=2;
  if (DFBinding("DirNew",&DirNew,4,"DskDirA.HC.Z,1",idx)) bits|=4;
  if (DFBinding("FileAttr",&FileAttr,2,"DskStrA.HC.Z,238",idx,FALSE)) bits|=8;
  idx="File/Program Routines";
  if (DFBinding("DirEntryDel",&DirEntryDel,1,"DskDirA.HC.Z,14",idx)) bits|=16;
  if (DFBinding("DirEntryDel2",&DirEntryDel2,1,"DskDirA.HC.Z,23",idx)) bits|=32;
  if (DFBinding("DirTreeDel",&DirTreeDel,1,"DskDirA.HC.Z,33",idx)) bits|=64;
  if (DFBinding("DirTreeDel2",&DirTreeDel2,1,"DskDirA.HC.Z,46",idx)) bits|=128;
  if (DFBinding("FileFind",&FileFind,3,"DskFind.HC.Z,54",idx)) bits|=256;
  if (DFBinding("FileRead",&FileRead,3,"DskFile.HC.Z,1",idx)) bits|=512;
  if (DFBinding("FileWrite",&FileWrite,5,"DskFile.HC.Z,79",idx)) bits|=1024;
  idx="File/Program Routines;File/FileNames";
  if (DFBinding("FilesFind",&FilesFind,2,"DskFind.HC.Z,27",idx)) bits|=2048;

  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    dv=Let2Drv('B');
  }
  bd=dv->bd;
  flags=bd->flags;
  MemSet(&de,0,sizeof(CDirEntry));
  StrCpy(de.name,"DirTest.BIN");
  de.datetime.date=740000;
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  if (DFNewError(dv,&de)=='BlkDev' && de.attr&RS_ATTR_CONTIGUOUS &&
        !dv->owning_task && !bd->owning_task) bits|=4096;
  if (DrvLock(dv)) {
    if (DFNewError(dv,&de)=='BlkDev' &&
          dv->owning_task==Fs && bd->owning_task==Fs) bits|=8192;
    DrvUnlock(dv);
  }
  if (!FileFind(path,&found,FUF_JUST_FILES)) bits|=16384;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  if (!DirNew(dv,"/",&de) && FileFind(path,&found,FUF_JUST_FILES)) {
    if (found.datetime.date==740000 && !found.size &&
          found.attr&RS_ATTR_CONTIGUOUS) bits|=32768;
    Free(found.full_name);
  }
  bd->flags&=~BDF_READ_ONLY_OVERRIDE;
  try {
    Touch(path,"+H");
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
  if (error=='BlkDev' && !dv->owning_task && !bd->owning_task &&
        FileFind(path,&found,FUF_JUST_FILES)) {
    if (found.datetime.date==740000 && !(found.attr&RS_ATTR_HIDDEN)) bits|=65536;
    Free(found.full_name);
  }
  Del(path,,,FALSE);
  "Directory write %X DONE\n",bits;
}

DirWriteProbe;
