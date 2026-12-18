// Diagnostics from Terry A. Davis's CExcept.HC, PrsLib.HC, CMisc.HC and CHash.HC.
#ifaot
import U8 *CmdLinePmt();
import U0 UndefinedExtern();
import U0 UnusedExternWarning(CCmpCtrl *cc,CHashClass *c);
import U0 ParenWarning(CCmpCtrl *cc);
import U0 ICClassPut(CHashClass *c);
import U0 ICArgPut(CICArg *a,I64 pt);
import U0 ICPut(CCmpCtrl *cc,CIntermediateCode *i);
import U0 COCHeaderPut(CCmpCtrl *cc,I64 pass,Bool put);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 MapFileWrite(CHashTable *table,U8 *name,U8 drive);
#else
extern U8 *CmdLinePmt();
extern U0 UndefinedExtern();
extern U0 UnusedExternWarning(CCmpCtrl *cc,CHashClass *c);
extern U0 ParenWarning(CCmpCtrl *cc);
extern U0 ICClassPut(CHashClass *c);
extern U0 ICArgPut(CICArg *a,I64 pt);
extern U0 ICPut(CCmpCtrl *cc,CIntermediateCode *i);
extern U0 COCHeaderPut(CCmpCtrl *cc,I64 pass,Bool put);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 MapFileWrite(CHashTable *table,U8 *name,U8 drive);
#endif

CHashExport *TraceMapSym(CHashTable *table,U8 *name,I64 flags)
{
  CHashExport *h=CAlloc(sizeof(CHashExport));
  h->type=HTT_EXPORT_SYS_SYM|flags;
  h->str=StrNew(name);
  h->src_link=StrNew("FL:T:/Trace.HC,17");
  HashAdd(h,table);
  return h;
}

U8 *TraceAnswer(I64 flags)
{
  if (flags==GSF_SHIFT_ESC_EXIT && Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT))
    return StrNew("42;  \t");
  return StrNew("bad");
}

I64 TracePrompt()
{
  I64 cb=fp_getstr2,saved=Fs->answer,res=0;
  Bool raw=Raw(OFF),new_ans=Fs->new_answer;
  I64 type=Fs->answer_type;
  U8 *line,*text;
  CDoc *doc=DocNew,*old=Fs->put_doc;
  Fs->put_doc=doc;
  fp_getstr2=&TraceAnswer;
  Fs->answer_type=RT_I64;
  Fs->answer=42;
  Fs->new_answer=TRUE;
  line=CmdLinePmt;
  if (!StrCmp(line,"42;;\n")) res|=1;
  Free(line);
  if (!Fs->new_answer && Fs->answer==42 && !Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT))
    res|=2;
  Fs->answer_type=RT_U0;
  Fs->new_answer=TRUE;
  Free(CmdLinePmt);
  if (!Fs->new_answer && !Fs->answer) res|=4;
  fp_getstr2=cb;
  Fs->put_doc=old;
  Fs->answer=saved;
  Fs->answer_type=type;
  Fs->new_answer=new_ans;
  Raw(raw);
  text=DocSave(doc);
  if (StrMatch("ans=0x0000002A=42",text) && StrMatch(">",text)) res|=8;
  Free(text);
  DocDel(doc);
  return res;
}

U0 TraceRecordsProbe()
{
  CCmpCtrl *cc=CmpCtrlNew("alpha;",CCF_DONT_FREE_BUF);
  CIntermediateCode *i;
  CHashClass *c=CAlloc(3*sizeof(CHashClass));
  CHashTable *table;
  CHashExport *h;
  CDbgInfo *dbg;
  CDoc *doc=DocNew,*old=Fs->put_doc;
  CICArg a;
  I64 res=0;
  U8 *text;
  Bool silent,raw=Raw(OFF);
  Lex(cc);
  c->str="TraceType";
  c[2].ptr_stars_cnt=2;
  Fs->put_doc=doc;
  ICClassPut(NULL);
  ICClassPut(c+2);
  a.type=MDF_STK+RT_F64;
  ICArgPut(&a,0);
  a.type=MDF_IMM+RT_I32;
  a.disp=0xAC;
  ICArgPut(&a,0);
  a.type=MDF_REG+RT_U64;
  a.reg=14;
  ICArgPut(&a,0);
  a.type=MDF_DISP+RT_I8;
  a.reg=5;
  a.disp=0x40;
  ICArgPut(&a,RT_I64);
  a.type=MDF_SIB+RT_U16;
  a.reg=0x8903;
  ICArgPut(&a,0);
  a.type=MDF_RIP_DISP32+RT_I64;
  ICArgPut(&a,0);
  Fs->put_doc=old;
  text=DocSave(doc);
  if (StrMatch("**TraceType ",text)) res|=1;
  if (StrMatch("F64 STK STK ",text)) res|=2;
  if (StrMatch("I32 IMM #AC ",text)) res|=4;
  if (StrMatch("U64 REG R14 ",text)) res|=8;
  if (StrMatch("[I8](I64) DISP 40[RBP] ",text)) res|=16;
  if (StrMatch("U16 SIB 40[RBX+R9*4] ",text)) res|=32;
  if (StrMatch("I64 RIP [40]",text)) res|=64;
  Free(text);
  DocDel(doc);
  COCInit(cc);
  ICAdd(cc,IC_ADD,0x12345678,NULL);
  cc->pass_trace=1;
  i=ICAdd(cc,IC_DEREF,0x11223344,c+2,ICF_LOCK|ICF_ARG2_TO_F64|ICF_ARG2_TO_INT|
      ICF_ARG1_TO_F64|ICF_ARG1_TO_INT|ICF_RES_TO_F64|ICF_RES_TO_INT|ICF_USE_F64|
      ICF_USE_UNSIGNED|ICF_USE_INT|ICF_RES_NOT_USED|ICF_BY_VAL|ICF_PUSH_RES|
      ICF_PUSH_CMP|ICF_POP_CMP|ICF_DEL_PREV_INS|ICF_PREV_DELETED|ICF_ALT_TEMPLATE);
  Bts(&i->ic_flags,ICf_DONT_PUSH_FLOAT0+1);
  Bts(&i->ic_flags,ICf_DONT_POP_FLOAT0+2);
  i->res.type=MDF_REG+RT_I64;
  i->res.reg=0;
  i->arg1.type=MDF_DISP+RT_I64;
  i->arg1.reg=13;
  i->arg1.disp=7;
  i->arg1_type_pointed_to=RT_U8;
  i->arg2.type=MDF_IMM+RT_I8;
  i->arg2.disp=0xC1;
  cc->saved_pass_trace=1+4+128;
  Fs->put_doc=doc=DocNew;
  COCHeaderPut(cc,1,TRUE);
  if (cc->pass==1) res|=128;
  COCHeaderPut(cc,2,TRUE);
  COCHeaderPut(cc,3,TRUE);
  COCHeaderPut(cc,7,FALSE);
  if (cc->pass==7) res|=256;
  COCHeaderPut(cc,8,FALSE);
  i->ic_code=IC_NOP2;
  i->ic_data=0x77777777;
  ICPut(cc,i);
  Fs->put_doc=old;
  text=DocSave(doc);
  if (StrMatch("Pass 0:",text) && StrMatch("Pass 2:",text) && StrMatch("Pass 7:",text))
    res|=512;
  if (!StrMatch("Pass 1:",text) && !StrMatch("Pass 8:",text)) res|=1024;
  if (StrMatch("DEREF",text) && StrMatch("0000000011223344",text)) res|=2048;
  if (!StrMatch("12345678",text) && !StrMatch("77777777",text)) res|=4096;
  if (StrMatch("RES:",text) && StrMatch("I64 REG RAX",text)) res|=8192;
  if (StrMatch("ARG1:",text) && StrMatch("[I64](U8) DISP 7[R13]",text)) res|=16384;
  if (StrMatch("ARG2:",text) && StrMatch("I8 IMM #C1",text)) res|=32768;
  if (StrMatch("**TraceType",text) && StrMatch("lock",text)) res|=0x10000;
  if (StrMatch("a2d",text) && StrMatch("a2i",text) && StrMatch("a1d",text) &&
      StrMatch("a1i",text) && StrMatch("rd",text) && StrMatch("ri",text)) res|=0x20000;
  if (StrMatch("[F64] [unsigned] [int] NO_RES BY_VAL PUSH ",text)) res|=0x40000;
  if (StrMatch("PUSH_CMP POP_CMP DEL_PREV PREV_DEL ",text)) res|=0x80000;
  if (StrMatch("DONT_PUSH#1 DONT_POP#2 ALT_TMP",text)) res|=0x100000;
  if (cc->pass==8) res|=0x200000;
  Free(text);
  DocDel(doc);
  COCDel(cc,&cc->coc);
  Raw(raw);
  silent=Silent(TRUE);
  Btr(&cc->opts,OPTf_WARN_PAREN);
  ParenWarning(cc);
  if (!cc->warning_cnt) res|=0x400000;
  Bts(&cc->opts,OPTf_WARN_PAREN);
  cc->lex_include_stk->flags|=LFSF_DEFINE;
  ParenWarning(cc);
  if (!cc->warning_cnt) res|=0x800000;
  cc->lex_include_stk->flags&=~LFSF_DEFINE;
  ParenWarning(cc);
  if (cc->warning_cnt==1) res|=0x1000000;
  UnusedExternWarning(cc,c);
  if (cc->warning_cnt==2) res|=0x2000000;
  try {
    UndefinedExtern;
  } catch {
    if (Fs->except_ch=='UndefExt') res|=0x4000000;
    Fs->catch_except=TRUE;
  }
  Silent(silent);
  if (!cc->error_cnt) res|=0x8000000;
  CmpCtrlDel(cc);
  Free(c);
  table=HashTableNew(16);
  TraceMapSym(table,"TraceHidden",HTF_PRIVATE);
  TraceMapSym(table,"TraceImported",HTF_IMPORT);
  h=TraceMapSym(table,"TraceExport",0);
  h->dbg_info=dbg=CAlloc(16);
  dbg->min_line=dbg->max_line=17;
  dbg->body[0]=32;
  dbg->body[1]=64;
  MapFileWrite(table,"B:/TraceListing.DD",'D');
  text=FileRead("B:/TraceListing.DD");
  if (text) {
    if (StrMatch("TraceExport",text) && StrMatch("FL:D:/Trace.HC,17",text))
      res|=0x10000000;
    if (!StrMatch("TraceImported",text) && !StrMatch("TraceHidden",text))
      res|=0x20000000;
    if (StrMatch("BI=1",text)) res|=0x40000000;
    if (!StrCmp(h->src_link,"FL:T:/Trace.HC,17") && dbg->body[1]==64)
      res|=0x80000000;
    Free(text);
  }
  HashTableDel(table);
  res|=TracePrompt<<32;
  "Trace records %X DONE\n",res;
}
TraceRecordsProbe;
