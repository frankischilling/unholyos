// SHORT.BIN needs a second cluster. Change only the clean in-memory FAT.
Bool Fat32RequiredLink(CDrv *dv)
{
  I64 saved,i;
  U8 *buf;
  U32 *fat=dv->cur_fat_blk;
  if (!fat || dv->cur_fat_blk_num || dv->fat_blk_dirty) return FALSE;
  saved=fat[18];
  for (i=0;i<3;i++) {
    fat[18]=i;
    if (i==2) fat[18]=0x0FFFFFF7;
    buf=FileRead("C:/SHORT.BIN");
    if (buf) {
      Free(buf);
      break;
    }
  }
  fat[18]=saved;
  return i==3 && !dv->fat_blk_dirty;
}

U0 Fat32RejectProbe()
{
  U8 *buf,*saved;
  CFile *f;
  CBlkDev *bd;
  I64 res=0,flags,error=0,size;
  if (!Let2Drv('C',FALSE)) {
    "FAT32 invalid geometry rejected\n";
    return;
  }
  if (!(buf=FileRead("C:/LOOP.BIN"))) res|=1;
  Free(buf);
  // BAD.BIN fits in one cluster. ClusBlkRead never follows its link to 1.
  buf=FileRead("C:/BAD.BIN",&size);
  if (buf && size==100 && !buf[size]) res|=2;
  Free(buf);
  if (!(buf=FileRead("C:/SHORT.BIN"))) res|=4;
  Free(buf);
  if (Fat32RequiredLink(Let2Drv('C'))) res|=32;
  bd=Let2Drv('C')->bd;
  saved=DirCur;
  flags=bd->flags;
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  try {
    f=FOpen("C:/FRAG.BIN","w",2);
    if (f) {
      f->flags=0;
      FClose(f);
    }
  } catch {
    if (Fs->except_ch=='BlkDev' && Fs->cur_dv==Let2Drv('C') &&
        !StrCmp(Fs->cur_dir,"/") && FileFind("C:/FRAG.BIN")) res|=8;
    Fs->catch_except=TRUE;
  }
  Cd(saved);
  try {
    FileWrite("C:/NEW.BIN","x",1);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  try {
    Del("C:/FRAG.BIN");
  } catch {
    if (error=='BlkDev' && Fs->except_ch=='BlkDev' && !FileFind("C:/NEW.BIN") &&
        FileFind("C:/FRAG.BIN") && !bd->owning_task) error=1;
    Fs->catch_except=TRUE;
  }
  try {
    DirMk("C:/NEW");
  } catch {
    if (error==1 && Fs->except_ch=='BlkDev' && !bd->owning_task &&
        !FileFind("C:/NEW")) res|=16;
    Fs->catch_except=TRUE;
  }
  Cd(saved);
  Free(saved);
  bd->flags=flags;
  "FAT32 reject probe %02X\n",res;
}

Fat32RejectProbe;
