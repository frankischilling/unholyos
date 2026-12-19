// Function records in Terry A. Davis's Adam/ABlkDev/DskChk.HC.
Bool DskChkDecl(U8 *name,I64 addr,I64 cnt,Bool pub,I64 line)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *src=MStrPrint("/Adam/ABlkDev/DskChk.HC.Z,%d",line),
     *plain=MStrPrint("/Adam/ABlkDev/DskChk.HC,%d",line);
  Bool ok=f && f->exe_addr==addr && f->arg_cnt==cnt && !f->import_name &&
        !!(f->type&HTF_PUBLIC)==pub && f->flags==1<<Ff_RET1 &&
        f->idx && !StrCmp(f->idx,"Info;File/Cmd Line (Typically);Cmd Line (Typically)") &&
        f->src_link && (StrMatch(src,f->src_link) || StrMatch(plain,f->src_link));
  Free(plain);
  Free(src);
  return ok;
}

I64 DskChkBadDrive(I64 which)
{
  Bool fix=FALSE,confirm=TRUE;
  I64 tag=0;
  try {
    switch (which) {
      case 0: RedSeaChkDsk('?',&fix,&confirm); break;
      case 1: FAT32ChkDsk('?',&fix,&confirm); break;
      case 2: DskChk('?'); break;
      case 3: RedSeaDrvView('?'); break;
      case 4: FAT32DrvView('?'); break;
      case 5: DrvView('?'); break;
      case 6: DskView('?'); break;
      case 7: RedSeaUnusedDrvSpace('?'); break;
      case 8: FAT32UnusedDrvSpace('?'); break;
      case 9: DrvUnused('?'); break;
    }
  } catch {
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return tag;
}

U0 DskChkDeclProbe()
{
  I64 bits=0,ex=0,i;
  Bool fix=FALSE,confirm=TRUE;
  if (DskChkDecl("ChkDskConfirm",&ChkDskConfirm,2,FALSE,2)) bits|=1<<0;
  if (DskChkDecl("RedSeaChkDskLst",&RedSeaChkDskLst,6,FALSE,13)) bits|=1<<1;
  if (DskChkDecl("RedSeaChkDsk",&RedSeaChkDsk,3,FALSE,47)) bits|=1<<2;
  if (DskChkDecl("FAT32ChkDskLst",&FAT32ChkDskLst,6,FALSE,106)) bits|=1<<3;
  if (DskChkDecl("FAT32ChkDsk",&FAT32ChkDsk,3,FALSE,152)) bits|=1<<4;
  if (DskChkDecl("DskChk",&DskChk,3,TRUE,207)) bits|=1<<5;
  if (DskChkDecl("RedSeaDrvView",&RedSeaDrvView,1,FALSE,232)) bits|=1<<6;
  if (DskChkDecl("FAT32DrvView",&FAT32DrvView,1,FALSE,274)) bits|=1<<7;
  if (DskChkDecl("DrvView",&DrvView,1,TRUE,316)) bits|=1<<8;
  if (DskChkDecl("DskView",&DskView,1,TRUE,333)) bits|=1<<9;
  if (DskChkDecl("RedSeaUnusedDrvSpace",&RedSeaUnusedDrvSpace,1,FALSE,388)) bits|=1<<10;
  if (DskChkDecl("FAT32UnusedDrvSpace",&FAT32UnusedDrvSpace,1,FALSE,406)) bits|=1<<11;
  if (DskChkDecl("DrvUnused",&DrvUnused,1,TRUE,424)) bits|=1<<12;
  if (!ChkDskConfirm(&fix,&confirm) && !fix && confirm) bits|=1<<13;
  fix=TRUE;
  confirm=FALSE;
  if (ChkDskConfirm(&fix,&confirm) && fix && !confirm) bits|=1<<14;
  for (i=0;i<10;i++)
    if (DskChkBadDrive(i)=='Drv') ex|=1<<i;
  DocClear(,TRUE);
  "Disk declarations %X %X DONE\n",bits,ex;
}

DskChkDeclProbe;
