// Exercise Terry A. Davis's linked compiler passes from Compiler/PrsLib.HC.
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 CmpFixUpJITAsm(CCmpCtrl *cc,CAOT *aot);
extern U0 CmpFixUpAOTAsm(CCmpCtrl *cc,CAOT *aot);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CIntermediateCode *OptPass012(CCmpCtrl *cc);
extern U0 OptPass3(CCmpCtrl *cc,COptReg *regs);
extern U0 OptPass4(CCmpCtrl *cc,COptReg *regs,I64 *_type);
extern U0 OptPass5(CCmpCtrl *cc);
extern U0 OptPass6(CCmpCtrl *cc);
extern U8 *COCCompile(CCmpCtrl *cc,I64 *size,CDbgInfo **dbg,I64 *type);
extern I64 OptPass789A(CCmpCtrl *cc,COptReg *regs,U8 *buf,CDbgInfo **dbg);

CTask *opt_task;
U8 opt_log[2048];
I64 opt_msgs;

Bool OptCallerKey(I64,I64)
{
  return Fs==opt_task;
}

Bool OptCallerOut(U8 *s)
{
  if (Fs!=opt_task) return FALSE;
  if (StrMatch("WARNING:",s) || StrMatch("ERROR:",s) || StrMatch("Pass:",s)) {
    if (StrMatch("WARNING:",s) || StrMatch("ERROR:",s))
      opt_msgs++;
    if (StrLen(opt_log)+StrLen(s)<sizeof(opt_log))
      StrCpy(opt_log+StrLen(opt_log),s);
  }
  return TRUE;
}

Bool OptCallerAt(I64 n,U8 *name)
{
  I64 offset;
  CHash *h=FunSegFind(Fs->except_callers[n],&offset);
  return h && !StrCmp(h->str,name);
}

Bool OptCallerError(I64 m,CCmpCtrl *cc)
{
  static U8 *passes[11]={"OptPass012","OptPass012","OptPass012","OptPass3",
    "OptPass4","OptPass5","OptPass6","OptPass789A","OptPass789A","OptPass789A",
    "OptPass789A"};
  static I64 depths[11]={0,6,6,3,3,3,4,0,0,0,0};
  I64 pass=cc->pass,depth=0,i=2;
  if (pass<1 || pass>10) return FALSE;
  U8 *name=passes[pass],*msg,*chain,*tail="&OptCallerSite &OptCallerRun";
  if (!m) tail="&COCCompile &OptCallerSite";
  if (m<7) {
    depth=depths[pass];
    msg=MStrPrint("Pass:%d Stk:%08X\n",pass,depth);
  } else {
    if (m==12) depth=1; // Pass 3 pushes the result before it checks IC_SIZEOF.
    msg=MStrPrint("Pass:%d Missing IC hndlr\n",pass);
  }
  chain=MStrPrint("&LexExcept &%s %s $$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ "
     "Compiler Optimization Error at ",name,tail);
  Bool ok=opt_msgs==1 && StrMatch(msg,opt_log) && StrMatch(chain,opt_log) &&
    cc->ps->ptr==depth && cc->error_cnt==1 && !cc->warning_cnt &&
    Fs->except_ch=='Compiler' && OptCallerAt(0,"LexExcept") && OptCallerAt(1,name);
  if (!m)
    ok&=OptCallerAt(i++,"COCCompile");
  ok&=OptCallerAt(i,"OptCallerSite") && OptCallerAt(i+1,"OptCallerRun");
  Free(msg);
  Free(chain);
  return ok;
}

Bool OptCallerSite(I64 m)
{
  static I64 warn_ops[6]={IC_DEREF,IC__PP,IC__MM,IC_PP_,IC_MM_,IC_ASSIGN};
  CCmpCtrl *cc=CmpCtrlNew("11;",CCF_DONT_FREE_BUF,"Opt.HC");
  COptReg regs[16];
  CIntermediateCode *i;
  I64 j,ty,n;
  U8 *code;
  Bool noreg caught=FALSE;
  Bool ok;
  Lex(cc);
  COCInit(cc);
  cc->pass=m;
  cc->ps=CAlloc(sizeof(CPrsStk));
  MemSet(regs,0,sizeof(regs));
  if (m<7) {
    // Unconsumed operands or open calls leave excess stack entries.
    for (j=0;j<3;j++) {
      if (m==6)
        i=ICAdd(cc,IC_CALL_START,0,cmp.internal_types[RT_I64]);
      else if (m==4 || m==5) {
        i=ICAdd(cc,IC_MOV,0,cmp.internal_types[RT_I64]);
        i->arg1.type=MDF_IMM+RT_I64;
        i->res.type=MDF_STK+RT_I64;
      } else
        i=ICAdd(cc,IC_IMM_I64,11,cmp.internal_types[RT_I64]);
      i->ic_class2=i->ic_class;
    }
  } else if (m<14) {
    // These records belong to a different pass.
    if (m==11) cc->pass=1;
    if (m==12) cc->pass=3;
    if (m==13) cc->pass=4;
    j=IC_IMM_I64;
    if (m==11) j=IC_REG;
    if (m>=12) j=IC_SIZEOF;
    i=ICAdd(cc,j,0,cmp.internal_types[RT_I64]);
    i->ic_class2=i->ic_class;
  } else {
    cc->pass=2;
    ICAdd(cc,IC_RBP,-8,cmp.internal_types[RT_I64]);
    if (m==19)
      ICAdd(cc,IC_IMM_I64,1,cmp.internal_types[RT_I64]);
    ICAdd(cc,warn_ops[m-14],0,cmp.internal_types[RT_U0]);
  }
  *opt_log=opt_msgs=0;
  try {
    switch (m) {
      case 0: code=COCCompile(cc,&n,NULL,&ty);Free(code);break;
      case 1: case 2: case 11: case 14...19: OptPass012(cc);break;
      case 3: case 12: OptPass3(cc,regs);break;
      case 4: case 13: OptPass4(cc,regs,&ty);break;
      case 5: OptPass5(cc);break;
      case 6: OptPass6(cc);break;
      case 7...10: OptPass789A(cc,regs,NULL,NULL);break;
    }
  } catch {
    Fs->catch_except=TRUE;
    caught=TRUE;
  }
  if (m<14)
    ok=caught && OptCallerError(m,cc);
  else {
    ok=!caught && !cc->error_cnt && cc->warning_cnt==1 && opt_msgs==1 &&
       cc->ps->ptr==2 && StrMatch("&LexWarn &OptPass012 &OptCallerSite &OptCallerRun "
       "$$RED$$$$BK,1$$WARNING:$$FG$$$$BK,0$$ ",opt_log)!=NULL;
    if (m==19)
      ok&=StrMatch("Assign U0 ",opt_log)!=NULL;
    else
      ok&=StrMatch("Dereference U0 ",opt_log)!=NULL;
  }
  if (m || caught)
    COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  return ok;
}

I64 OptCallerRun()
{
  I64 j,bits=0;
  CKeyDevEntry *hook;
  U8 *name="&LexWarn &OptPass012 &COCCompile PrsFun $$RED$$$$BK,1$$WARNING:$$FG$$$$BK,0$$ ";
  U8 *warnings;
  opt_task=Fs;
  hook=KeyDevAdd(&OptCallerKey,&OptCallerOut,0x20000000);
  for (j=0;j<20;j++)
    if (OptCallerSite(j))
      Bts(&bits,j);
  *opt_log=opt_msgs=0;
  ExePutS("U0 OptCallerFun(U0 *p){*p;(*p)++;*p=0;}\n");
  KeyDevRem(hook);
  opt_task=NULL;
  warnings=MStrPrint("%sDereference U0 %sDereference U0 %sAssign U0 ",name,name,name);
  if (opt_msgs==5 && StrMatch(warnings,opt_log))
    Bts(&bits,20);
  Free(warnings);
  return bits;
}

// Relative sites in Terry A. Davis's Compiler/CMain.HC and OptPass789A.HC.
Bool PatchError(Bool aot,Bool nested)
{
  U8 *fix="CmpFixUpJITAsm",*chain="&PatchCase &PatchRun",*expect;
  I64 i=2;
  if (aot) fix="CmpFixUpAOTAsm";
  if (nested) chain="&OptPass789A &PatchCase";
  expect=MStrPrint("&LexExcept &%s %s $$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ "
                   "Branch out of range at ",fix,chain);
  Bool ok=opt_msgs==1 && !StrCmp(expect,opt_log) && Fs->except_ch=='Compiler' &&
     OptCallerAt(0,"LexExcept") && OptCallerAt(1,fix);
  if (nested)
    ok&=OptCallerAt(i++,"OptPass789A");
  ok&=OptCallerAt(i,"PatchCase") && OptCallerAt(i+1,"PatchRun");
  Free(expect);
  return ok;
}

Bool PatchCase(I64 group,I64 width,I64 delta,Bool fail)
{
  CCmpCtrl *cc=CmpCtrlNew("11;",CCF_DONT_FREE_BUF,"Patch.HC");
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CAOT *a=CAlloc(sizeof(CAOT));
  CAOTImportExport *ie=CAlloc(sizeof(CAOTImportExport));
  U8 *buf=MAlloc(32),want[32];
  I64 n=0;
  CCodeMisc *lb;
  Bool aot=group&1,nested=Bt(&group,1),ok;
  Bool noreg caught=FALSE;
  Lex(cc);
  COCInit(cc);
  cc->pass=10;
  cc->aotc=ctrl;
  ctrl->rip=0x420;
  if (aot) cc->flags|=CCF_AOT_COMPILE;
  QueInit(a);
  QueInit(&a->next_ie);
  MemSet(buf,0xA5,32);
  a->buf=buf;
  a->aot_U8s=32;
  ie->aot=a;
  ie->flags=IEF_GOTO_LABEL;
  ie->rip=7;
  ie->str=StrNew("finish");
  switch (width) {
    case 1: ie->type=IET_REL_I8; break;
    case 2: ie->type=IET_REL_I16; break;
    case 4: ie->type=IET_REL_I32; break;
    case 8: ie->type=IET_REL_I64; break;
  }
  QueIns(ie,a->last_ie);
  lb=COCMiscNew(cc,CMT_GOTO_LABEL);
  lb->str=StrNew("finish");
  lb->flags=CMF_DEFINED;
  lb->addr=ie->rip+width+delta;
  MemCpy(want,buf,32);
  if (!fail)
    MemCpy(want+ie->rip,&delta,width);
  if (nested) {
    a->buf=MAlloc(32);
    MemCpy(a->buf,buf,32);
    MemSet(buf,0,32);
    ICAdd(cc,IC_ASM,a,NULL);
  }
  *opt_log=opt_msgs=0;
  try {
    if (nested)
      n=OptPass789A(cc,NULL,buf,NULL);
    else if (aot)
      CmpFixUpAOTAsm(cc,a);
    else
      CmpFixUpJITAsm(cc,a);
  } catch {
    Fs->catch_except=TRUE;
    caught=TRUE;
  }
  ok=lb->use_cnt==1 && !MemCmp(want,buf,32) && !cc->warning_cnt && caught==fail;
  if (caught) {
    ok&=cc->error_cnt==1 && PatchError(aot,nested);
    // The AOT path detaches the site before the range check.
    if (aot)
      ok&=a->next_ie==&a->next_ie && a->last_ie==&a->next_ie;
    else
      ok&=a->next_ie==ie && a->last_ie==ie;
    Free(ie->str);
    Free(ie);
  } else
    ok&=!cc->error_cnt && !opt_msgs && (!nested || n==32);
  if (aot || caught)
    Free(a);
  Free(buf);
  cc->aotc=NULL;
  Free(ctrl);
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  return ok;
}

I64 PatchRun()
{
  I64 group,width,limit,n=0,bits=0;
  CKeyDevEntry *hook;
  opt_task=Fs;
  hook=KeyDevAdd(&OptCallerKey,&OptCallerOut,0x20000000);
  for (group=0;group<4;group++) {
    for (width=1;width<=4;width*=2) {
      limit=1<<(width*8-1);
      if (PatchCase(group,width,limit-1,FALSE)) Bts(&bits,n);
      if (PatchCase(group,width,-limit,FALSE)) Bts(&bits,n+1);
      if (PatchCase(group,width,limit,TRUE)) Bts(&bits,n+2);
      if (PatchCase(group,width,-limit-1,TRUE)) Bts(&bits,n+3);
      n+=4;
    }
    if (PatchCase(group,8,I64_MAX,FALSE)) Bts(&bits,n);
    if (PatchCase(group,8,I64_MIN,FALSE)) Bts(&bits,n+1);
    n+=2;
  }
  KeyDevRem(hook);
  opt_task=NULL;
  return bits;
}

U0 OptimizerCallerProbe()
{
  I64 first=OptCallerRun;
  I64 branches=PatchRun;
  "Optimizer callers %X %X DONE\n",first,branches;
}
OptimizerCallerProbe;
