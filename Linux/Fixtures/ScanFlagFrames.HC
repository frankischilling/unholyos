// Compare the ScanFlags heap calls with Kernel/StrB.HC by Terry A. Davis.
CTask *scan_flag_owner;
I64 scan_flag_case,scan_flag_seen[9],scan_flag_pc[9][2][5];
I64 scan_flag_args[9][2][5];
U8 *scan_flag_buf[9];
Bool scan_flag_active;

U0 ScanFlagAlloc(U8 *p)
{
  I64 i,k=scan_flag_case,*bp=GetRBP;
  if (!scan_flag_active || Fs!=scan_flag_owner || scan_flag_seen[k]) return;
  scan_flag_seen[k]=1;
  scan_flag_buf[k]=p;
  for (i=0;i<5;i++) scan_flag_pc[k][0][i]=Caller(i);
  bp=*bp;
  if (!ChkPtr(bp)) return;
  scan_flag_args[k][0][0]=bp[2];
  scan_flag_args[k][0][1]=bp[3];
  bp=*bp;
  if (!ChkPtr(bp)) return;
  for (i=0;i<3;i++) scan_flag_args[k][0][i+2]=bp[i+2];
}

U0 ScanFlagFree(U8 *p)
{
  I64 i,k=scan_flag_case,*bp=GetRBP;
  if (!scan_flag_active || Fs!=scan_flag_owner || scan_flag_seen[k]!=1 ||
      p!=scan_flag_buf[k]) return;
  scan_flag_seen[k]=3;
  for (i=0;i<5;i++) scan_flag_pc[k][1][i]=Caller(i);
  bp=*bp;
  if (!ChkPtr(bp)) return;
  scan_flag_args[k][1][0]=bp[2];
  bp=*bp;
  if (!ChkPtr(bp)) return;
  for (i=0;i<3;i++) scan_flag_args[k][1][i+2]=bp[i+2];
}

Bool ScanFlagSite(I64 k,I64 row,I64 depth,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(scan_flag_pc[k][row][depth],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool ScanFlagCase(I64 k,U8 *list,U8 *src,I64 initial,I64 tag,I64 expect0,I64 expect1=0)
{
  I64 f[2],error=0,row;
  U8 *sp=GetRSP,*logger,*allocator;
  f[0]=initial;
  f[1]=0;
  scan_flag_case=k;
  try {
    scan_flag_active=TRUE;
    ScanFlags(f,list,src);
    scan_flag_active=FALSE;
  } catch {
    scan_flag_active=FALSE;
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error!=tag || f[0]!=expect0 || f[1]!=expect1 || sp!=GetRSP) return FALSE;
  if (!src) return !scan_flag_seen[k];
  if (scan_flag_seen[k]!=3 || !scan_flag_buf[k] ||
      scan_flag_args[k][0][0]!=StrLen(src)+1 || scan_flag_args[k][0][1] ||
      scan_flag_args[k][1][0]!=scan_flag_buf[k]) return FALSE;
  for (row=0;row<2;row++) {
    logger="ScanFlagAlloc";
    allocator="MAlloc";
    if (row) {
      logger="ScanFlagFree";
      allocator="Free";
    }
    if (!ScanFlagSite(k,row,0,logger) || !ScanFlagSite(k,row,1,allocator) ||
        !ScanFlagSite(k,row,2,"ScanFlags") ||
        !ScanFlagSite(k,row,3,"ScanFlagCase") ||
        !ScanFlagSite(k,row,4,"ScanFlagFrames")) return FALSE;
    if (scan_flag_args[k][row][2]!=f || scan_flag_args[k][row][3]!=list ||
        scan_flag_args[k][row][4]!=src) return FALSE;
  }
  return TRUE;
}

U0 ScanFlagFrames()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*p,*sp=GetRSP;
  U8 list[281],out[STR_LEN],*names="A\0B\0@Alias\0Prefix\0Postfix\0";
  I64 i,bits=0;
  p=list;
  for (i=0;i<70;i++) {
    StrPrint(p,"F%02d",i);
    p+=4;
  }
  *p=0;
  scan_flag_active=FALSE;
  scan_flag_owner=Fs;
  MemSet(scan_flag_seen,0,sizeof(scan_flag_seen));
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&ScanFlagAlloc;
    ext[EXT_HEAPLOG_FREE]=&ScanFlagFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    if (ScanFlagCase(0,names,NULL,2,0,2)) bits|=1;
    if (ScanFlagCase(1,names,"",2,0,2)) bits|=2;
    if (ScanFlagCase(2,names,"+A-B",2,0,1)) bits|=4;
    if (ScanFlagCase(3,names,"+A-",2,0,3)) bits|=8;
    if (ScanFlagCase(4,names,"+A+P",2,'ScanFlag',3)) bits|=16;
    if (ScanFlagCase(5,names,"-B+Missing",2,'ScanFlag',0)) bits|=32;
    if (ScanFlagCase(6,NULL,"+A",2,'ScanFlag',2)) bits|=64;
    if (ScanFlagCase(7,names,"+Alias-A",0,0,2)) bits|=128;
    if (ScanFlagCase(8,list,"+F00+F63+F64+F69-F00",0,0,1<<63,33)) bits|=256;
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  scan_flag_owner=NULL;
  if (StrPrintFlags(out,names,1|1<<2|1<<3)==out &&
      !StrCmp(out,"+A+Prefix+Postfix") && !*StrPrintFlags(out,names,0) &&
      sp==GetRSP) bits|=512;
  "Scan flag frames %X DONE\n",bits;
}

ScanFlagFrames;
