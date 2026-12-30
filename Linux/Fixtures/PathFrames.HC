CTask *pf_owner;
I64 pf_n,pf_size[48],pf_pc[48][8];
U8 *pf_p[48],*pf_prev;
Bool pf_add[48],pf_ok;

U0 PfAlloc(U8 *p)
{
  I64 i,j;
  if (Fs==pf_owner && pf_n<48) {
    j=pf_n++;
    pf_p[j]=p;
    pf_add[j]=TRUE;
    pf_size[j]=MSize(p);
    for (i=0;i<8;i++) pf_pc[j][i]=Caller(i);
  }
}

U0 PfFree(U8 *p)
{
  I64 i,j;
  if (Fs==pf_owner && pf_n<48) {
    j=pf_n++;
    pf_p[j]=p;
    pf_add[j]=FALSE;
    for (i=0;i<8;i++) pf_pc[j][i]=Caller(i);
  }
}

U8 *PathFrameResult(I64 i)
{
  CDirContext *dirc;
  U8 *mask;
  switch (i) {
    case 0:return DirNameAbs(" X:/One/../A%%B ");
    case 1:return FileNameAbs(" X:/One/../A%%B/Leaf%%.HC ");
    case 2:return DirNameAbs("X:/~/A");
    case 3:return ExtChg("ALPHA.TXT.Z","DATA");
    case 4:return ExtDft("A.TXT","C");
    case 5:return ExtDft("A","C");
    case 6:return ToggleZorNotZ("File.TXT");
    case 7:return ToggleZorNotZ("File.TXT.Z");
    case 8:return FileNameTmpTxt;
    case 9:return MStrUtil("\tA\tB  ",SUF_T2S|SUF_SCALE_INDENT,0.5);
    case 10:return Tabs2Spaces("\t\t\t");
    case 11:return ScaleIndent("    test",2.0);
    case 12:return MStrPrint("Dir%d",19);
    case 13:pf_ok=Cd("/");return NULL;
    case 14:pf_ok=Cd("\t ./../.   ");return NULL;
    case 15:pf_ok=Cd("~");return NULL;
    case 16:dirc=DirContextNew("  a;*.HC;B:/Foo/*.DD  ");mask="a;*.HC;B:/Foo/*.DD";break;
    case 17:dirc=DirContextNew("/a");mask="a";break;
    case 18:pf_ok=IsDir("/");return NULL;
    case 19:dirc=DirContextNew("",TRUE);mask="*";break;
    case 20:pf_ok=Drv(Drv2Let);return NULL;
    case 21:dirc=DirContextNew("././",FALSE,FALSE,TRUE);mask="";break;
    case 22:dirc=DirContextNew("./.",TRUE);mask="*";break;
    default:return NULL;
  }
  if (dirc) {
    pf_ok=dirc->dv==Fs->cur_dv && dirc->old_dv==Fs->cur_dv &&
          !StrCmp(dirc->old_dir,"/") && !StrCmp(dirc->mask,mask);
    DirContextDel(dirc,i==17);
  }
  return NULL;
}

Bool PfSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pf_pc[j][i],&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

// A negative size names the earlier allocation being freed, counting from one.
// Zero denotes the current directory on entry.
Bool PfEvent(I64 j,I64 size,U8 *name,U8 *caller=NULL,U8 *outer=NULL,U8 *top=NULL,
             U8 *via=NULL)
{
  I64 k=2;
  if (j>=pf_n) return FALSE;
  if (size<=0) {
    if (pf_add[j] || (!size && pf_p[j]!=pf_prev) ||
        (size<0 && (-size>j || !pf_add[-size-1] || pf_p[j]!=pf_p[-size-1])) ||
        !PfSite(j,0,"PfFree") || !PfSite(j,1,"Free")) return FALSE;
  } else if (!pf_add[j] || pf_size[j]!=size ||
             !PfSite(j,0,"PfAlloc") || !PfSite(j,1,"MAlloc")) return FALSE;
  if (!PfSite(j,k++,name)) return FALSE;
  if (caller && !PfSite(j,k++,caller)) return FALSE;
  if (outer && !PfSite(j,k++,outer)) return FALSE;
  if (top && !PfSite(j,k++,top)) return FALSE;
  if (via && !PfSite(j,k++,via)) return FALSE;
  return PfSite(j,k,"PathFrameResult");
}

Bool PfTrim(I64 j,I64 before,I64 after,U8 *name,U8 *outer=NULL)
{
  return PfEvent(j,before,"StrNew","MStrUtil",name,outer) &&
         PfEvent(j+1,after,"StrNew","MStrUtil",name,outer) &&
         PfEvent(j+2,-j-1,"MStrUtil",name,outer);
}

Bool PfDir(I64 j,Bool home,U8 *outer=NULL)
{
  U8 *d="DirNameAbs";
  I64 n=16,k=0,size=8,work=j+8;
  if (home) {
    n=8;
    k=2;
    work=j+11;
    size=(StrLen(blkdev.home_dir)+10)&-8;
  }
  if (home && !(PfEvent(j+9,-j-8,d,outer) &&
      PfEvent(j+10,(StrLen(blkdev.home_dir)+8)&-8,d,outer))) return FALSE;
  return PfEvent(j+3,8,"StrNew",d,outer) && PfEvent(j+4,-j-4,d,outer) &&
         PfEvent(j+5,8,"StrNew",d,outer) && PfEvent(j+6,n,"StrNew",d,outer) &&
         PfEvent(j+7,n,d,outer) && PfEvent(j+8,n,d,outer) &&
         PfEvent(j+k+9,-j-6,d,outer) && PfEvent(j+k+10,size,d,outer) &&
         PfEvent(j+k+11,-j-7,d,outer) && PfEvent(j+k+12,-work,d,outer) &&
         PfEvent(j+k+13,-j-9,d,outer) && PfEvent(j+k+14,-j-2,d,outer);
}

Bool PfPrint(U8 *p,U8 *caller=NULL)
{
  return pf_n==3 && pf_p[1]==p &&
         PfEvent(0,144,"StrPrintJoin","MStrPrint",caller) &&
         PfEvent(1,(StrLen(p)+8)&-8,"StrNew","MStrPrint",caller) &&
         PfEvent(2,-1,"MStrPrint",caller);
}

Bool PfCd(I64 j,I64 prev,U8 *outer=NULL,U8 *via=NULL,I64 cap=8)
{
  U8 *c="Cd",*u="MStrUtil";
  return PfEvent(j,cap,"StrNew",u,c,outer,via) &&
         PfEvent(j+1,8,"StrNew",u,c,outer,via) && PfEvent(j+2,-j-1,u,c,outer,via) &&
         PfEvent(j+3,cap,c,outer,via) && PfEvent(j+4,cap,c,outer,via) &&
         PfEvent(j+5,prev,c,outer,via) && PfEvent(j+6,8,"StrNew",c,outer,via) &&
         PfEvent(j+7,-j-5,c,outer,via) && PfEvent(j+8,-j-2,c,outer,via) &&
         PfEvent(j+9,-j-4,c,outer,via);
}

Bool PfRoot(I64 j,I64 prev,U8 *outer=NULL,U8 *via=NULL)
{
  return PfEvent(j,prev,"Cd",outer,via) && PfEvent(j+1,8,"StrNew","Cd",outer,via) &&
         PfCd(j+2,-j-2,outer,via);
}

Bool PfOpen(I64 j,I64 cap=8,U8 *via=NULL)
{
  U8 *n="DirContextNew";
  return PfEvent(j,sizeof(CDirContext),"CAlloc",n,via) &&
         PfEvent(j+1,8,"StrNew",n,via) &&
         PfTrim(j+2,cap,cap,n,via) &&
         PfEvent(j+5,cap,n,via) && PfEvent(j+6,cap,n,via);
}

Bool PfClose(I64 j,I64 base,I64 mask,U8 *via=NULL)
{
  U8 *d="DirContextDel";
  return PfEvent(j,-base-2,d,via) && PfEvent(j+1,-mask-1,d,via) &&
         PfEvent(j+2,-base-1,d,via);
}

Bool PfRestore(I64 j,U8 *via=NULL)
{
  U8 *n="DirContextNew",*d="DirContextDel";
  return PfOpen(j,8,via) && PfRoot(j+7,0,n,via) &&
         PfEvent(j+19,-j-6,n,via) && PfEvent(j+20,-j-4,n,via) &&
         PfEvent(j+21,-j-16,"Drv",d,via) && PfEvent(j+22,8,"StrNew","Drv",d,via) &&
         PfRoot(j+23,-j-23,d,via) && PfClose(j+35,j,j+6,via);
}

Bool PfContext(I64 i)
{
  U8 *n="DirContextNew",*c="Cd",*s="IsDir";
  I64 len=StrLen(blkdev.home_dir+2);
  if (!pf_ok || (i!=15 && StrCmp(Fs->cur_dir,"/"))) return FALSE;
  switch (i) {
    case 13:return pf_n==12 && PfRoot(0,0);
    case 14:return pf_n==10 && PfCd(0,0,,,16);
    case 15:return pf_n==12 && !StrCmp(Fs->cur_dir,blkdev.home_dir+2) &&
                PfTrim(0,8,8,c) && PfEvent(3,8,c) && PfEvent(4,8,c) &&
                PfEvent(5,-4,c) && PfEvent(6,(len+9)&-8,c) &&
                PfEvent(7,0,c) && PfEvent(8,(len+8)&-8,"StrNew",c) &&
                PfEvent(9,-5,c) && PfEvent(10,-2,c) && PfEvent(11,-7,c);
    case 16:return pf_n==14 && PfOpen(0,24) && PfEvent(7,24,n) && PfEvent(8,-8,n) &&
                PfEvent(9,-6,n) && PfEvent(10,-4,n) && PfClose(11,0,6);
    case 17:return pf_n==38 && PfRestore(0);
    case 18:return pf_n==42 && PfEvent(0,144,"StrPrintJoin","MStrPrint",s) &&
                PfEvent(1,8,"StrNew","MStrPrint",s) && PfEvent(2,-1,"MStrPrint",s) &&
                PfRestore(3,s) && PfEvent(41,-2,s);
    case 19:return pf_n==14 && PfOpen(0) && PfEvent(7,-7,n) &&
                PfEvent(8,8,"StrNew",n) && PfEvent(9,-6,n) &&
                PfEvent(10,-4,n) && PfClose(11,0,8);
    case 20:return pf_n==2 && PfEvent(0,0,"Drv") && PfEvent(1,8,"StrNew","Drv");
    case 21:return pf_n==22 && PfOpen(0) && PfCd(7,0,n) &&
                PfEvent(17,-6,n) && PfEvent(18,-4,n) && PfClose(19,0,6);
    case 22:return pf_n==34 && PfOpen(0) && PfCd(7,0,n) && PfCd(17,-14,n) &&
                PfEvent(27,-7,n) && PfEvent(28,8,"StrNew",n) && PfEvent(29,-6,n) &&
                PfEvent(30,-4,n) && PfClose(31,0,28);
  }
  return FALSE;
}

Bool PfCheck(I64 i,U8 *p)
{
  U8 *d="DirNameAbs",*f="FileNameAbs",*u="MStrUtil",*t="Tabs2Spaces";
  I64 n;
  if (i>=13) return PfContext(i);
  if (!p) return FALSE;
  switch (i) {
    case 0:return !StrCmp(p,"X:/A%B") && pf_n==15 && pf_p[10]==p &&
                  PfTrim(0,24,16,d) && PfDir(0,FALSE);
    case 1:return !StrCmp(p,"X:/A%B/Leaf%.HC") && pf_n==25 && pf_p[21]==p &&
                  PfTrim(0,32,32,f) && PfEvent(3,32,"StrNew",f) && PfEvent(4,32,f) &&
                  PfTrim(5,16,16,d,f) && PfDir(5,FALSE,f) &&
                  PfEvent(20,-4,f) && PfEvent(21,24,f) && PfEvent(22,-5,f) &&
                  PfEvent(23,-16,f) && PfEvent(24,-2,f);
    case 2:n=StrLen(blkdev.home_dir);
           return !StrNCmp(p,blkdev.home_dir,n) && !StrCmp(p+n,"/A") &&
                  pf_n==17 && pf_p[12]==p && PfTrim(0,8,8,d) && PfDir(0,TRUE);
    case 3:return !StrCmp(p,"ALPHA.DATA") && pf_n==1 && PfEvent(0,24,"ExtChg");
    case 4:return !StrCmp(p,"A.TXT") && pf_n==1 && PfEvent(0,8,"ExtDft");
    case 5:return !StrCmp(p,"A.C") && pf_n==1 && PfEvent(0,8,"ExtDft");
    case 6:return !StrCmp(p,"File.TXT.Z") && PfPrint(p,"ToggleZorNotZ");
    case 7:return !StrCmp(p,"File.TXT") && pf_n==1 &&
                  PfEvent(0,16,"StrNew","ToggleZorNotZ");
    case 8:n=StrLen(p);
           return 14<=n<=21 && !StrNCmp(p,"~/SysTmp",8) &&
                  !StrCmp(p+n-5,".DD.Z") && PfPrint(p,"FileNameTmpTxt");
    case 9:return !StrCmp(p,"    A       B  ") && pf_n==7 && pf_p[5]==p &&
                  PfEvent(0,8,"StrNew",u) && PfEvent(1,16,t,u) && PfEvent(2,32,t,u) &&
                  PfEvent(3,-2,t,u) && PfEvent(4,-1,u) && PfEvent(5,16,"ScaleIndent",u) &&
                  PfEvent(6,-3,u);
    case 10:return !StrCmp(p,"                        ") && pf_n==5 && pf_p[3]==p &&
                   PfEvent(0,8,t) && PfEvent(1,16,t) && PfEvent(2,-1,t) &&
                   PfEvent(3,32,t) && PfEvent(4,-2,t);
    case 11:return !StrCmp(p,"\ttest") && pf_n==1 && PfEvent(0,8,"ScaleIndent");
    case 12:return !StrCmp(p,"Dir19") && PfPrint(p);
  }
  return FALSE;
}

U0 PathFrames()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*p,*sp=GetRSP;
  I64 i,bits=0;
  U8 *saved=DirCur;
  for (i=0;i<23;i++) {
    if (i>=13) Drv('~');
    pf_prev=Fs->cur_dir;
    pf_ok=FALSE;
    pf_n=0;
    pf_owner=Fs;
    p=NULL;
    PUSHFD
    CLI
    if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
      ext[EXT_HEAPLOG_MALLOC]=&PfAlloc;
      ext[EXT_HEAPLOG_FREE]=&PfFree;
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      p=PathFrameResult(i);
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      ext[EXT_HEAPLOG_MALLOC]=m;
      ext[EXT_HEAPLOG_FREE]=f;
    }
    POPFD
    pf_owner=NULL;
    if (sp==GetRSP && PfCheck(i,p)) bits|=1<<i;
    Free(p);
  }
  Cd(saved);
  Free(saved);
  "Path frames %X DONE\n",bits;
}
PathFrames;
