// Terry A. Davis's Adam/AutoComplete/ACInit.HC.
// Observe the guest's allocations and releases on the caller's stack.
CTask *acf_task;
CTask *acf_owner[512];
I64 acf_n,acf_req[512],acf_pc[512][9];
U8 *acf_p[512];

U0 AcfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==acf_task && acf_n<512) {
    j=acf_n++;
    acf_p[j]=p;
    bp=*bp;
    if (ChkPtr(bp+3)) {
      acf_req[j]=bp[2];
      acf_owner[j]=bp[3];
    } else {
      acf_req[j]=0;
      acf_owner[j]=NULL;
    }
    for (i=0;i<9;i++) acf_pc[j][i]=Caller(i);
  }
}

U0 AcfFree(U8 *p)
{
  I64 i,j;
  if (Fs==acf_task && acf_n<512) {
    j=acf_n++;
    acf_p[j]=p;
    acf_req[j]=-1;
    for (i=0;i<9;i++) acf_pc[j][i]=Caller(i);
  }
}

U8 *AcfName(I64 j,I64 i)
{
  I64 off;
  CHash *h=FunSegFind(acf_pc[j][i],&off);
  if (h && h->str && off>0) return h->str;
  return "?";
}

Bool AcfSite(I64 j,I64 depth,U8 *name)
{
  return j>=0 && j<acf_n && !StrCmp(AcfName(j,depth),name);
}

Bool AcfWord(I64 j,I64 mode,U8 *name,I64 hits)
{
  I64 i;
  CHashAC *w=HashFind(name,ac.hash_table,HTT_WORD);
  if (j<0 || j+1>=acf_n || !w || w->hits!=hits || w->use_cnt!=hits+1 ||
      acf_p[j]!=w || acf_p[j+1]!=w->str || acf_req[j]!=sizeof(CHashAC) ||
      acf_req[j+1]!=StrLen(name)+1 || !AcfSite(j,2,"CAlloc") ||
      !AcfSite(j,3,"ACAlloc") || !AcfSite(j+1,2,"StrNew") ||
      !AcfSite(j+1,3,"AStrNew"))
    return FALSE;
  for (i=j;i<=j+1;i++)
    if (acf_owner[i]!=adam_task || !AcfSite(i,1,"MAlloc") ||
        !AcfSite(i,4,"ACHashAdd") ||
        (mode && !AcfSite(i,5,"ACSingleFileAdd")) ||
        (mode==2 && !AcfSite(i,6,"ACMainFileLstTraverse")) ||
        !AcfSite(i,5+mode,"AcfRun"))
      return FALSE;
  return TRUE;
}

Bool AcfRun(I64 mode)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],buf[48];
  I64 i,j,sp=GetRSP;
  Bool ok=FALSE;
  CHashAC *a=NULL,*b=NULL;
  CDrv *dv=Fs->cur_dv;
  StrCpy(buf,"A!b..ab...one two ab");
  buf[1]=CH_CURSOR;
  ac.hash_table=HashTableNew(16,adam_task);
  ac.num_words=0;
  acf_task=Fs;
  acf_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&AcfAlloc;
    ext[EXT_HEAPLOG_FREE]=&AcfFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (mode) {
      case 0:
        a=ACHashAdd("Ab");
        b=ACHashAdd("Ab");
        ACHashAdd("ab");
        break;
      case 1: ACSingleFileAdd(buf);break;
      case 2: ACMainFileLstTraverse("/*.TXT");break;
      case 3: ACMainFileLstTraverse("/*.HC*");break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  acf_task=NULL;
  if (GetRSP==sp && acf_n>0 && acf_n<512 && Fs->cur_dv==dv &&
      !dv->owning_task && !dv->bd->owning_task) {
    if (!mode)
      ok=acf_n==4 && ac.num_words==2 && a==b && a==acf_p[0] &&
         AcfWord(0,0,"Ab",2) && AcfWord(2,0,"ab",1);
    else if (mode==3)
      ok=!ac.num_words && Fs->except_ch=='Compress' && Fs->catch_except &&
         AcfSite(0,2,"SysTry") && AcfSite(0,3,"ACMainFileLstTraverse");
    else if (mode==1 || acf_n>=12) {
      if (mode==1) j=0;
      else j=acf_n-12;
      ok=ac.num_words==4 && AcfWord(j,mode,"Ab",1) &&
         AcfWord(j+2,mode,"ab",2) && AcfWord(j+4,mode,"one",1) &&
         AcfWord(j+6,mode,"two",1);
      if (mode==1)
        ok=ok && acf_n==8 && !StrCmp(buf,"Ab") && !StrCmp(buf+5,"ab");
      else {
        ok=ok && acf_req[0]==sizeof(CExcept) && AcfSite(0,2,"SysTry") &&
           AcfSite(0,3,"ACMainFileLstTraverse") && AcfSite(0,4,"AcfRun") &&
           AcfSite(j+8,2,"ACMainFileLstTraverse") &&
           AcfSite(j+9,2,"SysUntry") && acf_p[j+9]==acf_p[0];
        for (i=j+8;i<acf_n;i++)
          if (!AcfSite(i,1,"Free") || acf_req[i]!=-1) ok=FALSE;
        for (i=j+10;i<acf_n;i++)
          if (!AcfSite(i,2,"DirEntryDel") || !AcfSite(i,3,"DirTreeDel") ||
              !AcfSite(i,4,"ACMainFileLstTraverse")) ok=FALSE;
      }
    }
  }
  HashTableDel(ac.hash_table);
  ac.hash_table=NULL;
  return ok;
}

U0 ACWordFrames()
{
  CAutoCompleteGlbls saved;
  Bool on=AutoComplete(OFF);
  I64 i,bits=0,letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *dir=DirCur,*disk=CAlloc(256*BLK_SIZE),buf[BLK_SIZE];
  CArcCompress *arc=buf;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  write=&RedSeaFileWrite;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  bd->max_blk=255;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) && Fs->cur_dv->bd==bd) {
    StrCpy(buf,"A!b..ab...one two ab");
    buf[1]=CH_CURSOR;
    FileWrite("Words.TXT",buf,StrLen(buf));
    MemSet(buf,0,sizeof(buf));
    arc->compressed_size=sizeof(CArcCompress);
    arc->compression_type=255;
    (*write)(Fs->cur_dv,Fs->cur_dir,"Bad.HC.Z",buf,sizeof(CArcCompress),Now,
             RS_ATTR_COMPRESSED);
    for (i=0;i<4;i++)
      if (AcfRun(i)) Bts(&bits,i);
    Cd(dir);
  }
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  BlkDevDel(bd);
  Free(disk);
  Free(dir);
  AutoComplete(on);
  "AC word frames %X DONE\n",bits;
}

ACWordFrames;
