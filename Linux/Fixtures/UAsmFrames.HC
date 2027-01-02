// Observe the listing and table calls in Terry A. Davis's Compiler/UAsm.HC.
CTask *uxf_owner;
I64 uxf_n,uxf_size[48],uxf_pc[48][6];
U8 *uxf_p[48],uxf_line[48][192];
CInst **uxf_left[2],**uxf_right[2];
Bool uxf_load;

U0 UxfRecord(U8 *p,I64 size)
{
  I64 i,j;
  if (Fs!=uxf_owner || uxf_n>=48) return;
  j=uxf_n++;
  uxf_size[j]=size;
  uxf_p[j]=p;
  for (i=0;i<6;i++) uxf_pc[j][i]=Caller(i+2);
  if (size==-2 && StrLen(p)<192)
    StrCpy(uxf_line[j],p);
  if (uxf_load && j<2) {
    uxf_left[j]=uasm.table_16_32;
    uxf_right[j]=uasm.table_64;
    if (j==1) uasm.ins64_arg_mask=1<<ARGT_R32;
  }
}

U0 UxfAlloc(U8 *p)
{
  I64 *bp=GetRBP;
  bp=*bp;
  UxfRecord(p,bp[2]);
}

U0 UxfFree(U8 *p)
{
  UxfRecord(p,-1);
}

Bool UxfText(U8 *p)
{
  if (Fs!=uxf_owner) return FALSE;
  UxfRecord(p,-2);
  return TRUE;
}

Bool UxfSite(I64 pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool UxfPrint(I64 j,U8 *name,U8 *line)
{
  I64 i,k;
  if (j<0 || j+3>uxf_n || uxf_size[j]!=144 || uxf_size[j+1]!=-2 ||
      uxf_size[j+2]!=-1 || !uxf_p[j] || uxf_p[j]!=uxf_p[j+1] ||
      uxf_p[j]!=uxf_p[j+2] || StrCmp(uxf_line[j+1],line))
    return FALSE;
  if (!UxfSite(uxf_pc[j][0],"MAlloc") || !UxfSite(uxf_pc[j][1],"StrPrintJoin") ||
      !UxfSite(uxf_pc[j+1][0],"PutS") || !UxfSite(uxf_pc[j+2][0],"Free"))
    return FALSE;
  for (i=j;i<j+3;i++) {
    k=1+(i==j);
    if (!UxfSite(uxf_pc[i][k],"Print") || !UxfSite(uxf_pc[i][k+1],name) ||
        !UxfSite(uxf_pc[i][k+2],"UxfList")) return FALSE;
  }
  return TRUE;
}

I64 UxfUnsorted(CInst **t,I64 n)
{
  I64 (*compare)(CInst *,CInst *);
  I64 i,count=0;
  compare=&InstEntriesCompare;
  for (i=1;i<n;i++)
    if ((*compare)(t[i-1],t[i])>0) count++;
  return count;
}

Bool UxfList(I64 mode)
{
  U8 code[24],buf[1024],ret[1024],*rip=code,*name="U";
  CUAsmGlbls save;
  CInst **a,**b;
  U0 (*reload)();
  U8 *olda=ext[EXT_HEAPLOG_MALLOC],*oldf=ext[EXT_HEAPLOG_FREE];
  I64 sp,i,j=0,n=0;
  Bool ok=TRUE;
  CKeyDevEntry *hook=KeyDevAdd(NULL,&UxfText,0x20000000);
  reload=&UAsmHashLoad;
  MemSet(code,0,sizeof(code));
  code[0]=0x90;
  code[1]=0xC3;
  if (mode==2 || mode==4 || mode==5) name="Un";
  MemCpy(&save,&uasm,sizeof(uasm));
  MemSet(uxf_line,0,sizeof(uxf_line));
  uxf_n=0;
  uxf_owner=Fs;
  uxf_load=mode==6;
  sp=GetRSP;
  PUSHFD
  CLI
  ext[EXT_HEAPLOG_MALLOC]=&UxfAlloc;
  ext[EXT_HEAPLOG_FREE]=&UxfFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  if (!mode) Ui(buf,&rip);
  if (mode==1) rip=U(rip,2);
  if (mode==2) n=Un(rip,2);
  if (mode==3) rip=U(NULL,0);
  if (mode==4) n=Un(rip,1,16);
  if (mode==5) n=Un(rip,-1);
  if (mode==6) (*reload)();
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=olda;
  ext[EXT_HEAPLOG_FREE]=oldf;
  if (mode==6) {
    a=uasm.table_16_32;
    b=uasm.table_64;
    ok=uxf_n==2 && uxf_left[0]==save.table_16_32 && uxf_right[0]==save.table_64 &&
       uxf_left[1]==a && uxf_right[1]==save.table_64 && uxf_p[0]==a && uxf_p[1]==b &&
       uxf_size[0]==8*save.table_16_32_entries && uxf_size[1]==8*save.table_64_entries &&
       !UxfUnsorted(a,uasm.table_16_32_entries) && !UxfUnsorted(b,uasm.table_64_entries) &&
       UxfUnsorted(save.table_16_32,save.table_16_32_entries)==60 &&
       UxfUnsorted(save.table_64,save.table_64_entries)==60;
    MemCpy(&uasm,&save,sizeof(uasm));
  }
  POPFD
  uxf_owner=NULL;
  KeyDevRem(hook);
  if (mode==6) {
    if (a!=save.table_16_32) Free(a);
    if (b!=save.table_64) Free(b);
    for (i=0;i<2;i++)
      if (!UxfSite(uxf_pc[i][0],"MAlloc") || !UxfSite(uxf_pc[i][1],"UAsmHashLoad") ||
          !UxfSite(uxf_pc[i][2],"UxfList")) ok=FALSE;
    return ok && sp==GetRSP;
  }
  if (sp!=GetRSP) return FALSE;
  if (!mode) return uxf_n==0 && rip==code+1 && *buf;
  if (mode==1 && rip!=code+2 || mode==2 && n!=2 || mode==3 && rip ||
      mode==4 && n!=1 || mode==5 && n) return FALSE;
  if (mode==4) {
    j=uxf_n-9;
    if (j<3 || !UxfSite(uxf_pc[j-1][1],"PrintWarn") ||
        !UxfSite(uxf_pc[j-1][2],"Un")) return FALSE;
  }
  if (!UxfPrint(j,name,"$$HL,1$$")) return FALSE;
  j+=3;
  rip=code;
  if (mode==1 || mode==2 || mode==4) {
    if (mode==4) Ui(buf,&rip,16);
    else Ui(buf,&rip);
    if (!UxfPrint(j,name,buf)) return FALSE;
    j+=3;
    if (mode!=4) {
      Ui(ret,&rip);
      if (!UxfPrint(j,name,ret)) return FALSE;
      j+=3;
    }
  }
  return j+3==uxf_n && UxfPrint(j,name,"$$HL,0$$");
}

U0 UxfAll()
{
  I64 i,bits=0;
  for (i=0;i<7;i++)
    if (UxfList(i)) bits|=1<<i;
  "UAsm frames %X DONE\n",bits;
}

UxfAll;
