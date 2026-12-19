// FClose retries and CFile declarations from Terry A. Davis's
// Kernel/BlkDev/DskCFile.HC and Kernel/KernelC.HH.
Bool FCBinding(U8 *name,I64 addr,I64 argc,U8 *src)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  if (!f || f->exe_addr!=addr || !(f->type&HTF_PUBLIC) || f->arg_cnt!=argc)
    return FALSE;
  return !f->import_name && f->flags==(1<<Ff_RET1) &&
        f->idx && !StrCmp(f->idx,"File/CFile") &&
        f->src_link && StrMatch(src,f->src_link);
}

I64 FCCloseError(CFile *f)
{
  I64 error=0;
  try {
    FClose(f);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 FileCloseProbe()
{
  I64 bits=0,c,letter,error,flags;
  CDrv *dv=Let2Drv('B',FALSE),*orig=Fs->cur_dv;
  CBlkDev *bd;
  CFile *f;
  U8 *name,*dir=StrNew(Fs->cur_dir),*path="B:/Retry.BIN",*buf;
  CDirEntry de;

  if (FCBinding("FSize",&FSize,1,"DskCFile.HC.Z,1")) bits|=1;
  if (FCBinding("FOpen",&FOpen,3,"DskCFile.HC.Z,9")) bits|=2;
  if (FCBinding("FClose",&FClose,1,"DskCFile.HC.Z,73")) bits|=4;
  if (FCBinding("FBlkRead",&FBlkRead,4,"DskCFile.HC.Z,129")) bits|=8;
  if (FCBinding("FBlkWrite",&FBlkWrite,4,"DskCFile.HC.Z,181")) bits|=16;
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    dv=Let2Drv('B');
  }
  bd=dv->bd;
  letter='Z';
  while (letter>'B' && Let2Drv(letter,FALSE))
    letter--;
  if (letter=='B') goto done;
  f=FOpen(path,"w",1);
  if (!f) goto done;
  name=f->de.full_name;
  buf=f->clus_buf;
  f->de.datetime.date=740000;
  f->de.datetime.time=123456;
  c=f->clus=f->de.clus;
  buf[0]=0x67;
  f->flags|=FF_BUF_DIRTY;
  *name=letter;
  error=FCCloseError(f);
  if (error!='Drv') goto done;
  bits|=32;
  *name='B';
  if (!(f->flags&FF_BUF_DIRTY) && bd->RAM_dsk[c*BLK_SIZE]==0x67 &&
        f->clus_buf==buf && f->de.full_name==name) bits|=64;
  f->de.full_name=StrNew("B:/MissingDir/Retry.BIN");
  error=FCCloseError(f);
  if (error!='File') goto done;
  bits|=128;
  if (f->de.datetime.date==740000 && f->de.datetime.time==123456 &&
        f->flags&FF_NEEDS_WRITE && f->clus_buf==buf) bits|=256;
  if (Fs->cur_dv==orig && !StrCmp(Fs->cur_dir,dir) &&
        !dv->owning_task && !bd->owning_task) bits|=512;
  Free(f->de.full_name);
  f->de.full_name=name;
  f->flags|=FF_USE_OLD_DATETIME;
  FClose(f);
  if (FileFind(path,&de,FUF_JUST_FILES)) {
    if (de.datetime.date==740000 && de.datetime.time==123456 &&
          de.size==BLK_SIZE && de.clus==c) bits|=1024;
    Free(de.full_name);
  }
  f=FOpen("B:/NameA.BIN","w");
  if (f) {
    StrCpy(f->de.name,"NameB.BIN");
    FClose(f);
    if (!FileFind("B:/NameA.BIN",&de,FUF_JUST_FILES) &&
          FileFind("B:/NameB.BIN",&de,FUF_JUST_FILES)) {
      if (!de.size && Fs->cur_dv==orig && !StrCmp(Fs->cur_dir,dir))
        bits|=2048;
      Free(de.full_name);
    }
  }
  f=FOpen(path,"w+");
  if (f) {
    flags=bd->flags;
    f->de.datetime.date=0;
    f->de.attr&=~RS_ATTR_CONTIGUOUS;
    bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
    error=FCCloseError(f);
    bd->flags=flags;
    if (error=='BlkDev') {
      bits|=4096;
      if (f->de.datetime.date && f->flags&FF_NEEDS_WRITE &&
            f->de.attr&RS_ATTR_CONTIGUOUS &&
            !dv->owning_task && !bd->owning_task) bits|=8192;
      if (Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/")) bits|=16384;
      Drv(Drv2Let(orig));
      Cd(dir);
      f->flags|=FF_USE_OLD_DATETIME;
      f->de.datetime.date=740001;
      FClose(f);
      if (FileFind(path,&de,FUF_JUST_FILES)) {
        if (de.datetime.date==740001 &&
              de.size==BLK_SIZE && de.clus==c) bits|=32768;
        Free(de.full_name);
      }
    }
  }
done:
  Del(path,,,FALSE);
  Del("B:/NameA.BIN",,,FALSE);
  Del("B:/NameB.BIN",,,FALSE);
  Free(dir);
  "File close %X DONE\n",bits;
}

FileCloseProbe;
