// Caller checks for Terry A. Davis's Adam/ABlkDev/DskChk.HC.
CTask *df_owner;
I64 df_n,df_pc[1024][6];

U0 DfLog(U8 *)
{
  I64 i,j;
  if (Fs==df_owner && df_n<1024) {
    j=df_n++;
    for (i=0;i<6;i++) df_pc[j][i]=Caller(i+1);
  }
}

Bool DfAt(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (!df_pc[j][i]) return FALSE;
  h=FunSegFind(df_pc[j][i],&off);
  if (!h || off<=0 || !ChkPtr(h->str)) return FALSE;
  return !StrCmp(h->str,name);
}

I64 DfCheck(CDrv *dv,Bool fat)
{
  I64 n=0,i,b=0,sp=GetRSP,c,space,errors;
  CExcept *top=Fs->last_except;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U8 *fun="RedSeaChkDsk",*lst="RedSeaChkDskLst",*rel="RedSeaFreeClus";
  U8 *file="Leaf.BIN",*saved,*now,*read,*buf=CAlloc(700);
  if (fat) {
    fun="FAT32ChkDsk";
    lst="FAT32ChkDskLst";
    rel="FAT32FreeClus";
  }
  buf[699]=42;
  if (!DirMk("Map1") || !Cd("Map1") || !DirMk("Map2") || !Cd("Map2") ||
      !FileWrite(file,buf,700)) goto done;
  saved=DirCur;
  space=DrvUnused;
  c=ClusAlloc(dv,,2,TRUE);
  if (0<c<0x0FFFFFF8) {
    df_n=0;
    df_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=ext[EXT_HEAPLOG_FREE]=&DfLog;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    errors=DskChk(Drv2Let(dv),TRUE,FALSE);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    df_owner=NULL;
    if (errors==2 && DrvUnused==space && !DskChk) b|=1;
    now=DirCur;
    if (!StrCmp(saved,now) && GetRSP==sp && top==Fs->last_except &&
        !dv->owning_task && !dv->bd->owning_task) b|=2;
    Free(now);
    read=FileRead(file,&n);
    if (read && n==700 && !MemCmp(read,buf,n)) b|=4;
    Free(read);
    for (i=0;i<df_n;i++) {
      if (DfAt(i,2,"MStrPrint") && DfAt(i,3,fun) && DfAt(i,4,"DskChk")) b|=8;
      if (DfAt(i,1,"CAlloc") && DfAt(i,2,fun) && DfAt(i,3,"DskChk")) b|=16;
      if (DfAt(i,2,"BlkRead") && DfAt(i,3,fun)) b|=32;
      if (DfAt(i,2,"DirContextNew") && DfAt(i,3,"FilesFind") &&
          DfAt(i,4,fun) && DfAt(i,5,"DskChk")) b|=64;
      if (DfAt(i,1,"DirEntryDel") && DfAt(i,2,lst) && DfAt(i,3,lst) &&
          DfAt(i,4,lst) && DfAt(i,5,fun)) b|=128;
      if (DfAt(i,2,"PrintWarn") && DfAt(i,3,fun)) b|=256;
      if (DfAt(i,1,"SysTry") && DfAt(i,2,rel) && DfAt(i,3,fun)) b|=512;
      if (DfAt(i,2,"BlkWrite") && DfAt(i,3,"DrvFATBlkClean") &&
          DfAt(i,4,rel) && DfAt(i,5,fun)) b|=1024;
      if (fat) {
        if (DfAt(i,2,"ClusNumNext") && DfAt(i,3,lst)) b|=2048;
      } else if (DfAt(i,0,"MAlloc") && DfAt(i,1,fun)) b|=2048;
    }
  }
  Free(saved);
done:
  Free(buf);
  Cd("/");
  return b;
}

U0 DiskFrames()
{
  I64 letter=DrvNextFreeLet('A'),r=0,f=0;
  CDirContext *dirc;
  CBlkDev *bd;
  CDrv *dv;
  U8 *ram;
  U0 (*fmt)(U8,Bool);
  if (!letter || Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return;
  if (!(dirc=DirContextNew(".",,,TRUE))) return;
  bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    if (dv->bd==bd && bd->type==BDT_RAM && dv->fs_type==FSt_REDSEA) {
      r=DfCheck(dv,FALSE);
      fmt=&FAT32Fmt;
      (*fmt)(letter,TRUE);
      if (dv->fs_type==FSt_FAT32) f=DfCheck(dv,TRUE);
    }
  }
  DirContextDel(dirc);
  if (bd->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(bd);
  Free(ram);
  "Disk frames %X %X DONE\n",r,f;
}

DiskFrames;
