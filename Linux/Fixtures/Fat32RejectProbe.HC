// ClusBlkRead in Terry A. Davis's DskClus.HC follows a link only while
// blocks remain. A failed read leaves the caller's size and path intact.
Bool Fat32ShortRead(CDrv *dv,I64 link)
{
  I64 size=777,attr=888,err=0;
  U8 *buf=NULL,*saved=DirCur,sector[BLK_SIZE];
  Bool ok;
  try {
    buf=FileRead("C:/SHORT.BIN",&size,&attr);
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (link==1) {
    BlkRead(dv,sector,dv->data_area+dv->spc,1);
    ok=!err && buf && size==1500 && !buf[size] && !MemCmp(buf+1024,sector,476);
  } else
    ok=err=='Drv' && !buf && size==777 && attr==888 && Fs->cur_dv==dv &&
       !StrCmp(Fs->cur_dir,"/");
  Free(buf);
  Cd(saved);
  Free(saved);
  return ok && !dv->owning_task && !dv->bd->owning_task;
}

Bool Fat32RequiredLink(CDrv *dv)
{
  I64 saved,i;
  U32 *fat=dv->cur_fat_blk;
  if (!fat || dv->cur_fat_blk_num || dv->fat_blk_dirty) return FALSE;
  saved=fat[18];
  for (i=0;i<3;i++) {
    fat[18]=i;
    if (i==2) fat[18]=0x0FFFFFF7;
    if (!Fat32ShortRead(dv,fat[18])) break;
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
  buf=FileRead("C:/LOOP.BIN",&size);
  if (buf && size==1500 && !buf[size] && !MemCmp(buf,buf+1024,476)) res|=1;
  Free(buf);
  // BAD.BIN fits in one cluster. ClusBlkRead never follows its link to 1.
  buf=FileRead("C:/BAD.BIN",&size);
  if (buf && size==100 && !buf[size]) res|=2;
  Free(buf);
  if (Fat32ShortRead(Let2Drv('C'),0x0FFFFFFF)) res|=4;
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
