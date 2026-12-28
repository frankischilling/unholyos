// Trace the class printer in Terry A. Davis's Compiler/CExcept.HC.
extern U0 ICClassPut(CHashClass *c);
extern U0 ICPut(CCmpCtrl *cc,CIntermediateCode *i);
extern U0 COCHeaderPut(CCmpCtrl *cc,I64 pass,Bool put);
extern U0 COCInit(CCmpCtrl *cc);
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U8 *COCCompile(CCmpCtrl *cc,I64 *size,CDbgInfo **dbg,I64 *type);
extern CIntermediateCode *OptPass012(CCmpCtrl *cc);
extern U0 OptPass3(CCmpCtrl *cc,COptReg *regs);
extern U0 OptPass4(CCmpCtrl *cc,COptReg *regs,I64 *_type);
extern U0 OptPass5(CCmpCtrl *cc);
extern U0 OptPass6Lag(CCmpCtrl *cc,CPrsStk *ps,CIntermediateCode *i,I64 *sp,I64 size,I64 *mask);
extern U0 OptPass6(CCmpCtrl *cc);
extern I64 OptPass789A(CCmpCtrl *cc,COptReg *regs,U8 *buf,CDbgInfo **dbg);

U8 ic_msg[512];
CTask *ic_task;
I64 ic_writes;

Bool ICTrialKey(I64,I64)
{
  return Fs==ic_task;
}

Bool ICTrialOut(U8 *s)
{
  if (Fs!=ic_task) return FALSE;
  if (StrMatch("ERROR:",s) && StrLen(s)<sizeof(ic_msg)) {
    StrCpy(ic_msg,s);
    ic_writes++;
  }
  return TRUE;
}

U0 ICTrialSite(I64 n)
{
  static I64 missing_pass[7]={1,3,4,7,8,9,10};
  CCmpCtrl *cc=CmpCtrlNew("11;",CCF_DONT_FREE_BUF,"Trace.HC");
  CHashClass *c=CAlloc(sizeof(CHashClass));
  CIntermediateCode *i;
  COptReg regs[16];
  I64 group=n>>1,depth=0,mask=0,size,ty,op;
  Lex(cc);
  COCInit(cc);
  if (n&1)
    c->ptr_stars_cnt=5;

  if (group>=11) {
    // A misplaced instruction also reaches ICPut with tracing off.
    cc->pass=missing_pass[group-11];
    if (cc->pass==1)
      op=IC_REG;
    else if (cc->pass<7)
      op=IC_SIZEOF;
    else
      op=IC_IMM_I64;
    i=ICAdd(cc,op,0,c);
    i->ic_class2=c;
    switch (cc->pass) {
      case 1: OptPass012(cc);break;
      case 3: OptPass3(cc,regs);break;
      case 4: OptPass4(cc,regs,&ty);break;
      default: OptPass789A(cc,regs,NULL,NULL);
    }
    return;
  }

  cc->pass_trace=cc->saved_pass_trace=0x7FF;
  i=ICAdd(cc,IC_MOV,1,c,ICF_PASS_TRACE);
  i->ic_class2=c;
  i->arg1.type=MDF_IMM+RT_I64;
  i->res.type=MDF_REG+RT_I64;
  ICAdd(cc,IC_MOV,2,NULL);
  switch (group) {
    case 0: ICClassPut(c);break;
    case 1: ICPut(cc,i);break;
    case 2: COCHeaderPut(cc,1,TRUE);break;
    case 3: COCCompile(cc,&size,NULL,&ty);break;
    case 4: cc->pass=5;OptPass5(cc);break;
    case 5: cc->pass=6;OptPass6Lag(cc,cc->ps,i,&depth,1,&mask);break;
    case 6: cc->pass=6;OptPass6(cc);break;
    default: cc->pass=group;OptPass789A(cc,regs,NULL,NULL);
  }
}

U0 ICTrialEntry(I64 n)
{
  ic_task=Fs;
  ICTrialSite(n);
}

U0 ICTrialStart(I64 n)
{
  ICTrialEntry(n);
}

Bool ICTrialMessage(I64 n)
{
  static U8 *names[11]={
    "&ICTrialSite &ICTrialEntry &ICTrialStart",
    "&ICPut &ICTrialSite &ICTrialEntry",
    "&ICPut &COCHeaderPut &ICTrialSite",
    "&ICPut &COCHeaderPut &COCCompile",
    "&ICPut &OptPass5 &ICTrialSite",
    "&ICPut &OptPass6Lag &ICTrialSite",
    "&ICPut &OptPass6Lag &OptPass6",
    "&ICPut &OptPass789A &ICTrialSite",
    "&ICPut &OptPass012 &ICTrialSite",
    "&ICPut &OptPass3 &ICTrialSite",
    "&ICPut &OptPass4 &ICTrialSite"};
  I64 group=n>>1;
  U8 *reason="str=NULL",*want;
  Bool ok;
  if (11<=group<=13)
    group-=3;
  else if (group>7)
    group=7;
  if (n&1)
    reason="ptrcnt=5";
  want=MStrPrint("&ICClassPut %s $$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ put_class %s\n",
                 names[group],reason);
  ok=ic_writes==1 && !StrCmp(ic_msg,want);
  Free(want);
  return ok;
}

U0 ICTrialRun()
{
  I64 n,until,messages=0,tasks=0;
  CTask *t;
  CKeyDevEntry *hook=KeyDevAdd(&ICTrialKey,&ICTrialOut,0x20000000);
  for (n=0;n<36;n++) {
    *ic_msg=ic_writes=0;
    t=Spawn(&ICTrialStart,n,"IC trace",-1,Fs);
    until=cnts.jiffies+JIFFY_FREQ*2;
    while (!ic_writes && TaskValidate(t) && cnts.jiffies<until)
      Yield;
    // ICClassPut reports the error once and keeps yielding.
    Yield;
    if (t==ic_task && TaskValidate(t) && Kill(t))
      Bts(&tasks,n);
    ic_task=NULL;
    if (ICTrialMessage(n))
      Bts(&messages,n);
  }
  KeyDevRem(hook);
  "Class traces %X %X DONE\n",messages,tasks;
}
ICTrialRun;
