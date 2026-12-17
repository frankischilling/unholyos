U0 Fat32RejectProbe()
{
  U8 *buf;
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
  flags=bd->flags;
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  f=FOpen("C:/FRAG.BIN","w",2);
  if (!f) res|=8;
  FClose(f);
  try {
    FileWrite("C:/NEW.BIN","x",1);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error=='BlkDev' && !FileFind("C:/NEW.BIN") &&
	!Del("C:/FRAG.BIN") && FileFind("C:/FRAG.BIN") &&
	!DirMk("C:/NEW")) res|=16;
  bd->flags=flags;
  "FAT32 reject probe %02X\n",res;
}

Fat32RejectProbe;
