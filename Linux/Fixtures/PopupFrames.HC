// Follow the menu and input callers in Terry A. Davis's Adam/DolDoc/DocPopUp.HC.
// In particular, assigning a canceled PopUpNoYes to an I64 must give zero.
CTask *puf_owner;
U8 *puf_p[512];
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
  if (Fs==puf_owner && puf_n<512) {
    j=puf_n++;
    puf_p[j]=p;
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

// Check the paths, commands, job arguments and releases in DocPopUp.HC.
I64 puf_hit;

Bool PufLaunch(I64 m,U8 *fun)
{
  U8 *olda=ext[EXT_HEAPLOG_MALLOC],*oldf=ext[EXT_HEAPLOG_FREE];
  CTask *p=NULL,*w=NULL;
  I64 i,j,k,sp;
  I64 noreg err=0,res=-1;
  if ((m==4 || m==5) && !(w=Spawn(&PufKey,Fs,"Cancel",,Fs))) return FALSE;
  puf_hit=0;
  puf_n=0;
  puf_owner=Fs;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&PufRecord;
    ext[EXT_HEAPLOG_FREE]=&PufRecord;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (m) {
      case 0: res=AdamFile("B:/PufAdam.HC"); break;
      case 1: res=PopUpRunFile("B:/PufRun.HC",0,3,7,40); break;
      case 2: res=PopUpFile("B:/PufPop.HC",TRUE,NULL,&p); break;
      case 3: res=AdamFile("B:/PufAdam"); break;
      case 4: res=PopUpFile("B:/PufAdam.bad",TRUE,Fs,&p); break;
      case 5: res=AdamFile("B:/PufAdam.bad"); break;
      case 6: res=AdamFile("B:/PufAdam.bad",FALSE); break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=olda;
  ext[EXT_HEAPLOG_FREE]=oldf;
  puf_owner=NULL;
  sp=GetRSP-sp;
  while (w && TaskValidate(w)) Yield;
  if (p) {
    for (i=0;i<300 && !puf_hit && TaskValidate(p);i++) Sleep(10);
    if (TaskValidate(p)) Kill(p);
  }
  if (err || sp || Fs->popup_task || puf_n>=512) return FALSE;
  if (!PufSite(0,3,"FileNameAbs") || !PufSite(0,4,fun) ||
      !PufSite(0,5,"PufLaunch") || !PufSite(21,1,"FileNameAbs") ||
      !PufSite(25,1,"ExtDft") || !PufSite(25,2,fun)) return FALSE;

  j=26;
  if (m!=1 && m!=6) {
    for (;j<34;j++)
      if (!PufSite(j,1,"FilesFindMatch") || !PufSite(j,2,fun)) return FALSE;
    if (puf_p[26]!=puf_p[32] || puf_p[27]!=puf_p[33] ||
        puf_p[28]!=puf_p[30] || puf_p[29]!=puf_p[31]) return FALSE;
  }
  k=puf_n-3;
  if (!PufSite(k,0,"Free") || !PufSite(k,1,fun) || !PufSite(k,2,"PufLaunch") ||
      !PufSite(k+1,0,"Free") || !PufSite(k+1,1,fun) ||
      puf_p[k]!=puf_p[25] || puf_p[k+1]!=puf_p[21]) return FALSE;
  if (m==4 || m==5)
    return !p && !res && !puf_hit && PufSite(j,2,"DocNew") &&
           PufSite(j,3,"PopUp2") && PufSite(j,4,"PopUpCancelOk") &&
           PufSite(j,5,fun) && PufSite(j,6,"PufLaunch");

  if (!PufSite(j,1,"StrPrintJoin") || !PufSite(j,3,fun)) return FALSE;
  if (m==1 || m==2) {
    if (!PufSite(j,2,"MStrPrint") || !PufSite(j+3,2,"Spawn") ||
        !PufSite(j+3,3,"PopUp") || !PufSite(j+3,4,fun) ||
        !PufSite(j+10,3,"TaskExe") || !PufSite(j+10,4,"PopUp") ||
        !PufSite(j+10,5,fun) || !PufSite(k-1,1,fun) ||
        puf_p[k-1]!=puf_p[j+1]) return FALSE;
    if (m==2) return p && !res && puf_hit==72 && k==j+13;
    return !p && res==61 && !puf_hit && k==j+15 &&
           PufSite(j+12,2,"JobResScan") && PufSite(j+12,3,"PopUp");
  }
  return res==42 && puf_hit==71 && k==j+6 && PufSite(j,2,"Adam") &&
         PufSite(j+1,3,"TaskExe") && PufSite(j+1,4,"Adam") &&
         PufSite(j+1,5,fun) && PufSite(j+3,2,"JobResScan") &&
         PufSite(j+3,3,"Adam") && puf_p[j+5]==puf_p[j];
}

U0 PufAdam(I64 *bits)
{
  if (PufLaunch(0,"AdamFile")) *bits|=1;
  if (PufLaunch(3,"AdamFile")) *bits|=8;
  if (PufLaunch(6,"AdamFile")) *bits|=64;
}

I64 PufFiles()
{
  CTask *worker;
  I64 bits=0;
  U8 *s=MStrPrint("*%d(I64 *)=71;42;\n",&puf_hit);
  FileWrite("B:/PufAdam.HC",s,StrLen(s));
  FileWrite("B:/PufAdam.HC.Z",s,StrLen(s));
  FileWrite("B:/PufAdam.bad",s,StrLen(s));
  Free(s);
  s=StrNew("I64 PufFunc(I64 a,I64 b,I64 c){return a*b+c;}\n");
  FileWrite("B:/PufRun.HC",s,StrLen(s));
  Free(s);
  s=MStrPrint("*%d(I64 *)=72;\n",&puf_hit);
  FileWrite("B:/PufPop.HC",s,StrLen(s));
  Free(s);

  // During startup Adam must service its own queue. Record only the
  // submitting task's heap calls, as in JobFrames.HC.
  if (Fs==adam_task) {
    worker=Spawn(&PufAdam,&bits,"Run file",-1,Fs);
    while (TaskValidate(worker)) {
      LBts(&Fs->task_flags,TASKf_IDLE);
      Yield;
      LBtr(&Fs->task_flags,TASKf_IDLE);
      JobsHndlr(GetRFlags);
    }
  } else
    PufAdam(&bits);
  if (PufLaunch(1,"PopUpRunFile")) bits|=2;
  if (PufLaunch(2,"PopUpFile")) bits|=4;
  if (PufLaunch(4,"PopUpFile")) bits|=16;
  if (PufLaunch(5,"AdamFile")) bits|=32;

  Del("B:/PufAdam.HC");
  Del("B:/PufAdam.HC.Z");
  Del("B:/PufAdam.bad");
  Del("B:/PufRun.HC");
  Del("B:/PufPop.HC");
  return bits;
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
  "\nPopup frames %X %X DONE\n",bits,PufFiles;
}

PufAll;
