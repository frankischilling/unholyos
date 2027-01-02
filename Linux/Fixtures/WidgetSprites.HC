// Exercise EdSprite in Terry A. Davis's Adam/DolDoc/DocWidgetWiz.HC.
CTask *wsp_owner;
U8 *wsp_first,*wsp_next,*wsp_record,*wsp_pc[4][6],wsp_out[256];
I64 wsp_n,wsp_m,wsp_mode,wsp_stage,wsp_fill,wsp_init,wsp_len[4],wsp_seen,wsp_from;

U0 WspSelect(CTask *owner)
{
  I64 i;
  CTask *p,*prev=NULL;
  CDoc *d;
  U8 *label=wsp_first;
  for (i=0;i<1000;i++) {
    p=owner->popup_task;
    if (wsp_stage==1 && wsp_m && wsp_m!=3 || wsp_stage==2 && wsp_m==3) {
      if (Bt(&owner->task_flags,TASKf_AWAITING_MSG) &&
          (d=DocDisplay(owner)) && d->desc=='Form') {
        if (wsp_mode&8)
          TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
        else
          TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
        wsp_stage++;
        return;
      }
    } else if (TaskValidate(p) && Bt(&p->task_flags,TASKf_AWAITING_MSG) &&
               (d=DocDisplay(p)) && d->desc=='Menu' &&
               (!prev || p!=prev || DocFind(d,I64_MIN,"To file"))) {
      if (label && DocFind(d,I64_MIN,label)) {
        wsp_stage++;
        TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SPACE,0,0);
        if (!wsp_m) return;
        prev=p;
        label=wsp_next;
      } else {
        TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
        if (label) wsp_stage=-1;
        return;
      }
    }
    Sleep(10);
  }
  wsp_stage=-2;
  if (TaskValidate(p))
    TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
  else
    TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
}

U0 WspNew(U8 *p)
{
  I64 i,j=wsp_n,*bp=GetRBP;
  CEdMacroSprite *e;
  CEdFileLink *f;
  CEdBin *b;
  if (Fs!=wsp_owner) return;
  bp=*bp;
  wsp_n++;
  // CAlloc clears the record after its heap callback. Fill it on the next allocation.
  if (wsp_record) {
    if (wsp_m==1 || wsp_m==2) {
      e=wsp_record;
      wsp_init=e->escape+2*e->is_in_str+4*e->popup;
      StrCpy(e->tag,"Rock 50%\"\d");
      if (wsp_m==1) {
        StrCpy(e->exp,"\"A%02d\";\\B");
        if (wsp_mode&1) e->popup=e->is_in_str=TRUE;
      } else StrCpy(e->exp,"23%7");
      if (wsp_mode&2) e->escape=FALSE;
    } else if (wsp_m==3) {
      f=wsp_record;
      StrCpy(f->file,"B:/Test%.HC");
      f->pop_up=TRUE;
      StrCpy(f->html_link,"/test%25");
    } else if (wsp_m==4) {
      b=wsp_record; wsp_init=b->bin_num;
      StrCpy(b->bin_ptr_link_file,"B:/Test%.HC");
      if (wsp_mode&1) StrCpy(b->bin_ptr_link_tag,"S%");
    }
    wsp_fill++;
    wsp_record=NULL;
  }
  if (wsp_stage && !wsp_seen && bp[2]==sizeof(CEdMacroSprite)) {
    wsp_seen++;
    wsp_from=j;
    if (wsp_m==1 || wsp_m==2) wsp_record=p;
  }
  if (wsp_stage && !wsp_fill &&
      (wsp_m==3 && bp[2]==sizeof(CEdFileLink) || wsp_m==4 && bp[2]==sizeof(CEdBin)))
    wsp_record=p;
  if (wsp_seen && j-wsp_from<4) {
    j-=wsp_from;
    wsp_len[j]=bp[2];
    for (i=0;i<6;i++) wsp_pc[j][i]=Caller(i+1);
  }
}

Bool WspSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (!wsp_len[j]) return FALSE;
  h=FunSegFind(wsp_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool WspKey(I64,I64)
{
  return FALSE;
}

Bool WspString(U8 *s)
{
  if (Fs!=wsp_owner) return FALSE;
  if (StrLen(s)<sizeof(wsp_out)) StrCpy(wsp_out,s);
  return TRUE;
}

Bool WspTry(I64 m,U8 *first,I64 mode=0,U8 *expected=NULL)
{
  I64 i,sp,stage=1;
  I64 noreg err=0;
  Bool ok,old=Raw(FALSE);
  U8 *str=NULL,*a=ext[EXT_HEAPLOG_MALLOC];
  CKeyDevEntry *hook=KeyDevAdd(&WspKey,&WspString,0x1321,TRUE);
  CTask *w;
  wsp_seen=wsp_n=wsp_stage=wsp_fill=wsp_init=0;
  wsp_record=NULL;
  wsp_owner=Fs;
  wsp_first=first;
  wsp_next="To file";
  wsp_m=m;
  wsp_mode=mode;
  *wsp_out=0;
  for (i=0;i<4;i++) wsp_len[i]=0;
  if (!(w=Spawn(&WspSelect,Fs,"Choose",,Fs))) {
    KeyDevRem(hook);
    wsp_owner=NULL;
    Raw(old);
    return FALSE;
  }
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&WspNew;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    str=EdSprite(37);
  } catch {
    Fs->catch_except=TRUE;
    err=Fs->except_ch;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  sp=GetRSP-sp;
  while (TaskValidate(w)) Yield;
  KeyDevRem(hook);
  wsp_owner=NULL;
  Raw(old);
  if (m) stage++;
  if (m==3) stage++;
  ok=!sp && !err && wsp_stage==stage && wsp_seen==1 && wsp_fill==!!m &&
     WspSite(0,0,"MAlloc") && WspSite(0,1,"CAlloc") && WspSite(0,2,"EdSprite") &&
     WspSite(0,3,"WspTry");
  if (m==4)
    ok=ok && wsp_init==36 && !str && !StrCmp(wsp_out,expected) &&
       WspSite(1,2,"EdInsBin") && WspSite(1,3,"EdSprite");
  else {
    if (expected)
      ok=ok && str && !StrCmp(str,expected);
    else
      ok=ok && !str;
    ok=ok && !*wsp_out;
    if (!m && expected)
      ok=ok && WspSite(1,2,"MStrPrint") && WspSite(1,3,"EdSprite") &&
         WspSite(3,2,"MStrPrint") && WspSite(3,3,"EdSprite");
    if (m==1 || m==2)
      ok=ok && wsp_init==1 && WspSite(1,3,"DocForm") && WspSite(1,4,"EdSprite");
    if (m==3)
      ok=ok && WspSite(1,3,"PopUpLinkType") && WspSite(1,4,"EdSpriteLink") &&
         WspSite(1,5,"EdSprite");
  }
  Free(str);
  return ok;
}

U0 WspRun(I64 *result)
{
  I64 bits=0;
  if (WspTry(0,"Make Sprite",,"$$SP,\"<37>\",BI=37$$")) Bts(&bits,0);
  if (WspTry(0,"Abort")) Bts(&bits,1);
  if (WspTry(1,"Sprite Macro",,
      "$$SP+UL+X,\"Rock 50%\\\"\\d\",LM=\"\\\"A%02d\\\";\\\\B\",BI=37$$")) Bts(&bits,2);
  if (WspTry(1,"Sprite Macro",1,
      "$$SP+UL+LIS+PU+X,\"Rock 50%\\\"\\d\",LM=\"\\\"A%02d\\\";\\\\B\",BI=37$$")) Bts(&bits,3);
  if (WspTry(1,"Sprite Macro",3,
      "$$SP+UL+LIS+PU,\"Rock 50%\\\"\\d\",LM=\"\\\"A%02d\\\";\\\\B\",BI=37$$")) Bts(&bits,4);
  if (WspTry(1,"Sprite Macro",8)) Bts(&bits,5);
  if (WspTry(2,"Sprite Menu Item",,
      "$$SP+X,\"Rock 50%\\\"\\d\",LE=23%7,BI=37$$")) Bts(&bits,6);
  if (WspTry(2,"Sprite Menu Item",2,
      "$$SP,\"Rock 50%\\\"\\d\",LE=23%7,BI=37$$")) Bts(&bits,7);
  if (WspTry(2,"Sprite Menu Item",8)) Bts(&bits,8);
  if (WspTry(3,"Sprite Link",,
      "$$SP+L+PU,\"B:/Test%.HC\",A=\"FI:B:/Test%.HC\",HTML=\"/test%25\",BI=37$$")) Bts(&bits,9);
  if (WspTry(3,"Sprite Link",8)) Bts(&bits,10);
  if (WspTry(4,"Ptr to Sprite",,
      "$$IB,\"<36>\",BI=36,BP=\"B:/Test%.HC,1\"$$")) Bts(&bits,11);
  if (WspTry(4,"Duplicate Sprite",1,
      "$$SP,\"<36>\",BI=36,BP=\"B:/Test%.HC,S%\"$$")) Bts(&bits,12);
  if (WspTry(4,"Sprite Size",,
      "$$IS,\"<36>\",BI=36,BP=\"B:/Test%.HC,1\"$$")) Bts(&bits,13);
  if (WspTry(4,"Sprite Size",8,"")) Bts(&bits,14);
  *result=bits;
}

U0 WidgetSprites()
{
  I64 bits=0;
  CTask *worker;
  if (Fs==adam_task) {
    worker=Spawn(&WspRun,&bits,"Widget sprites",-1,Fs);
    while (TaskValidate(worker)) {
      LBts(&Fs->task_flags,TASKf_IDLE);
      Yield;
      LBtr(&Fs->task_flags,TASKf_IDLE);
      JobsHndlr(GetRFlags);
    }
  } else
    WspRun(&bits);
  "\nWidget sprites %X DONE\n",bits;
}

WidgetSprites;
