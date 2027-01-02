// Check GetLink in Terry A. Davis's Adam/DolDoc/DocWidgetWiz.HC.
// Fill the zeroed record when DocForm allocates its document. Keep
// the first two calls and the last sixteen so the form can grow.
CTask *wgl_owner;
I64 wgl_n,wgl_mode,wgl_num;
U8 *wgl_p[18],*wgl_pc[18][6];
I64 wgl_len[18];

I64 WglSlot(I64 j)
{
  if (j<2) return j;
  return 2+(j&15);
}

U0 WglLog(U8 *p,I64 len)
{
  I64 i,j;
  CEdFileLink *e;
  if (Fs==wgl_owner) {
    j=WglSlot(wgl_n++);
    wgl_len[j]=len;
    wgl_p[j]=p;
    for (i=0;i<6;i++) wgl_pc[j][i]=Caller(i+2);
    if (j==1 && wgl_len[0]==sizeof(CEdFileLink)) {
      e=wgl_p[0];
      wgl_num=e->num;
      if (len>0) {
        StrCpy(e->file,"B:/Path.HC");
        StrCpy(e->aux,"Adam");
        StrCpy(e->html_link,"/test");
        e->pop_up=TRUE;
        e->quote=TRUE;
        if (wgl_mode&1) e->num=17;
        if (wgl_mode&2) StrCpy(e->tag,"Label");
        if (wgl_mode&4) e->hide=TRUE;
      }
    }
  }
}

U0 WglAlloc(U8 *p)
{
  I64 *bp=GetRBP;
  bp=*bp;
  WglLog(p,bp[2]);
}

U0 WglFree(U8 *p)
{
  WglLog(p,-1);
}

Bool WglSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j<0 || j>=wgl_n) return FALSE;
  h=FunSegFind(wgl_pc[WglSlot(j)][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool WglString(I64 j,U8 *p,U8 *expected,Bool fmt=FALSE)
{
  I64 k=WglSlot(j);
  if (!p || !expected || j<2 || j>=wgl_n || StrCmp(p,expected) ||
      wgl_len[k]!=StrLen(expected)+1 || wgl_p[k]!=p ||
      !WglSite(j,0,"MAlloc") || !WglSite(j,1,"StrNew")) return FALSE;
  if (fmt)
    return WglSite(j,2,"MStrPrint") && WglSite(j,3,"GetLink") &&
           WglSite(j-1,1,"StrPrintJoin") && WglSite(j+1,1,"MStrPrint") &&
           wgl_p[WglSlot(j-1)]==wgl_p[WglSlot(j+1)];
  return WglSite(j,2,"GetLink") && WglSite(j,3,"WglTry");
}

Bool WglTry(I64 type,I64 m,U8 *label=NULL,U8 *dest=NULL,I64 num=1)
{
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U8 *tag=NULL,*link=NULL,*html=NULL;
  Bool popup=TRUE,quote=TRUE,old=Raw(FALSE);
  I64 j,k,n,sp=GetRSP;
  Bool ok;
  I64 noreg res=-42,err=0;
  wgl_num=-40;
  wgl_mode=m;
  if (LK_FILE<=type<=LK_ADDR || type==LK_PLACE_ANCHOR) {
    if (m&8) TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
    else TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  }
  wgl_owner=Fs;
  wgl_n=0;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&WglAlloc;
    ext[EXT_HEAPLOG_FREE]=&WglFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    res=GetLink(type,&tag,&link,&popup,&quote,&html);
  } catch {
    Fs->catch_except=TRUE;
    err=Fs->except_ch;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  ext[EXT_HEAPLOG_FREE]=f;
  wgl_owner=NULL;
  sp=GetRSP-sp;
  Raw(old);
  n=wgl_n;
  ok=!sp && !err && n>=3 && wgl_len[0]==sizeof(CEdFileLink) &&
     WglSite(0,0,"MAlloc") && WglSite(0,1,"CAlloc") &&
     WglSite(0,2,"GetLink") && WglSite(0,3,"WglTry") &&
     wgl_num==num && WglSite(n-2,0,"Free") && WglSite(n-2,1,"GetLink") &&
     wgl_p[WglSlot(n-2)]==wgl_p[0] && WglSite(n-1,1,"SysUntry");
  if (!dest && !(m&8))
    ok=ok && !res && n==3 && !tag && !link && !html && !popup && !quote;
  else {
    ok=ok && popup && quote && WglSite(1,2,"DocNew") &&
       WglSite(1,3,"DocForm") && WglSite(1,4,"GetLink") &&
       WglSite(1,5,"WglTry") && WglString(n-3,html,"/test");
    if (m&8)
      ok=ok && !res && !tag && !link;
    else {
      j=n-5;
      k=n-7;
      if (type==LK_PLACE_ANCHOR) {
        j=n-4;
        k=n-5;
      }
      if ((type==LK_ADDR && m==1) || (type==LK_BIBLE_FIND && !m)) k--;
      ok=ok && res==1 && WglString(j,link,dest,type!=LK_PLACE_ANCHOR) &&
         WglString(k,tag,label,k==n-8);
    }
  }
  Free(tag);
  Free(link);
  Free(html);
  return ok;
}

U0 WidgetLinks()
{
  I64 bits=0;
  if (WglTry(-1,0,,,0)) Bts(&bits,0);
  if (WglTry(LK_DOC,0)) Bts(&bits,1);
  if (WglTry(LK_FILE,0,"B:/Path.HC","FI:B:/Path.HC")) Bts(&bits,2);
  if (WglTry(LK_FILE_ANCHOR,0,"Adam","FA:B:/Path.HC,Adam")) Bts(&bits,3);
  if (WglTry(LK_FILE_FIND,0,"Adam","FF:B:/Path.HC,Adam")) Bts(&bits,4);
  if (WglTry(LK_FILE_LINE,0,"B:/Path.HC","FL:B:/Path.HC,1")) Bts(&bits,5);
  if (WglTry(LK_MAN_PAGE,0,"Adam","MN:Adam")) Bts(&bits,6);
  if (WglTry(LK_PLAIN,0,"B:/Path.HC","PI:B:/Path.HC")) Bts(&bits,7);
  if (WglTry(LK_PLAIN_FIND,0,"Adam","PF:B:/Path.HC,Adam")) Bts(&bits,8);
  if (WglTry(LK_PLAIN_LINE,0,"B:/Path.HC","PL:B:/Path.HC,1")) Bts(&bits,9);
  if (WglTry(LK_BIBLE_FIND,0,"Genesis,Adam","BF:Genesis,Adam")) Bts(&bits,10);
  if (WglTry(LK_DEF,0,"Adam","DN:Adam",-1)) Bts(&bits,11);
  if (WglTry(LK_HELP_INDEX,0,"Adam","HI:Adam")) Bts(&bits,12);
  if (WglTry(LK_ADDR,0,"Adam","AD:Adam",64)) Bts(&bits,13);
  if (WglTry(LK_PLACE_ANCHOR,0,"Adam","Adam")) Bts(&bits,14);
  if (WglTry(LK_FILE,8)) Bts(&bits,15);
  if (WglTry(LK_FILE_FIND,1,"Adam","FF:B:/Path.HC,Adam:17")) Bts(&bits,16);
  if (WglTry(LK_PLAIN_FIND,1,"Adam","PF:B:/Path.HC,Adam:17")) Bts(&bits,17);
  if (WglTry(LK_DEF,1,"Adam","DN:Adam,17",-1)) Bts(&bits,18);
  if (WglTry(LK_ADDR,1,"Adam,17","AD:Adam,17",64)) Bts(&bits,19);
  if (WglTry(LK_ADDR,3,"Label","AD:Adam,17",64)) Bts(&bits,20);
  if (WglTry(LK_BIBLE_FIND,2,"Label","BF:Genesis,Adam")) Bts(&bits,21);
  if (WglTry(LK_PLACE_ANCHOR,4,"","Adam")) Bts(&bits,22);
  if (WglTry(LK_PLACE_ANCHOR,6,"Label","Adam")) Bts(&bits,23);
  "\nWidget links %X DONE\n",bits;
}

WidgetLinks;
