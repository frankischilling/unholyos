// The RAM disk test follows Terry A. Davis's Adam/Gr/ScrnCast.HC and
// Adam/Gr/GrDC.HC through the public file, heap and compression calls.
CTask *sv_owner;
I64 sv_n,sv_get,sv_checked,sv_len[2048],sv_site[2048][9];

U0 SvAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==sv_owner && sv_n<2048) {
    j=sv_n++;
    bp=*bp;
    sv_len[j]=bp[2];
    sv_site[j][0]=p;
    for (i=1;i<9;i++) sv_site[j][i]=Caller(i);
  }
}

U0 SvFree(U8 *p)
{
  I64 i,j;
  if (Fs==sv_owner && sv_n<2048) {
    j=sv_n++;
    sv_len[j]=-1;
    sv_site[j][0]=p;
    for (i=1;i<9;i++) sv_site[j][i]=Caller(i);
  }
}

// Resolve repeated return addresses once after both hooks are off.
I64 sv_pc[1024];
U8 *sv_name[1024];

U8 *SvName(I64 j,I64 i)
{
  I64 pc=sv_site[j][i],slot=(pc^(pc>>10))&1023,off;
  CHash *h;
  if (!pc) return "";
  if (sv_pc[slot]!=pc) {
    h=FunSegFind(pc,&off);
    sv_pc[slot]=pc;
    if (h && h->str && off>0 && ChkPtr(h->str))
      sv_name[slot]=h->str;
    else
      sv_name[slot]="";
  }
  return sv_name[slot];
}

// Directory lookups depend on the other files on the RAM disk.
// Keep the first two levels, plus the nested image and name helpers.
I64 SvNext()
{
  I64 j,k;
  Bool keep;
  U8 *name;
  while (sv_get<sv_n) {
    j=sv_get++;
    keep=FALSE;
    for (k=2;k<9;k++) {
      name=SvName(j,k);
      if (!StrCmp(name,"SvProbe")) {
        if (k<=4 || keep || !StrCmp(SvName(j,k-2),"MStrPrint")) return j;
        break;
      }
      if (!StrCmp(name,"DCNew") || !StrCmp(name,"DCLoad") ||
          !StrCmp(name,"DCSave")) keep=TRUE;
    }
  }
  return -1;
}

// Positive sizes are allocations. -1 and -2 mean Free(p) and Free(NULL).
Bool SvMatch(U8 *path,...)
{
  I64 i,j,k,n;
  U8 *p,*name;
  for (i=0;i<argc;i++) {
    j=SvNext;
    if (j<0 || (!sv_site[j][0])!=(argv[i]==-2)) return FALSE;
    if (argv[i]<0) {
      if (sv_len[j]!=-1 || StrCmp(SvName(j,1),"Free")) return FALSE;
    } else if (sv_len[j]!=argv[i] || StrCmp(SvName(j,1),"MAlloc")) return FALSE;
    k=2;
    p=path;
    while (*p) {
      if (k>=8) return FALSE;
      name=SvName(j,k++);
      n=StrLen(name);
      if (!n || StrNCmp(name,p,n)) return FALSE;
      p+=n;
      if (*p && *p++!=' ') return FALSE;
    }
    if (StrCmp(SvName(j,k),"SvProbe")) return FALSE;
    sv_checked++;
  }
  return TRUE;
}

Bool SvFrames()
{
  if (!SvMatch("SysTry",sizeof(CExcept))) return FALSE;
  if (!SvMatch("SndShift",-1)) return FALSE;
  if (!SvMatch("ExtDft AUWrite",10)) return FALSE;
  if (!SvMatch("AUWrite",9)) return FALSE;
  if (!SvMatch("FileWrite AUWrite",-2,-1)) return FALSE;
  if (!SvMatch("AUWrite",-1,-1)) return FALSE;
  if (!SvMatch("ExtDft GRWrite",15)) return FALSE;
  if (!SvMatch("CAlloc ArcCtrlNew CompressBuf DCSave GRWrite",sizeof(CArcCtrl))) return FALSE;
  if (!SvMatch("CAlloc CompressBuf DCSave GRWrite",81)) return FALSE;
  if (!SvMatch("CompressBuf DCSave GRWrite",28,-1)) return FALSE;
  if (!SvMatch("ArcCtrlDel CompressBuf DCSave GRWrite",-2,-1)) return FALSE;
  if (!SvMatch("DCSave GRWrite",60,-1)) return FALSE;
  if (!SvMatch("FileWrite GRWrite",-2,-1)) return FALSE;
  if (!SvMatch("GRWrite",-1,-1)) return FALSE;
  if (!SvMatch("ExtDft GRRead",15)) return FALSE;
  if (!SvMatch("FileRead GRRead",-1,-1)) return FALSE;
  if (!SvMatch("CAlloc DCLoad GRRead",sizeof(CDC))) return FALSE;
  if (!SvMatch("ExpandBuf DCLoad GRRead",65)) return FALSE;
  if (!SvMatch("CAlloc ArcCtrlNew ExpandBuf DCLoad GRRead",sizeof(CArcCtrl))) return FALSE;
  if (!SvMatch("ArcCtrlNew ExpandBuf DCLoad GRRead",4096)) return FALSE;
  if (!SvMatch("ArcCtrlDel ExpandBuf DCLoad GRRead",-1,-1)) return FALSE;
  if (!SvMatch("Mat4x4IdentNew DCLoad GRRead",128)) return FALSE;
  if (!SvMatch("GRRead",-1,-1)) return FALSE;
  if (!SvMatch("CAlloc DCNew GR2MV",sizeof(CDC),307200)) return FALSE;
  if (!SvMatch("DCNew GR2MV",128)) return FALSE;
  if (!SvMatch("ScanFlags GR2MV",5,-1,3,-1)) return FALSE;
  if (!SvMatch("GR2MV",MV_FILE_MAX)) return FALSE;
  if (!SvMatch("CAlloc DCLoad GRRead GR2MV",sizeof(CDC))) return FALSE;
  if (!SvMatch("ExpandBuf DCLoad GRRead GR2MV",65)) return FALSE;
  if (!SvMatch("CAlloc ArcCtrlNew ExpandBuf DCLoad GRRead GR2MV",sizeof(CArcCtrl))) return FALSE;
  if (!SvMatch("ArcCtrlNew ExpandBuf DCLoad GRRead GR2MV",4096)) return FALSE;
  if (!SvMatch("ArcCtrlDel ExpandBuf DCLoad GRRead GR2MV",-1,-1)) return FALSE;
  if (!SvMatch("Mat4x4IdentNew DCLoad GRRead GR2MV",128)) return FALSE;
  if (!SvMatch("GRRead GR2MV",-1,-1)) return FALSE;
  if (!SvMatch("CAlloc ArcCtrlNew CompressBuf DCSave GR2MV",sizeof(CArcCtrl))) return FALSE;
  if (!SvMatch("CAlloc CompressBuf DCSave GR2MV",81)) return FALSE;
  if (!SvMatch("CompressBuf DCSave GR2MV",28,-1)) return FALSE;
  if (!SvMatch("ArcCtrlDel CompressBuf DCSave GR2MV",-2,-1)) return FALSE;
  if (!SvMatch("DCSave GR2MV",60,-1)) return FALSE;
  if (!SvMatch("DCDel GR2MV",-1,-1,-2,-1)) return FALSE;
  if (!SvMatch("GR2MV",-1)) return FALSE;
  if (!SvMatch("StrPrintJoin MStrPrint GR2MV",144)) return FALSE;
  if (!SvMatch("StrNew MStrPrint GR2MV",11)) return FALSE;
  if (!SvMatch("MStrPrint GR2MV",-1)) return FALSE;
  if (!SvMatch("FileWrite GR2MV",-2,-1)) return FALSE;
  if (!SvMatch("GR2MV",-1,-1)) return FALSE;
  if (!SvMatch("DCDel GR2MV",-1,-1,-2,-1)) return FALSE;
  if (!SvMatch("SysUntry",-1)) return FALSE;
  return sv_n<2048 && SvNext<0;
}

U0 SvProbe()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp,*buf,*dir=DirCur;
  CDC *dc=DCNew(16,4),*r=NULL;
  I64 size=0,tag=0,au=0,gr=0,mv=0,st,bits=0;
  CSndData head,*drop=CAlloc(sizeof(CSndData));
  Bool old=Silent(TRUE);
  CDrv *dv=Let2Drv('B',FALSE);
  QueInit(&head);
  head.tS=1.0;
  head.ona=0;
  drop->tS=1.5;
  QueIns(drop,&head);
  MemSet(dc->body,0x31,64);
  dc->cdt=0x2600000000;
  if (dv && dv->bd->type==BDT_RAM && Cd("B:/") && !Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) &&
      !FileFind("B:/SVC.GR") && !FileFind("B:/SVA.AU") && !FileFind("B:/SVM0.MV")) {
    sv_get=sv_checked=sv_n=0;
    sv_owner=Fs;
    sp=GetRSP;
    ext[EXT_HEAPLOG_MALLOC]=&SvAlloc;
    ext[EXT_HEAPLOG_FREE]=&SvFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    try {
      SndShift(&head,1.0);
      au=AUWrite("B:/SVA",&head,NULL,1.0);
      gr=GRWrite("B:/SVC.GR",dc);
      r=GRRead("B:/SVC.GR");
      mv=GR2MV("B:/SVM%d.MV","B:/SVC.GR","+d");
    } catch {
      tag=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    st=GetRSP;
    if (!tag && st==sp && au==9 && head.next==&head) bits|=1;
    if (r && gr==60 && !MemCmp(dc->body,r->body,64) && dc->cdt==r->cdt) bits|=2;
    DCDel(r);
    buf=FileRead("B:/SVM0.MV",&size);
    if (mv==1 && buf && size==gr && !FileFind("B:/SVC.GR") &&
        !progress1 && !progress1_max) bits|=4;
    Free(buf);
    MemSet(sv_pc,0,sizeof(sv_pc));
    if (SvFrames) bits|=8;
    Del("B:/SVM0.MV");
    Del("B:/SVA.AU");
    Del("B:/SVC.GR");
  }
  if (head.next!=&head) {
    QueRem(drop);
    Free(drop);
  }
  Cd(dir);
  Free(dir);
  DCDel(dc);
  Silent(old);
  "SC callers %X %d %X DONE\n",bits,sv_checked,tag;
}
SvProbe;
