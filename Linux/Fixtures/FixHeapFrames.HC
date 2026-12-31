// Trace FixSet in Terry A. Davis's Kernel/EdLite.HC.
CTask *fh_owner;
I64 fh_n,fh_lock,fh_pc[8][5],fh_size[8];
U8 *fh_ptr[8];

U0 FhAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==fh_owner && fh_n<8) {
    j=fh_n++;
    bp=*bp;
    fh_size[j]=bp[2];
    fh_ptr[j]=p;
    if (Bt(&sys_semas[SEMA_FIX],0)) Bts(&fh_lock,j);
    for (i=0;i<5;i++) fh_pc[j][i]=Caller(i+1);
  }
}

U0 FhFree(U8 *p)
{
  I64 i,j;
  if (Fs==fh_owner && fh_n<8) {
    j=fh_n++;
    fh_size[j]=-1;
    fh_ptr[j]=p;
    if (Bt(&sys_semas[SEMA_FIX],0)) Bts(&fh_lock,j);
    for (i=0;i<5;i++) fh_pc[j][i]=Caller(i+1);
  }
}

Bool FhSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(fh_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

I64 FixHeapFrames()
{
  U8 *old_a=ext[EXT_HEAPLOG_MALLOC],*old_f=ext[EXT_HEAPLOG_FREE];
  U8 *saved,*prior,*link,*want="FL:T:/Fix File.HC,42";
  I64 bits=0,sp;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  prior=AStrNew("FL:T:/Prior.HC,3");
  while (LBts(&sys_semas[SEMA_FIX],0)) Yield;
  saved=dbg.fix_file_line;
  dbg.fix_file_line=prior;
  LBtr(&sys_semas[SEMA_FIX],0);
  fh_owner=Fs;
  fh_n=fh_lock=0;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&FhAlloc;
    ext[EXT_HEAPLOG_FREE]=&FhFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    FixSet("T:/Fix File.HC",42);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=old_a;
  ext[EXT_HEAPLOG_FREE]=old_f;
  if (GetRSP==sp && fh_n==5 && fh_lock==0x18 &&
      !Bt(&sys_semas[SEMA_FIX],0)) bits|=1;
  while (LBts(&sys_semas[SEMA_FIX],0)) Yield;
  link=dbg.fix_file_line;
  dbg.fix_file_line=saved;
  LBtr(&sys_semas[SEMA_FIX],0);
  if (fh_size[0]==144 && FhSite(0,0,"MAlloc") && FhSite(0,1,"StrPrintJoin") &&
      FhSite(0,2,"MStrPrint") && FhSite(0,3,"FixSet")) bits|=2;
  if (fh_size[1]==StrLen(want)+1 && FhSite(1,1,"StrNew") &&
      FhSite(1,2,"MStrPrint") && FhSite(1,3,"FixSet")) bits|=4;
  if (fh_size[2]==-1 && fh_ptr[2]==fh_ptr[0] && FhSite(2,0,"Free") &&
      FhSite(2,1,"MStrPrint") && FhSite(2,2,"FixSet")) bits|=8;
  if (fh_size[3]==-1 && fh_ptr[3]==prior && FhSite(3,0,"Free") &&
      FhSite(3,1,"FixSet")) bits|=16;
  if (fh_size[4]==StrLen(want)+1 && fh_ptr[4]==link && FhSite(4,1,"StrNew") &&
      FhSite(4,2,"AStrNew") && FhSite(4,3,"FixSet")) bits|=32;
  if (bits==63 && link!=fh_ptr[1] && MHeapCtrl(link)==adam_task->data_heap &&
      MHeapCtrl(fh_ptr[1])==Fs->data_heap && !StrCmp(link,want) &&
      !StrCmp(fh_ptr[1],want)) {
    bits|=64;
    Free(fh_ptr[1]);
    Free(link);
  }
  return bits;
}

"Fix heap frames %X DONE\n",FixHeapFrames;
