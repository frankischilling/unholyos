CTask *xt_owner;
I64 xt_n,xt_add[16],xt_chain[16][5];
CExcept *xt_addr[16],*xt_top[16];

U0 XtAlloc(U8 *p)
{
  I64 i,j;
  if (Fs==xt_owner && xt_n<16 && MSize(p)==sizeof(CExcept)) {
    j=xt_n++;
    xt_add[j]=1;
    xt_top[j]=Fs->last_except;
    xt_addr[j]=p;
    for (i=0;i<5;i++) xt_chain[j][i]=Caller(i);
  }
}

U0 XtFree(U8 *p)
{
  I64 i,j;
  if (Fs==xt_owner && p && xt_n<16 && MSize(p)==sizeof(CExcept)) {
    j=xt_n++;
    xt_add[j]=0;
    xt_top[j]=Fs->last_except;
    xt_addr[j]=p;
    for (i=0;i<5;i++) xt_chain[j][i]=Caller(i);
  }
}

I64 XtTry(I64 mode)
{
  I64 noreg check=0;
  try {
    check|=1;
    try {
      check|=2;
      if (mode) throw('Tr',TRUE);
    } catch {
      if (mode==1) Fs->catch_except=TRUE;
      check|=4;
    }
    check|=8;
  } catch {
    check|=16;
    Fs->catch_except=TRUE;
  }
  return check;
}

Bool XtSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

// The original DVD forms &h->rflags with ADD just before PUSHFD.
// Hold each freed slot to sample different low bytes of the address.
I64 XtFlags()
{
  CExcept *h,*last=Fs->last_except,*held[8];
  I64 n,i,flags,addr,parity,sp,bp,bits=0,saved=GetRFlags;
  for (n=0;n<8;n++) {
    if (n&1) {
      CLI
    }
    try {
      h=Fs->last_except;
      flags=h->rflags;
      bp=GetRBP;
      sp=GetRSP;
      addr=&h->rflags;
      parity=4;
      for (i=0;i<8;i++)
        if (Bt(&addr,i)) parity^=4;
      if ((flags&0x8D5)==parity && !((flags^GetRFlags)&0x200) &&
          h->rbp==bp && h->rsp==sp && h->last==last && last->next==h)
        Bts(&bits,n);
    } catch Fs->catch_except=TRUE;
    SetRFlags(saved);
    held[n]=MAlloc(sizeof(CExcept));
  }
  while (n) Free(held[--n]);
  return bits;
}

U0 XtTest()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp=GetRSP;
  CExcept *first=Fs->next_except,*last=Fs->last_except;
  I64 i,j,ok=0,callers=0,links=0,out[3];
  U8 *hook,*op,*site;
  MemSet(out,0,sizeof(out));
  xt_owner=Fs;
  xt_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&XtAlloc;
    ext[EXT_HEAPLOG_FREE]=&XtFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    for (i=0;i<3;i++)
      out[i]=XtTry(i);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  xt_owner=NULL;
  if (xt_n==12 && sp==GetRSP && Fs->next_except==first && Fs->last_except==last)
    ok|=1;
  if (out[0]==11 && out[1]==15 && out[2]==23)
    ok|=2;
  for (j=0;j<xt_n;j++) {
    if (j&2) {
      hook="XtFree";
      op="Free";
      if (j==10) site="throw";
      else site="SysUntry";
    } else {
      hook="XtAlloc";
      op="MAlloc";
      site="SysTry";
    }
    if (XtSite(xt_chain[j][0],hook) && XtSite(xt_chain[j][1],op) &&
        XtSite(xt_chain[j][2],site) && XtSite(xt_chain[j][3],"XtTry") &&
        XtSite(xt_chain[j][4],"XtTest"))
      Bts(&callers,j);
    i=j&~3;
    if (xt_add[j]==!(j&2) &&
        ((j-i==1 || j-i==2) && xt_top[j]==xt_addr[i] ||
         (j-i==0 || j-i==3) && xt_top[j]==last) &&
        (!(j&2) || xt_addr[j]==xt_addr[j^3]))
      Bts(&links,j);
  }
  "Try frames %X %X %X %X DONE\n",ok,callers,links,XtFlags;
}

XtTest;
