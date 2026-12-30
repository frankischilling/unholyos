// Compare the public entry points from Compiler/Lex.HC and LexLib.HC.
extern CLexFile *LexFilePush(CCmpCtrl *cc);
extern CLexFile *LexFilePop(CCmpCtrl *cc);
// In the shared startup file LexNumbers.HC supplies this declaration.
#ifndef LexNumbers
extern U0 LexIncludeStr(CCmpCtrl *cc,U8 *name,U8 *src,Bool actual_file);
#endif

CTask *lx_owner;
CCmpCtrl *lx_cc;
I64 lx_len[40],lx_token[40],lx_prev;
Bool lx_quotes[40];
I64 lx_n,lx_size[40],lx_request[40],lx_pc[40][10];
U8 *lx_ptr[40];
Bool lx_add[40];

U0 LxState(I64 j)
{
  if (!lx_cc) return;
  lx_len[j]=lx_cc->cur_str_len;
  lx_token[j]=lx_cc->token;
  lx_quotes[j]=!!(lx_cc->flags&CCF_IN_QUOTES);
}

U0 LxAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==lx_owner && lx_n<40) {
    j=lx_n++;
    LxState(j);
    lx_ptr[j]=p;
    lx_add[j]=TRUE;
    lx_size[j]=MSize(p);
    bp=*bp;
    lx_request[j]=bp[2];
    for (i=0;i<10;i++) lx_pc[j][i]=Caller(i);
  }
}

U0 LxFree(U8 *p)
{
  I64 i,j;
  if (Fs==lx_owner && lx_n<40) {
    j=lx_n++;
    LxState(j);
    lx_ptr[j]=p;
    lx_add[j]=FALSE;
    lx_size[j]=0;
    for (i=0;i<10;i++) lx_pc[j][i]=Caller(i);
  }
}

I64 lx_event;
Bool lx_ok;
Bool lx_quoted;

Bool LxSite(I64 j,I64 k,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(lx_pc[j][k],&off);
  return h && off>0 && h->str && !StrCmp(h->str,name);
}

// A negative size frees the matching allocation. A null pointer has no pair.
I64 LxEvent(I64 size,I64 pair,Bool lex,Bool join,Bool ident=FALSE)
{
  I64 j=lx_event++,k=2;
  if (j>=lx_n) {
    lx_ok=FALSE;
    return 0;
  }
  if (lx_len[j]!=lx_prev || lx_token[j]!=TK_STR*join ||
      lx_quotes[j]!=lx_quoted) lx_ok=FALSE;
  if (size<0) {
    if (lx_add[j] || !LxSite(j,1,"Free")) lx_ok=FALSE;
    if (pair<0) {
      if (lx_ptr[j]) lx_ok=FALSE;
    } else if (lx_ptr[j]!=lx_ptr[pair]) lx_ok=FALSE;
  } else if (!lx_add[j] || !lx_ptr[j] || !LxSite(j,1,"MAlloc") ||
             lx_request[j]!=size || lx_size[j]!=CeilU64(size,8)) lx_ok=FALSE;
  if (ident && !LxSite(j,k++,"StrNew")) lx_ok=FALSE;
  if (lex && !LxSite(j,k++,"Lex")) lx_ok=FALSE;
  if (join && !LxSite(j,k++,"LexExtStr")) lx_ok=FALSE;
  if (!LxSite(j,k,"LxCheck")) lx_ok=FALSE;
  return j;
}

I64 LxQuoted(I64 n,Bool join)
{
  I64 i=STR_LEN-1,buf=-1,next,token;
  lx_quoted=TRUE;
  while (i<n) {
    next=LxEvent(i,0,TRUE,join);
    if (buf>=0) LxEvent(-1,buf,TRUE,join);
    buf=next;
    i+=STR_LEN-1;
  }
  next=LxEvent(n,0,TRUE,join);
  if (buf>=0) LxEvent(-1,buf,TRUE,join);
  LxEvent(-1,-1,TRUE,join);
  token=LxEvent(n,0,TRUE,join);
  LxEvent(-1,next,TRUE,join);
  lx_prev=n;
  lx_quoted=FALSE;
  return token;
}

Bool LxCheck(U8 *src,U8 *expected,I64 token,Bool full,I64 ident,...)
{
  I64 i,left=-1,right,joined,total=1,n=-1,sp=GetRSP;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*s=NULL;
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  lx_n=0;lx_prev=0;lx_quoted=FALSE;
  lx_cc=cc;lx_owner=Fs;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&LxAlloc;
    ext[EXT_HEAPLOG_FREE]=&LxFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Lex(cc);
    s=LexExtStr(cc,&n,full);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  lx_owner=NULL;lx_cc=NULL;
  lx_ok=TRUE;
  lx_event=0;
  for (i=0;i<argc;i++) {
    right=LxQuoted(argv[i],i>0);
    total+=argv[i]-1;
    if (i) {
      joined=LxEvent(total,0,FALSE,TRUE);
      LxEvent(-1,left,FALSE,TRUE);
      LxEvent(-1,right,FALSE,TRUE);
      left=joined;
    } else left=right;
  }
  if (ident) {
    LxEvent(-1,-1,TRUE,!!argc);
    right=LxEvent(ident,0,TRUE,!!argc,TRUE);
    if (!argc) {
      total=ident;
      left=right;
    } else if (cc->cur_str!=lx_ptr[right]) lx_ok=FALSE;
  }
  if (!s || left<0 || s!=lx_ptr[left] || n!=total || cc->token!=token ||
      MemCmp(s,expected,total) || lx_n!=lx_event || sp!=GetRSP) lx_ok=FALSE;
  Free(s);
  CmpCtrlDel(cc);
  return lx_ok;
}

// Match each allocation to its exact release. The saved include records
// belong to LinkedLstDel if the caller deletes the control before popping.
Bool LxFrame(I64 j,I64 size,U8 *p,...)
{
  I64 i;
  if (j>=lx_n || lx_add[j]!=(size>0)) return FALSE;
  if (size) {
    if (!LxSite(j,1,"MAlloc") || !lx_ptr[j] || lx_request[j]!=size ||
        lx_size[j]!=CeilU64(size,8)) return FALSE;
  } else if (!LxSite(j,1,"Free") || lx_ptr[j]!=p) return FALSE;
  for (i=0;i<argc;i++)
    if (!LxSite(j,i+2,argv[i])) return FALSE;
  return LxSite(j,i+2,"LxStack");
}

Bool LxControl(I64 k,U8 *src)
{
  I64 i,j=3;
  if (!LxFrame(0,sizeof(CCmpCtrl),NULL,"CAlloc","CmpCtrlNew") ||
      !LxFrame(1,sizeof(CLexFile),NULL,"CAlloc","LexFilePush","CmpCtrlNew"))
    return FALSE;
  if (k==1) {
    // FileNameAbs releases its working strings and returns allocation 23.
    if (lx_n!=34 || !LxSite(2,4,"FileNameAbs") ||
        !LxSite(2,5,"CmpCtrlNew") ||
        !LxFrame(27,0,lx_ptr[23],"LexFilePop","CmpCtrlDel")) return FALSE;
    j=28;
  } else {
    if (!LxFrame(2,StrLen(blkdev.tmp_filename)+1,NULL,"StrNew","CmpCtrlNew"))
      return FALSE;
    if (k==2) {
      if (!LxFrame(j++,8,NULL,"CAlloc","CmpCtrlNew")) return FALSE;
      src=lx_ptr[3];
    }
    if (!LxFrame(j++,0,src,"LexFilePop","CmpCtrlDel") ||
        !LxFrame(j++,0,lx_ptr[2],"LexFilePop","CmpCtrlDel")) return FALSE;
  }
  if (!LxFrame(j++,0,lx_ptr[1],"LexFilePop","CmpCtrlDel")) return FALSE;
  for (i=0;i<4;i++)
    if (!LxFrame(j++,0,NULL,"CmpCtrlDel")) return FALSE;
  return j+1==lx_n && LxFrame(j,0,lx_ptr[0],"CmpCtrlDel");
}

Bool LxRecords(I64 k,U8 *src,I64 got)
{
  I64 n=StrLen(blkdev.tmp_filename)+1;
  switch (k) {
    case 0...2: return LxControl(k,src);
    case 3...5:
      if (k==4) n=StrLen("B:/More.HC")+1;
      if (lx_n!=5 ||
          !LxFrame(0,sizeof(CLexFile),NULL,"CAlloc","LexFilePush","LexIncludeStr") ||
          !LxFrame(1,n,NULL,"StrNew","LexIncludeStr")) return FALSE;
      if (k==5)
        return got==0x5859 && LxFrame(2,0,src,"LexFilePop","LexGetChar") &&
          LxFrame(3,0,lx_ptr[1],"LexFilePop","LexGetChar") &&
          LxFrame(4,0,lx_ptr[0],"LexFilePop","LexGetChar");
      return LxFrame(2,0,src,"LexFilePop") &&
        LxFrame(3,0,lx_ptr[1],"LexFilePop") && LxFrame(4,0,lx_ptr[0],"LexFilePop");
    case 6:
      return lx_n==4 && got==0x5959 &&
        LxFrame(0,sizeof(CLexFile),NULL,"MAllocIdent","LexPush") &&
        LxFrame(1,0,lx_ptr[0],"LexPopRestore") &&
        LxFrame(2,sizeof(CLexFile),NULL,"MAllocIdent","LexPush") &&
        LxFrame(3,0,lx_ptr[2],"LexPopNoRestore");
    case 7:
      return lx_n==4 && LxFrame(0,sizeof(CLexFile),NULL,"CAlloc","LexFilePush") &&
        LxFrame(1,0,NULL,"LexFilePop") && LxFrame(2,0,NULL,"LexFilePop") &&
        LxFrame(3,0,lx_ptr[0],"LexFilePop");
    case 8:
      return lx_n==11 && LxFrame(0,sizeof(CLexFile),NULL,"MAllocIdent","LexPush") &&
        LxFrame(1,sizeof(CLexFile),NULL,"MAllocIdent","LexPush") &&
        LxFrame(4,0,lx_ptr[1],"LinkedLstDel","CmpCtrlDel") &&
        LxFrame(5,0,lx_ptr[0],"LinkedLstDel","CmpCtrlDel");
    case 9:
      return lx_n==4 && got && LxFrame(0,16,NULL,"MAllocIdent","LinkedLstCopy") &&
        LxFrame(1,32,NULL,"MAllocIdent","LinkedLstCopy") &&
        LxFrame(2,0,lx_ptr[0],"LinkedLstDel") && LxFrame(3,0,lx_ptr[1],"LinkedLstDel");
  }
  return FALSE;
}

Bool LxStack(I64 k)
{
  I64 sp=GetRSP,got=0;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U8 *tmp=StrNew("X");
  U8 **a=MAlloc(9),**b=MAlloc(25),**lst;
  *a=b;*b=NULL;
  CCmpCtrl *cc=NULL;
  if (k>=3) cc=CmpCtrlNew("YZ",CCF_DONT_FREE_BUF);
  lx_n=0;lx_owner=Fs;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&LxAlloc;
    ext[EXT_HEAPLOG_FREE]=&LxFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (k) {
      case 0: CmpCtrlDel(CmpCtrlNew(tmp)); break;
      case 1: CmpCtrlDel(CmpCtrlNew("Y",CCF_DONT_FREE_BUF,"B:/Root.HC")); break;
      case 2: CmpCtrlDel(CmpCtrlNew(NULL,CCF_PMT)); break;
      case 3: case 4: case 5:
        LexIncludeStr(cc,"B:/More.HC",tmp,k==4);
        if (k==5) {
          got=LexGetChar(cc);
          got=got*256+LexGetChar(cc);
        } else LexFilePop(cc);
        break;
      case 6:
        LexPush(cc);
        got=LexGetChar(cc);
        LexPopRestore(cc);
        got=got*256+LexGetChar(cc);
        LexPush(cc);
        LexPopNoRestore(cc);
        break;
      case 7: LexFilePush(cc); LexFilePop(cc);break;
      case 8:
        LexPush(cc);LexPush(cc);
        CmpCtrlDel(cc);cc=NULL;
        break;
      case 9:
        lst=LinkedLstCopy(a);
        got=lst && lst!=a && *lst && *lst!=b && !**lst;
        LinkedLstDel(lst);
        break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  lx_owner=NULL;
  if (cc) CmpCtrlDel(cc);
  if (k && (k<3 || k>5)) Free(tmp);
  Free(a);Free(b);
  return sp==GetRSP && LxRecords(k,tmp,got);
}

U0 LexHeap()
{
  I64 i,bits=0,stack=0;
  U8 *s=MAlloc(2*STR_LEN+1),*src;
  if (LxCheck("\"cat\";","cat",';',TRUE,0,4)) bits|=1;
  if (LxCheck("\"cat\" \"1234567\" \"bird\" \"duck\";","cat1234567birdduck",
              ';',TRUE,0,4,8,5,5)) bits|=2;
  if (LxCheck("Name;","Name",TK_IDENT,TRUE,5)) bits|=4;
  if (LxCheck("\"cat\"\\\n\"123456\"\\\n\"bird\";","cat123456bird",
              TK_STR,FALSE,0,4,7,5)) bits|=8;
  if (LxCheck("\"x\" ordinary;","x",TK_IDENT,TRUE,9,2)) bits|=16;
  if (LxCheck("\"\" \"a\\0b\" \"\";","a\0b",';',TRUE,0,1,4,1)) bits|=32;
  MemSet(s,'q',2*STR_LEN);
  s[2*STR_LEN]=0;
  src=MStrPrint("\"%s\";",s);
  if (LxCheck(src,s,';',TRUE,0,2*STR_LEN+1)) bits|=64;
  Free(src);
  Free(s);
  for (i=0;i<10;i++)
    if (LxStack(i)) Bts(&stack,i);
  "Lex heap %X %X DONE\n",bits,stack;
}

LexHeap;
