// Compiler/CMisc.HC copies the arguments below the RSI and RDI saves.
// Read that frame in the called program, before the arguments disappear.
I64 *lf_direct,*lf_outer,lf_target[3],lf_mode;
CTask *lf_owner;
I64 lf_n,lf_frees,lf_pc[128][5],lf_release[4];
U8 *lf_addr[128],*lf_freed[4];
Bool lf_gone[128];

Bool LfSite(I64 pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && h->str && !StrCmp(h->str,name);
}

I64 LfRecord(I64 *bp,I64 a,I64 b,I64 c)
{
  I64 *call=*bp,*run,*outer=lf_outer,*args=lf_direct;
  I64 mask=0;
  U8 *name="RunFile";
  if (lf_mode==2) name="RunFile2";
  if (a==13 && b==17 && c==23) mask|=1;
  if (bp[2]==a && bp[3]==b && bp[4]==c) mask|=2;
  if (call-bp==7) mask|=4;
  if (call[2]==3) mask|=8;
  run=*call;
  if (lf_mode) {
    if (LfSite(call[1],name)) mask|=16;
    if (run && ChkPtr(run)) {
      args=run+5;
      if (*run==outer && run[4]==3) mask|=32;
    }
  } else {
    if (LfSite(call[1],"LfTest")) mask|=16;
    if (run==outer) mask|=32;
  }
  if (call[3]==args && args[0]==a && args[1]==b && args[2]==c) mask|=64;
  if (bp[1]>=&LastFun && bp[1]-&LastFun<112) mask|=128;
  lf_target[lf_mode]=mask;
  return 12345;
}

U0 LfAlloc(U8 *p)
{
  I64 i,j;
  if (lf_owner==Fs && lf_n<128) {
    j=lf_n++;
    lf_addr[j]=p;
    lf_gone[j]=FALSE;
    for (i=0;i<5;i++) lf_pc[j][i]=Caller(i+1);
  }
}

U0 LfFree(U8 *p)
{
  I64 i;
  if (lf_owner==Fs) {
    i=lf_frees++&3;
    lf_freed[i]=p;
    lf_release[i]=Caller(2);
    for (i=lf_n-1;i>=0;i--)
      if (lf_addr[i]==p) {
        lf_gone[i]=TRUE;
        break;
      }
  }
}

I64 lf_stream[2];

I64 LfTrace(U8 *path,I64 mode)
{
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*name="ExeFile";
  I64 i,j,bits=0;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  lf_owner=Fs;
  lf_n=lf_frees=0;
  CStreamBlk *row=NULL;
  U8 *old=NULL;
  CCmpCtrl *parent=Fs->last_cc,*cc;
  U8 *include_cmd=NULL,*fname=NULL,*want;
  if (mode==1 || mode==5) name="ExeFile2";
  if (mode==2 || mode==3) {
    row=Fs->last_cc->last_stream_blk;
    old=row->body;
  }
  try {
    ext[EXT_HEAPLOG_MALLOC]=&LfAlloc;
    ext[EXT_HEAPLOG_FREE]=&LfFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (mode) {
      case 0:
      case 4: ExeFile(path); break;
      case 1:
      case 5: ExeFile2(path); break;
      case 2: StreamPrint("%s(","StrLen"); break;
      case 3: StreamDir; break;
    }
    // Stop before SysUntry frees this test's own exception record.
    lf_owner=NULL;
  } catch {
    lf_owner=NULL;
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='LfError') bits|=1;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  ext[EXT_HEAPLOG_FREE]=f;
  if (mode>=4) {
    // A declined catch leaves both include strings and the child in place.
    cc=Fs->last_cc;
    if (cc!=parent && cc->last==parent && parent->next==cc) {
      bits|=2;
    }
    for (i=0;i<lf_n;i++)
      if (!lf_gone[i]) {
        if (LfSite(lf_pc[i][1],"ExtDft") && LfSite(lf_pc[i][2],name))
          fname=lf_addr[i];
        if (LfSite(lf_pc[i][1],"StrNew") && LfSite(lf_pc[i][2],"MStrPrint") &&
            LfSite(lf_pc[i][3],name))
          include_cmd=lf_addr[i];
      }
    want=MStrPrint("#include \"%s\";",path);
    if (fname && !StrCmp(fname,path)) bits|=4;
    if (include_cmd && !StrCmp(include_cmd,want)) bits|=8;
    if (bits&2) {
      QueRem(cc);
      CmpCtrlDel(cc);
    }
    Free(include_cmd);
    Free(fname);
    Free(want);
    return bits;
  }
  if (lf_frees<2) return 0;
  i=(lf_frees-1)&3;
  j=(lf_frees-2)&3;
  if (row) {
    if (mode==3) {
      if (LfSite(lf_release[i],"StreamDir")) bits|=1;
      i=j;
      j=(lf_frees-3)&3;
    } else if (!StrCmp(row->body,"StrLen("))
      bits|=1;
    if (LfSite(lf_release[i],"StreamPrint")) bits|=2;
    if (lf_freed[j]==old && LfSite(lf_release[j],"StreamPrint")) bits|=4;
    for (i=0;i<lf_n;i++)
      if (lf_addr[i]==row->body && LfSite(lf_pc[i][1],"StrNew") &&
          LfSite(lf_pc[i][2],"MStrPrint") && LfSite(lf_pc[i][3],"StreamPrint") &&
          (mode!=3 || LfSite(lf_pc[i][4],"StreamDir"))) bits|=8;
    return bits;
  }
  for (i=0;i<lf_n;i++) {
    if (lf_addr[i]==lf_freed[(lf_frees-1)&3] && LfSite(lf_pc[i][1],"ExtDft") &&
        LfSite(lf_pc[i][2],name)) bits|=1;
    if (lf_addr[i]==lf_freed[(lf_frees-2)&3] && LfSite(lf_pc[i][1],"StrNew") &&
        LfSite(lf_pc[i][2],"MStrPrint") && LfSite(lf_pc[i][3],name)) bits|=2;
  }
  for (j=0;j<2;j++)
    if (LfSite(lf_release[(lf_frees-1-j)&3],name)) bits|=4<<j;
  return bits;
}

U0 LfTest()
{
  I64 args[3],*sp=GetRSP,bits=0,a=0,b=0,c=0,d=0;
  U8 *file="B:/LfSrc/LfEntry.HC",*src=
    "I64 LfEntry(I64 a,I64 b,I64 c){return LfRecord(GetRBP,a,b,c);}\n";
  CBlkDev *bd;
  CHashFun *old=Fs->last_fun,blank;
  args[0]=13; args[1]=17; args[2]=23;
  lf_outer=GetRBP;
  lf_direct=args;
  lf_mode=0;
  MemSet(lf_target,0,sizeof(lf_target));
  MemSet(lf_stream,0,sizeof(lf_stream));
  Fs->last_fun=NULL;
  if (!LastFun(3,args)) bits|=1;
  ExePutS(src);
  if (LastFun(3,args)==12345) bits|=2;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  DirMk("B:/LfSrc");
  if (FileWrite(file,src,StrLen(src))) {
    lf_mode=1;
    if (RunFile(file,,13,17,23)==12345) bits|=4;
    lf_mode=2;
    if (RunFile2(file,,13,17,23)==12345) bits|=8;
    a=LfTrace(file,0);
    b=LfTrace(file,1);
    U8 *dir=DirFile(file);
    if (ExePutS("#exe {lf_stream[0]=LfTrace(NULL,2);"
                "lf_stream[1]=LfTrace(NULL,3);} );",file)==StrLen(dir))
      bits|=128;
    Free(dir);
    src="throw('LfError',TRUE);\n";
    if (FileWrite(file,src,StrLen(src))) {
      c=LfTrace(file,4);
      d=LfTrace(file,5);
    }
    Del(file,,,FALSE);
    Del("B:/LfSrc",,,FALSE);
  }
  MemSet(&blank,0,sizeof(CHashFun));
  Fs->last_fun=&blank;
  if (!LastFun(3,args) && GetRSP==sp) bits|=32;
  ExePutS("I64 LfEmpty(){return 42;}\n");
  if (LastFun(0,NULL)==42) bits|=64;
  Fs->last_fun=old;
  if (GetRSP==sp) bits|=16;
  "Command targets %X %X %X %X %X %X %X %X %X %X DONE\n",
      lf_target[0],lf_target[1],lf_target[2],bits,a,b,lf_stream[0],lf_stream[1],c,d;
}

LfTest;
