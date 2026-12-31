// Compare the command loop in Terry A. Davis's Kernel/KTask.HC and
// Compiler/CMain.HC. Look up return addresses after disabling the hooks.
CTask *xh_owner;
I64 xh_n,xh_pc[96][7];
U8 *xh_addr[96];

U0 XhRecord(U8 *p)
{
  I64 i,j;
  if (Fs==xh_owner && xh_n<96) {
    j=xh_n++;
    xh_addr[j]=p;
    for (i=0;i<7;i++) xh_pc[j][i]=Caller(i+2);
  }
}

U0 XhAlloc(U8 *p) { XhRecord(p); }
U0 XhFree(U8 *p) { XhRecord(p); }

Bool XhSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(xh_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

I64 XhOne(Bool second)
{
  U8 *save_a=ext[EXT_HEAPLOG_MALLOC],*save_f=ext[EXT_HEAPLOG_FREE];
  U8 *entry="ExePutS",*title=NULL,*code=NULL,*handler=NULL,*sp;
  I64 j,adds=0,queued=0,noreg res=0,bits=0;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  if (second) entry="ExePutS2";
  xh_owner=Fs;
  xh_n=0;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&XhAlloc;
    ext[EXT_HEAPLOG_FREE]=&XhFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    if (second)
      res=ExePutS2("42;");
    else
      res=ExePutS("42;");
  } catch
    Fs->catch_except=TRUE;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=save_a;
  ext[EXT_HEAPLOG_FREE]=save_f;
  if (GetRSP==sp && res==42 && xh_n<96) bits|=1;
  for (j=0;j<xh_n;j++) {
    if (XhSite(j,0,"MAlloc")) {
      if (XhSite(j,1,"SysTry") && XhSite(j,2,entry)) handler=xh_addr[j];
      if (XhSite(j,1,"StrNew") && XhSite(j,2,"ExeCmdLine") && XhSite(j,3,entry))
        title=xh_addr[j];
      if (XhSite(j,1,"ICAdd") && XhSite(j,2,"LexStmt2Bin") &&
          XhSite(j,3,"ExeCmdLine") && XhSite(j,4,entry))
        adds++;
      if (XhSite(j,1,"OptPass012") && XhSite(j,2,"COCCompile") &&
          XhSite(j,3,"LexStmt2Bin") && XhSite(j,4,"ExeCmdLine") && XhSite(j,5,entry))
        bits|=2;
      if (XhSite(j,1,"COCCompile") && XhSite(j,2,"LexStmt2Bin") &&
          XhSite(j,3,"ExeCmdLine") && XhSite(j,4,entry))
        code=xh_addr[j];
    } else if (XhSite(j,0,"Free")) {
      if (XhSite(j,1,"QueDel") && XhSite(j,2,"COCDel") && XhSite(j,3,"COCCompile") &&
          XhSite(j,4,"LexStmt2Bin") && XhSite(j,5,"ExeCmdLine") && XhSite(j,6,entry))
        queued++;
      if (XhSite(j,1,"ExeCmdLine") && XhSite(j,2,entry)) {
        if (code && xh_addr[j]==code) bits|=4;
        if (title && xh_addr[j]==title) bits|=8;
      }
      if (XhSite(j,1,"SysUntry") && XhSite(j,2,entry) && handler && xh_addr[j]==handler)
        bits|=16;
    }
  }
  if (second && !handler) bits|=16;
  if (adds==2) bits|=32;
  if (queued==3) bits|=64;
  return bits;
}

U0 ExeHeapFrames()
{
  I64 a=XhOne(FALSE),b=XhOne(TRUE);
  "\nCommand heap frames %X %X DONE\n",a,b;
}

ExeHeapFrames;
