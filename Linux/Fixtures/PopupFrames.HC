// Follow the menu and input callers in Terry A. Davis's Adam/DolDoc/DocPopUp.HC.
// In particular, assigning a canceled PopUpNoYes to an I64 must give zero.
CTask *puf_owner;
I64 puf_n,puf_pc[512][7],puf_mode,puf_replies;

U8 *PufReply(I64 flags)
{
  I64 expected=0;
  if (puf_mode==12) expected=GSF_WITH_NEW_LINE;
  if (Fs->parent_task!=puf_owner || flags!=expected)
    puf_replies=-100;
  puf_replies++;
  return StrNew("");
}

U0 PufKey(CTask *owner)
{
  I64 i;
  CTask *p;
  for (i=0;i<1000;i++) {
    p=owner->popup_task;
    if (TaskValidate(p) && p->display_doc &&
        p->display_doc->desc=='Menu' &&
        Bt(&p->task_flags,TASKf_AWAITING_MSG)) {
      TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
      return;
    }
    Sleep(10);
  }
  if (TaskValidate(p))
    TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
}

U0 PufRecord(U8 *p)
{
  I64 i,j;
  no_warn p;
  if (Fs==puf_owner && puf_n<512) {
    j=puf_n++;
    for (i=0;i<7;i++) puf_pc[j][i]=Caller(i+1);
  }
}

Bool PufSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j<0 || j>=puf_n) return FALSE;
  h=FunSegFind(puf_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool PufTry(I64 m,U8 *fun,U8 *outer="PufTry",I64 expected=DOCM_CANCEL)
{
  U8 *olda=ext[EXT_HEAPLOG_MALLOC],*oldf=ext[EXT_HEAPLOG_FREE],*st;
  I64 noreg err=0,res=0;
  I64 j,sp,old_get=fp_getstr2;
  CTask *w=NULL;
  puf_mode=m;
  puf_replies=0;
  if (10<=m<=12)
    fp_getstr2=&PufReply;
  else if (!(w=Spawn(&PufKey,Fs,"Pick",,Fs))) return FALSE;
  puf_n=0;
  puf_owner=Fs;
  sp=GetRSP;
  ext[EXT_HEAPLOG_MALLOC]=&PufRecord;
  ext[EXT_HEAPLOG_FREE]=&PufRecord;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  try {
    switch (m) {
      case 0: res=PopUpRangeI64(2,4,2,"$$RED$$Choice\n","End\n"); break;
      case 1: res=PopUpRangeF64(1.0,1.2,0.25,,"Choose\n","End\n")(I64); break;
      case 2: res=PopUpRangeF64Exp(0.5,1.0,2.0,"%.2f")(I64); break;
      case 3: res=PopUpRangeF64Log(1.0,2.0,2)(I64); break;
      case 4: res=PopUpPickLst("Alpha\0@Beta\0"); break;
      case 5: res=PopUp1("Hello",33,"Yes?\n","End\n"); break;
      case 6: res=PopUp2("Y",1,"N",2); break;
      case 7: res=PopUpOk("Okay?\n"); break;
      case 8: res=PopUpNoYes; break;
      case 9: res=PopUpCancelOk; break;
      case 10: res=PopUpGetI64("Pick (%d)",22); break;
      case 11: res=PopUpGetF64("Pick (%f)",1.25)(I64); break;
      case 12: st=PopUpGetStr("Input\n"); res=StrLen(st); Free(st); break;
      case 13: res=PopUpPickDefineSub("PUF_CHOICES"); break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=olda;
  ext[EXT_HEAPLOG_FREE]=oldf;
  fp_getstr2=old_get;
  puf_owner=NULL;
  sp=GetRSP-sp;
  while (w && TaskValidate(w)) Yield;
  if (err || sp || res!=expected || Fs->popup_task || puf_n>=512)
    return FALSE;
  if (!PufSite(1,3,fun) || !PufSite(1,4,outer)) return FALSE;
  if (10<=m<=12)
    return puf_replies==1 && PufSite(1,2,"MStrPrint") && PufSite(4,3,"PopUp") &&
           PufSite(4,4,fun) && PufSite(15,0,"Free") && PufSite(15,1,fun);
  if (!PufSite(1,2,"DocNew") || !PufSite(4,2,"DocPrint") ||
      !PufSite(4,3,fun) || !PufSite(puf_n-2,1,"DocDel") ||
      !PufSite(puf_n-2,2,fun)) return FALSE;
  for (j=puf_n-3;j>=5;j--)
    if (PufSite(j,2,"PopUpPrint") && PufSite(j,3,"PopUpMenu") &&
        PufSite(j,4,fun) && PufSite(j,5,outer)) return TRUE;
  return FALSE;
}

U0 PufAll()
{
  I64 bits=0;
  DefineLstLoad("PUF_CHOICES","First\0Second\0");
  if (PufTry(0,"PopUpRangeI64")) bits|=1;
  if (PufTry(1,"PopUpRangeF64")) bits|=2;
  if (PufTry(2,"PopUpRangeF64Exp")) bits|=4;
  if (PufTry(3,"PopUpRangeF64Exp","PopUpRangeF64Log")) bits|=8;
  if (PufTry(4,"PopUpPickLst")) bits|=16;
  if (PufTry(5,"PopUp1")) bits|=32;
  if (PufTry(6,"PopUp2")) bits|=64;
  if (PufTry(7,"PopUp1","PopUpOk",0)) bits|=128;
  if (PufTry(8,"PopUp2","PopUpNoYes",0)) bits|=256;
  if (PufTry(9,"PopUp2","PopUpCancelOk",0)) bits|=512;
  if (PufTry(10,"PopUpGetI64",,22)) bits|=1024;
  if (PufTry(11,"PopUpGetF64",,0x3FF4000000000001)) bits|=2048;
  if (PufTry(12,"PopUpGetStr",,0)) bits|=4096;
  if (PufTry(13,"PopUpPickLst","PopUpPickDefineSub")) bits|=8192;
  "\nPopup frames %X DONE\n",bits;
}

PufAll;
