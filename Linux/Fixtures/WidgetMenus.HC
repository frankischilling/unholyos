// Exercise the menus and inserted text in Terry A. Davis's
// Adam/DolDoc/DocWidgetWiz.HC. The menu and the form run in different tasks.
CTask *wgm_owner;
U8 *wgm_label,wgm_out[256],*wgm_pc[6];
I64 wgm_n,wgm_calls,wgm_fill;
CEdFileLink *wgm_e;
Bool wgm_got;

U0 WgmChoose(CTask *owner)
{
  CTask *p;
  CDoc *doc;
  I64 i;
  for (i=0;i<500;i++) {
    p=owner->popup_task;
    if (TaskValidate(p) && Bt(&p->task_flags,TASKf_AWAITING_MSG) &&
        (doc=DocDisplay(p)) && doc->desc=='Menu') {
      if (wgm_label && DocFind(doc,I64_MIN,wgm_label)) {
        wgm_got=TRUE;
        TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SPACE,0,0);
        if (wgm_fill) {
          for (i=0;i<500;i++) {
            if (Bt(&owner->task_flags,TASKf_AWAITING_MSG) &&
                (doc=DocDisplay(owner)) && doc->desc=='Form') {
              TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
              return;
            }
            Sleep(10);
          }
          TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
        }
      } else {
        TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
      }
      return;
    }
    Sleep(10);
  }
  if (TaskValidate(p)) TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
}

U0 WgmNew(U8 *p)
{
  I64 i,*bp=GetRBP;
  if (Fs!=wgm_owner) return;
  bp=*bp;
  if (!wgm_n++)
    for (i=0;i<6;i++) wgm_pc[i]=Caller(i+1);
  if (wgm_e) {
    StrCpy(wgm_e->file,"B:/File.HC");
    StrCpy(wgm_e->aux,"Pos");
    if (wgm_fill!=1) {
      wgm_e->pop_up=wgm_e->quote=TRUE;
      StrCpy(wgm_e->html_link,"/test");
    }
    wgm_e=NULL;
  }
  if (wgm_fill && bp[2]==sizeof(CEdFileLink)) {
    wgm_e=p;
    wgm_calls++;
  }
}

Bool WgmKey(I64,I64)
{
  return FALSE;
}

Bool WgmString(U8 *s)
{
  if (Fs!=wgm_owner) return FALSE;
  if (StrLen(s)<sizeof(wgm_out)) StrCpy(wgm_out,s);
  else *wgm_out=0;
  return TRUE;
}

Bool WgmSite(I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(wgm_pc[i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool WgmTry(I64 m,U8 *menu,U8 *label=NULL,I64 value=DOCM_CANCEL,
            I64 fill=0,U8 *text="")
{
  I64 sp;
  I64 noreg res=-42,err=0;
  Bool old=Raw(FALSE),pu=TRUE;
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*html=NULL,*st=NULL;
  CKeyDevEntry *hook=KeyDevAdd(&WgmKey,&WgmString,0x1321,TRUE);
  CTask *w;
  Bool ok;
  wgm_owner=Fs;
  *wgm_out=0;
  wgm_n=wgm_calls=0;
  wgm_label=label;
  wgm_fill=fill;
  wgm_e=NULL;
  wgm_got=FALSE;
  if (!(w=Spawn(&WgmChoose,Fs,"Choose",,Fs))) {
    KeyDevRem(hook);
    wgm_owner=NULL;
    Raw(old);
    return FALSE;
  }
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&WgmNew;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (m) {
      case 0: res=PopUpLinkType(TRUE); break;
      case 1: res=PopUpLinkType(FALSE); break;
      case 2: res=PopUpColorType; break;
      case 3: res=PopUpPageSettingType; break;
      case 4: res=PopUpWidgetType; break;
      case 5: res=PopUpSpriteType; break;
      case 6: EdInsLink; break;
      case 7: st=EdSpriteLink(&pu,&html); break;
      case 8: EdInsWidgetWiz; break;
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
  wgm_owner=NULL;
  Raw(old);
  ok=!err && !sp && wgm_n && wgm_calls==(fill!=0) && !wgm_e &&
     wgm_got==(label!=NULL && value!=DOCM_CANCEL) &&
     WgmSite(0,"MAlloc") && WgmSite(1,"CAlloc") &&
     WgmSite(2,"DocNew") && WgmSite(3,menu) && !StrCmp(wgm_out,text);
  if (m<6)
    ok=ok && res==value && WgmSite(4,"WgmTry");
  else {
    ok=ok && WgmSite(5,"WgmTry");
    if (m==6) ok=ok && WgmSite(4,"EdInsLink");
    if (m==7) {
      ok=ok && WgmSite(4,"EdSpriteLink") && pu;
      if (fill)
        ok=ok && st && !StrCmp(st,"\"B:/File.HC\",A=\"FI:B:/File.HC\"") &&
           html && !StrCmp(html,"/test");
      else
        ok=ok && !html && !st;
    }
    if (m==8) ok=ok && WgmSite(4,"EdInsWidgetWiz");
  }
  Free(st);
  Free(html);
  return ok;
}

U0 WgmRun(I64 *result)
{
  I64 bits=0;
  U8 *lk="PopUpLinkType",*widget="PopUpWidgetType",*sprite="PopUpSpriteType",
     *page="PopUpPageSettingType",*color="PopUpColorType";
  if (WgmTry(0,lk)) Bts(&bits,0);
  if (WgmTry(1,lk)) Bts(&bits,1);
  if (WgmTry(2,color)) Bts(&bits,2);
  if (WgmTry(3,page)) Bts(&bits,3);
  if (WgmTry(4,widget)) Bts(&bits,4);
  if (WgmTry(5,sprite)) Bts(&bits,5);
  if (WgmTry(6,lk)) Bts(&bits,6);
  if (WgmTry(7,lk)) Bts(&bits,7);
  if (WgmTry(8,widget)) Bts(&bits,8);
  if (WgmTry(0,lk,"Place Anchor",LK_PLACE_ANCHOR)) Bts(&bits,9);
  if (WgmTry(1,lk,"Place Anchor")) Bts(&bits,10);
  if (WgmTry(2,color,"Background",DOCT_BACKGROUND)) Bts(&bits,11);
  if (WgmTry(3,page,"Page Footer",DOCT_FOOTER)) Bts(&bits,12);
  if (WgmTry(4,widget,"Check Box",DOCT_CHECK_BOX)) Bts(&bits,13);
  if (WgmTry(5,sprite,"Sprite Link",EST_SPRITE_LINK)) Bts(&bits,14);
  if (WgmTry(6,lk,"To file",LK_FILE,1,
             "$$LK,\"B:/File.HC\",A=\"FI:B:/File.HC\"$$")) Bts(&bits,15);
  if (WgmTry(6,lk,"To file",LK_FILE,2,
             "\\dLK+PU,\\\"B:/File.HC\\\",A=\\\"FI:B:/File.HC\\\",HTML=\\\"/test\\\"\\d"))
    Bts(&bits,16);
  if (WgmTry(6,lk,"Place Anchor",LK_PLACE_ANCHOR,1,
             "$$AN,\"Pos\",A=\"Pos\"$$")) Bts(&bits,17);
  if (WgmTry(7,lk,"To file",LK_FILE,2)) Bts(&bits,18);
  if (WgmTry(8,widget,"Syntax Highlight ON",WIZ_HIGHLIGHT_ON,0,
             "$$HL,1$$")) Bts(&bits,19);
  if (WgmTry(8,widget,"Syntax Highlight OFF",WIZ_HIGHLIGHT_OFF,0,
             "$$HL,0$$")) Bts(&bits,20);
  *result=bits;
}

U0 WidgetMenus()
{
  I64 bits=0;
  CTask *worker;
  if (Fs==adam_task) {
    // Keep Adam available for the menu task during startup.
    worker=Spawn(&WgmRun,&bits,"Widget menus",-1,Fs);
    while (TaskValidate(worker)) {
      LBts(&Fs->task_flags,TASKf_IDLE);
      Yield;
      LBtr(&Fs->task_flags,TASKf_IDLE);
      JobsHndlr(GetRFlags);
    }
  } else
    WgmRun(&bits);
  "\nWidget menus %X DONE\n",bits;
}

WidgetMenus;
