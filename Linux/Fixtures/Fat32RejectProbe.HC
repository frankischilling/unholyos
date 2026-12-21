U0 Fat32RejectProbe()
{
  U8 *buf,*saved;
  CFile *f;
  CBlkDev *bd;
  I64 res=0,flags,error=0;
  if (!Let2Drv('C',FALSE)) {
    "FAT32 invalid geometry rejected\n";
    return;
  }
  if (!(buf=FileRead("C:/LOOP.BIN"))) res|=1;
  Free(buf);
  if (!(buf=FileRead("C:/BAD.BIN"))) res|=2;
  Free(buf);
  if (!(buf=FileRead("C:/SHORT.BIN"))) res|=4;
  Free(buf);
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
