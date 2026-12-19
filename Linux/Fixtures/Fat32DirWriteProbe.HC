// Protected FAT32DirNew in Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC.
U0 Fat32DirWriteProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CDirEntry de;
  I64 bits=0,flags,error=0;
  if (dv && dv->fs_type==FSt_FAT32 && !FileFind("C:/DirTest.BIN")) {
    bd=dv->bd;
    flags=bd->flags;
    MemSet(&de,0,sizeof(CDirEntry));
    StrCpy(de.name,"DirTest.BIN");
    de.datetime=Str2Date("2/29/24");
    bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
    try {
      DirNew(dv,"/",&de,FALSE);
    } catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    bd->flags=flags;
    if (error=='BlkDev') bits|=1;
    if (!dv->owning_task && !bd->owning_task) bits|=2;
    if (!FileFind("C:/DirTest.BIN") && !(de.attr&RS_ATTR_CONTIGUOUS)) bits|=4;
  }
  "FAT32 directory write %X DONE\n",bits;
}

Fat32DirWriteProbe;
