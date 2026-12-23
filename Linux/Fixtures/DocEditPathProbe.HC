// Terry A. Davis, TempleOS Adam/DolDoc/DocLink.HC and DocEd.HC.
// The test DVD uses a RAM drive for inherited files and writable Home copies.
U0 EPSource()
{
}

Bool EPEdit(U8 *link,U8 *name,U8 *parent)
{
  U8 *file=MStrPrint("B:/Home/%s.TXT",name);
  U8 *source=MStrPrint("%s/%s.TXT",parent,name),*data;
  Bool ok=FALSE;
  if (FileWrite(source,"original",8)) {
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,'x',0,0);
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
    if (Ed(link,EDF_WAS_WRITE|DOF_DONT_WINMGR_SYNC) &&
        FileFind(file,,FUF_JUST_FILES)) {
      data=FileRead(file);
      ok=data && *data=='x' && data[1]==CH_CURSOR && !StrCmp(data+2,"original");
      Free(data);
    }
    data=FileRead(source);
    ok=ok && data && !StrCmp(data,"original");
    Free(data);
  }
  Free(file);
  Free(source);
  return ok;
}

U0 DocEditPathProbe(U8 *parent)
{
  CHashFun *f=HashFind("EPSource",Fs->hash_table,HTT_FUN);
  U8 boot=blkdev.boot_drv_let,*old=f->src_link;
  CDbgInfo *map=f->dbg_info;
  CDrv *dv=Let2Drv('B',FALSE);
  I64 bits=0;
  if (dv && dv->bd->type==BDT_RAM) {
    DirMk("B:/Home");
    DirMk("B:/Doc");
    DirMk("B:/Doc/Source");
    try {
      blkdev.boot_drv_let='B';
      if (EPEdit("FL:B:/Home/Direct.TXT,1","Direct",parent)) bits|=1;
      f->dbg_info=NULL;
      f->src_link="FL:B:/Home/ByName.TXT,1";
      if (EPEdit("MN:EPSource","ByName",parent)) bits|=2;
      f->src_link="FL:B:/Home/ByAddr.TXT,1";
      if (EPEdit("AD:&EPSource","ByAddr",parent)) bits|=4;
    } catch {
      Fs->catch_except=TRUE;
    }
    blkdev.boot_drv_let=boot;
    f->src_link=old;
    f->dbg_info=map;
  }
  "Edit paths %X DONE\n",bits;
}
DocEditPathProbe("B:/Doc/Source");
