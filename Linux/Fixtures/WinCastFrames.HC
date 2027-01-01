// Record callers in Terry A. Davis's Kernel/KMisc.HC and Adam/WinMgr.HC.
CTask *wc_owner;
I64 wc_n,wc_pc[512][8];
U8 *wc_mem[512],*wc_body;
Bool wc_change;

U0 WcLog(U8 *p,Bool alloc)
{
  I64 i,j;
  if (Fs!=wc_owner) return;
  if (Fs==sys_winmgr_task) {
    if (alloc) {
      if (MSize(p)<MSize(gr.dc2->body) && MSize(p)!=sizeof(CDC)) return;
    } else if (!wc_body || p!=wc_body) return;
  }
  j=wc_n++;
  if (j>=512) return;
  wc_mem[j]=p;
  for (i=0;i<8;i++) wc_pc[j][i]=Caller(i+1);
}

U0 WcAlloc(U8 *p) { WcLog(p,TRUE); }
U0 WcFree(U8 *p) { WcLog(p,FALSE); }

Bool WcPath(I64 j,U8 *path)
{
  CHash *h;
  I64 i,off;
  U8 buf[160];
  if (j>=wc_n || j>=512) return FALSE;
  *buf=0;
  for (i=0;i<8;i++) {
    h=FunSegFind(wc_pc[j][i],&off);
    if (!h || off<=0 || !ChkPtr(h->str)) return FALSE;
    if (!StrCmp(h->str,"WcRun") || !StrCmp(h->str,"WinMgrSleep"))
      return !StrCmp(buf,path);
    if (StrLen(buf)+StrLen(h->str)+2>sizeof(buf)) return FALSE;
    if (i) CatPrint(buf," ");
    CatPrint(buf,"%s",h->str);
  }
  return FALSE;
}

U0 WcDraw(CDC *dc)
{
  MemSet(dc->body,BLUE,dc->width_internal*dc->height);
  if (wc_change) {
    dc->body[31*dc->width_internal+41]=RED;
    dc->body[32*dc->width_internal+42]=YELLOW;
  }
}

I64 WcRun()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*old,*base;
  U8 *draw=gr.fp_final_scrn_update;
  I64 sp=GetRSP,i,bits=0,cut,end;
  CDC *first,*delta;
  CDirEntry *list;
  Bool mute=Mute(FALSE);
  DirMk("B:/WC");
  ScrnCast(TRUE,TRUE,"B:/Before.GR");
  ScrnCast(FALSE);
  old=scrncast.print_fmt;
  wc_n=0;
  wc_owner=Fs;
  ext[EXT_HEAPLOG_MALLOC]=&WcAlloc;
  ext[EXT_HEAPLOG_FREE]=&WcFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ScrnCast(TRUE,TRUE,"B:/After.GR");
  SndRst;
  Mute(TRUE);
  Mute(FALSE);
  Beep(0);
  ScrnCast(FALSE);
  wc_owner=NULL;
  if (wc_n==7 && wc_mem[0]==old && wc_mem[1]==scrncast.print_fmt &&
      WcPath(0,"WcFree Free ScrnCast") && WcPath(1,"WcAlloc MAlloc StrNew AStrNew ScrnCast"))
    bits|=1;
  if (WcPath(2,"WcAlloc MAlloc CAlloc ACAlloc Snd ScrnCast")) bits|=2;
  if (WcPath(3,"WcAlloc MAlloc CAlloc ACAlloc Snd SndRst")) bits|=4;
  if (WcPath(4,"WcAlloc MAlloc CAlloc ACAlloc Snd Mute")) bits|=8;
  if (WcPath(5,"WcAlloc MAlloc CAlloc ACAlloc Snd Beep") &&
      WcPath(6,"WcAlloc MAlloc CAlloc ACAlloc Snd Beep")) bits|=16;

  wc_n=0;
  wc_change=FALSE;
  wc_body=NULL;
  gr.fp_final_scrn_update=&WcDraw;
  wc_owner=sys_winmgr_task;
  ScrnCast(TRUE,FALSE,"B:/WC/%X.GR");
  Refresh(4);
  first=scrncast.dc;
  if (first) {
    wc_body=base=first->body;
    if (first->flags&DCF_ALIAS && first->alias==gr.dc2 && !first->mem_task &&
        base!=gr.dc2->body && base[31*640+41]==BLUE)
      bits|=32;
  }
  cut=wc_n;
  wc_change=TRUE;
  Refresh(4);
  if (first && first==scrncast.dc) {
    wc_body=first->body;
    if (wc_body[31*640+41]==RED && wc_body[32*640+42]==YELLOW) bits|=64;
  }
  end=wc_n;
  ScrnCast(FALSE);
  Refresh(2);
  wc_owner=NULL;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  gr.fp_final_scrn_update=draw;
  Mute(mute);

  if (wc_n<512 && first) {
    for (i=0;i<cut;i++)
      if (wc_mem[i]==base && WcPath(i,"WcAlloc MAlloc MAllocIdent DCCopy"))
        bits|=128;
    for (i=cut;i<end;i++) {
      if (WcPath(i,"WcAlloc MAlloc CAlloc DCNew DCExt DCDiff")) bits|=256;
      if (i+1<end && wc_mem[i]==base && WcPath(i,"WcFree Free") &&
          wc_mem[i+1]==wc_body && WcPath(i+1,"WcAlloc MAlloc MAllocIdent"))
        bits|=512;
    }
    for (i=end;i<wc_n;i++)
      if (wc_mem[i]==wc_body) break;
    if (i==wc_n && !scrncast.dc) bits|=1024;
  }
  list=FilesFind("B:/WC/*.GR",FUF_JUST_FILES);
  if (list && list->next && !list->next->next) {
    delta=GRRead(list->next->full_name);
    if (delta && delta->x0==41 && delta->y0==31 && delta->width==2 &&
        delta->height==2 && delta->body[0]==RED && delta->body[delta->width_internal+1]==YELLOW)
      bits|=2048;
    DCDel(delta);
  }
  DirTreeDel(list);
  if (sp==GetRSP) bits|=4096;
  return bits;
}

// Include the 32-byte boundaries and compare in both directions.
// The byte after the first difference would give the opposite result.
Bool WcCmp()
{
  U8 *a=CAlloc(0x2100),*b=CAlloc(0x2100),*p,*q;
  I64 i,j,k,n;
  Bool ok=TRUE;
  for (k=0;k<8;k++) {
    p=(a(I64)&~0xFFF)+0x2000-32+k;
    q=(b(I64)&~0xFFF)+0x2000-32+(k*3&7);
    for (n=0;n<130;n++) {
      if (MemCmp(p,q,n)) ok=FALSE;
      for (j=0;j<=n;j++) {
        q[j]=0xFF;
        p[j+1]=0x80;
        i=ToBool(j<n);
        if (MemCmp(p,q,n)!=-i || MemCmp(q,p,n)!=i) ok=FALSE;
        q[j]=p[j+1]=0;
      }
    }
  }
  Free(a);
  Free(b);
  return ok;
}

"Win capture %X %d DONE\n",WcRun,WcCmp;
