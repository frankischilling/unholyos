// Check the menu choices in Terry A. Davis's Adam/DolDoc/DocGr.HC
// and the resulting commands in Adam/DolDoc/DocWidgetWiz.HC.
CTask *wpi_owner;
U8 *wpi_first,*wpi_next,*wpi_record,*wpi_pc[4][7],wpi_out[256];
I64 wpi_n,wpi_m,wpi_mode,wpi_stage,wpi_fill,wpi_init,wpi_len[4];

U0 WpiSelect(CTask *owner)
{
  I64 i;
  CTask *p,*prev=NULL;
  CDoc *d;
  U8 *label=wpi_first;
  for (i=0;i<1000;i++) {
    p=owner->popup_task;
    if (wpi_stage==1 && wpi_m!=0) {
      if (Bt(&owner->task_flags,TASKf_AWAITING_MSG) &&
          (d=DocDisplay(owner)) && d->desc=='Form') {
        if (wpi_mode&8)
          TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
        else
          TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
        wpi_stage=2;
        return;
      }
    } else if (TaskValidate(p) && Bt(&p->task_flags,TASKf_AWAITING_MSG) &&
               (d=DocDisplay(p)) && d->desc=='Menu' &&
               (!prev || p!=prev || DocFind(d,I64_MIN,"DEFAULT"))) {
      if (label && DocFind(d,I64_MIN,label)) {
        TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SPACE,0,0);
        wpi_stage++;
        if (wpi_stage==2 || wpi_m>=3) return;
        prev=p;
        label=wpi_next;
      } else {
        TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
        if (label) wpi_stage=-1;
        return;
      }
    }
    Sleep(10);
  }
  wpi_stage=-2;
  if (TaskValidate(p))
    TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
  else
    TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
}

U0 WpiNew(U8 *p)
{
  I64 i,j=wpi_n,*bp=GetRBP;
  CEdDataNum *e;
  CEdPageSetting1 *s;
  if (Fs!=wpi_owner) return;
  bp=*bp;
  wpi_n++;
  if (wpi_record) {
    if (wpi_m==1) {
      s=wpi_record;
      if (wpi_mode&1) StrCpy(s->val,"5");
      if (wpi_mode&2) s->winrel=TRUE;
    } else if (wpi_m==2) {
      e=wpi_record;
      wpi_init=e->len*2+e->term;
      StrCpy(e->fmt_str,"Value:%d");
      if (wpi_mode&1) {
        e->term=FALSE;
        e->refresh=e->update=TRUE;
        e->len=24;
      }
      if (wpi_mode&2) e->remalloc=TRUE;
    }
    wpi_fill++;
    wpi_record=NULL;
  }
  if (wpi_m==1 && !wpi_fill && bp[2]==sizeof(CEdPageSetting1)) {
    wpi_record=p;
    j=2;
  } else if (wpi_m==2 && !j && bp[2]==sizeof(CEdDataNum))
    wpi_record=p;
  if (j<4) {
    wpi_len[j]=bp[2];
    for (i=0;i<7;i++) wpi_pc[j][i]=Caller(i+1);
  }
}

Bool WpiSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (!wpi_len[j]) return FALSE;
  h=FunSegFind(wpi_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool WpiKey(I64,I64)
{
  return FALSE;
}

Bool WpiString(U8 *s)
{
  if (Fs!=wpi_owner) return FALSE;
  if (StrLen(s)<sizeof(wpi_out)) StrCpy(wpi_out,s);
  return TRUE;
}

Bool WpiTry(I64 m,U8 *first=NULL,I64 mode=0,U8 *next=NULL,U8 *text="",I64 value=-42)
{
  I64 i,sp,stage=0;
  Bool ok;
  I64 noreg err=0,res=-42;
  Bool old=Raw(FALSE);
  U8 *a=ext[EXT_HEAPLOG_MALLOC];
  CKeyDevEntry *hook=KeyDevAdd(&WpiKey,&WpiString,0x1321,TRUE);
  CTask *w;
  wpi_n=wpi_stage=wpi_fill=wpi_init=0;
  wpi_record=NULL;
  wpi_owner=Fs;
  wpi_first=first;
  wpi_next=next;
  wpi_m=m;
  wpi_mode=mode;
  *wpi_out=0;
  for (i=0;i<4;i++) wpi_len[i]=0;
  if (!(w=Spawn(&WpiSelect,Fs,"Choose",,Fs))) {
    KeyDevRem(hook);
    wpi_owner=NULL;
    Raw(old);
    return FALSE;
  }
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&WpiNew;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (m) {
      case 0: EdInsColor; break;
      case 1: EdInsPageSetting; break;
      case 2: EdInsData; break;
      case 3: res=PopUpColor("Pick\n",mode&1,mode&2); break;
      case 4: res=PopUpColorLighting("Side\n"); break;
    }
  } catch {
    Fs->catch_except=TRUE;
    err=Fs->except_ch;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  sp=GetRSP-sp;
  while (TaskValidate(w)) Yield;
  KeyDevRem(hook);
  wpi_owner=NULL;
  Raw(old);
  if (first) {
    stage=1;
    if (m==1 || m==2 || next) stage++;
  }
  ok=!err && !sp && wpi_stage==stage && res==value && !StrCmp(wpi_out,text) &&
     WpiSite(0,0,"MAlloc") && WpiSite(0,1,"CAlloc");
  if (m!=2) ok=ok && WpiSite(0,2,"DocNew");
  switch (m) {
    case 0:
      return ok && WpiSite(0,3,"PopUpColorType") && WpiSite(0,4,"EdInsColor") &&
             WpiSite(0,5,"WpiTry");
    case 1:
      return ok && WpiSite(0,3,"PopUpPageSettingType") &&
             WpiSite(0,4,"EdInsPageSetting") && WpiSite(2,2,"EdInsPageSetting") &&
             WpiSite(2,3,"WpiTry") && wpi_len[2]==sizeof(CEdPageSetting1);
    case 2:
      return ok && wpi_init==2*DOCE_LEN_DFT+1 && WpiSite(0,2,"EdInsData") &&
             WpiSite(0,3,"WpiTry") && WpiSite(1,3,"PopUpPickLst") &&
             WpiSite(1,4,"PopUpPickDefineSub") && WpiSite(1,5,"EdInsData");
    case 3:
      return ok && WpiSite(0,3,"PopUpColor") && WpiSite(0,4,"WpiTry") &&
             WpiSite(3,2,"DocPrint") && WpiSite(3,3,"PopUpColor");
    case 4:
      return ok && WpiSite(0,3,"PopUpColorLighting") && WpiSite(0,4,"WpiTry") &&
             WpiSite(3,2,"DocPrint") && WpiSite(3,3,"PopUpColorLighting");
  }
  return FALSE;
}

U0 WpiRun(I64 *result)
{
  I64 bits=0;
  if (WpiTry(0)) Bts(&bits,0);
  if (WpiTry(0,"Background")) Bts(&bits,1);
  if (WpiTry(0,"Foreground",0,"DEFAULT","$$FG$$")) Bts(&bits,2);
  if (WpiTry(0,"Background",0,"__BLUE    __","$$BG,1$$")) Bts(&bits,3);
  if (WpiTry(1)) Bts(&bits,4);
  if (WpiTry(1,"Page Header",,,"$$HD$$")) Bts(&bits,5);
  if (WpiTry(1,"Page Footer",1,,"$$FO,5$$")) Bts(&bits,6);
  if (WpiTry(1,"Left Margin",2,,"$$LM$$")) Bts(&bits,7);
  if (WpiTry(1,"Right Margin",2,,"$$RM+WR,0$$")) Bts(&bits,8);
  if (WpiTry(1,"Page Length",3,,"$$PL+WR,5$$")) Bts(&bits,9);
  if (WpiTry(1,"Page Length",8)) Bts(&bits,10);
  if (WpiTry(2)) Bts(&bits,11);
  if (WpiTry(2,"I64",,,"$$$$DA,A=\\\"Value:%d\\\"$$$$")) Bts(&bits,12);
  if (WpiTry(2,"U8",1,,"$$$$DA-TRM+RD+UD,LEN=24,RT=U8,A=\\\"Value:%d\\\"$$$$")) Bts(&bits,13);
  if (WpiTry(2,"F64",1,,"$$$$DA-TRM+RD+UD,LEN=24,RT=F64,A=\\\"Value:%d\\\"$$$$")) Bts(&bits,14);
  if (WpiTry(2,"String",,,"$$$$DA-P,A=\\\"Value:%d\\\"$$$$")) Bts(&bits,15);
  if (WpiTry(2,"String",3,,"$$$$DA+M+RD+UD,A=\\\"Value:%d\\\"$$$$")) Bts(&bits,16);
  if (WpiTry(2,"String",11)) Bts(&bits,17);
  if (WpiTry(3,"TRANSPARENT",3,,,TRANSPARENT)) Bts(&bits,18);
  if (WpiTry(3,"DEFAULT",3,,,DOC_DFT)) Bts(&bits,19);
  if (WpiTry(3,"__BLUE    __",0,,,BLUE)) Bts(&bits,20);
  if (WpiTry(4,,,,,DOCM_CANCEL)) Bts(&bits,21);
  if (WpiTry(4,"__BLUE               __",,,,BLUE)) Bts(&bits,22);
  if (WpiTry(4,"__WHITE              __",,,,ROPF_HALF_RANGE_COLOR+WHITE)) Bts(&bits,23);
  *result=bits;
}

U0 WidgetSettings()
{
  I64 bits=0;
  CTask *worker;
  if (Fs==adam_task) {
    worker=Spawn(&WpiRun,&bits,"Widget settings",-1,Fs);
    while (TaskValidate(worker)) {
      LBts(&Fs->task_flags,TASKf_IDLE);
      Yield;
      LBtr(&Fs->task_flags,TASKf_IDLE);
      JobsHndlr(GetRFlags);
    }
  } else
    WpiRun(&bits);
  "\nWidget settings %X DONE\n",bits;
}

WidgetSettings;
