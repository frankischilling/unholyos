// Trace CmpBuf and CmpJoin in Terry A. Davis's Compiler/CMain.HC.
// Compare the first allocations by address after disabling the hooks.
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);

CTask *jh_owner;
I64 jh_n,jh_pc[512][5],jh_size[512];
U8 *jh_ptr[512];

U0 JhAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==jh_owner && jh_n<512) {
    j=jh_n++;
    bp=*bp;
    jh_size[j]=bp[2];
    jh_ptr[j]=p;
    for (i=0;i<5;i++) jh_pc[j][i]=Caller(i+1);
  }
}

U0 JhFree(U8 *p)
{
  I64 i,j;
  if (Fs==jh_owner && jh_n<512) {
    j=jh_n++;
    jh_size[j]=-1;
    jh_ptr[j]=p;
    for (i=0;i<5;i++) jh_pc[j][i]=Caller(i+1);
  }
}

Bool JhSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(jh_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

I64 JhOne(Bool fail)
{
  U8 *old_a=ext[EXT_HEAPLOG_MALLOC],*old_f=ext[EXT_HEAPLOG_FREE],*src="";
  CCmpCtrl *cc=Fs->last_cc;
  CExcept *ex=Fs->last_except;
  CAOT *a=NULL;
  I64 i,j,sp,mask=0,bits=0,err=-1,warn=-1;
  Bool old;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  // LexExcept enters the debugger before Adam starts serving jobs.
  // Throw the tag directly to exercise the handler during startup too.
  if (fail) src="#exe {throw('Compiler');}";
  old=Silent(TRUE);
  jh_owner=Fs;
  jh_n=0;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&JhAlloc;
    ext[EXT_HEAPLOG_FREE]=&JhFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    a=CmpBuf(src,,&err,&warn);
  } catch
    Fs->catch_except=TRUE;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=old_a;
  ext[EXT_HEAPLOG_FREE]=old_f;
  Silent(old);
  if (jh_n<12 || jh_n>=512) return 0;
  if (GetRSP==sp && Fs->last_cc==cc && Fs->last_except==ex && !warn &&
      err==fail && ((fail && !a) || (!fail && a==jh_ptr[4]))) bits|=1;
  if (jh_size[0]==sizeof(CCmpCtrl) && JhSite(0,0,"MAlloc") && JhSite(0,1,"CAlloc") &&
      JhSite(0,2,"CmpCtrlNew") && JhSite(0,3,"CmpBuf")) bits|=2;
  if (jh_size[3]==sizeof(CLexHashTableContext) &&
      JhSite(3,1,"CmpJoin") && JhSite(3,2,"CmpBuf")) bits|=4;
  if (jh_size[4]==sizeof(CAOT) && jh_size[5]==sizeof(CAOTCtrl) &&
      jh_size[6]==sizeof(CAOTBinBlk) && JhSite(6,2,"CmpJoin")) bits|=8;
  if (jh_size[8]==1024*sizeof(U8 *) && jh_size[10]==16*sizeof(U8 *) &&
      JhSite(7,2,"HashTableNew") && JhSite(9,3,"CmpJoin")) bits|=16;
  if (jh_size[11]==sizeof(CExcept) && JhSite(11,1,"SysTry") &&
      JhSite(11,2,"CmpJoin") && JhSite(11,3,"CmpBuf")) bits|=32;
  for (j=12;j<jh_n;j++)
    if (jh_size[j]==-1) {
      for (i=0;i<12;i++)
        if (jh_ptr[i]==jh_ptr[j]) Bts(&mask,i);
      if (jh_ptr[j]==jh_ptr[11] && JhSite(j,1,"SysUntry") &&
          JhSite(j,2,"CmpJoin") && JhSite(j,3,"CmpBuf")) bits|=64;
      if (jh_ptr[j]==jh_ptr[6] && JhSite(j,1,"LinkedLstDel") &&
          JhSite(j,2,"CmpJoin") && JhSite(j,3,"CmpBuf")) bits|=128;
    }
  // On error, free the context copy, both AOT records, bin and handler.
  // On success only the returned CAOT remains.
  if ((fail && mask==0x878) || (!fail && mask==0xFEF)) bits|=256;
  Free(a);
  return bits;
}

U0 CmpHeapFrames()
{
  I64 bad=JhOne(TRUE),good=JhOne(FALSE);
  "\nCmp heap frames %X %X DONE\n",bad,good;
}

CmpHeapFrames;
