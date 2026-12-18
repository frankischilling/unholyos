// Parser stacks and code queues from Terry A. Davis's Compiler/PrsLib.HC.
#ifaot
import U0 PrsPush(CPrsStk *ps,I64 val);
import I64 PrsPop(CPrsStk *ps);
import U0 PrsPush2(CPrsStk *ps,I64 val);
import I64 PrsPop2(CPrsStk *ps);
import U0 PrsPopDeref(CPrsStk *ps);
import CHashClass *PrsClassNew();
import CHashFun *PrsFunNew();
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCPush(CCmpCtrl *cc);
import CCmpCtrl *COCPopNoFree(CCmpCtrl *cc);
import U0 COCPop(CCmpCtrl *cc);
import U0 COCAppend(CCmpCtrl *cc,CCodeCtrl *coc);
import CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
import CCodeMisc *COCGoToLabelFind(CCmpCtrl *cc,U8 *name);
import I64 COCFloatConstFind(CCmpCtrl *cc,F64 d);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern U0 PrsPush(CPrsStk *ps,I64 val);
extern I64 PrsPop(CPrsStk *ps);
extern U0 PrsPush2(CPrsStk *ps,I64 val);
extern I64 PrsPop2(CPrsStk *ps);
extern U0 PrsPopDeref(CPrsStk *ps);
extern CHashClass *PrsClassNew();
extern CHashFun *PrsFunNew();
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCPush(CCmpCtrl *cc);
extern CCmpCtrl *COCPopNoFree(CCmpCtrl *cc);
extern U0 COCPop(CCmpCtrl *cc);
extern U0 COCAppend(CCmpCtrl *cc,CCodeCtrl *coc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
extern CCodeMisc *COCGoToLabelFind(CCmpCtrl *cc,U8 *name);
extern I64 COCFloatConstFind(CCmpCtrl *cc,F64 d);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif

U0 PrsLibProbe()
{
  I64 res=0,used=Fs->data_heap->used_u8s,i;
  CCmpCtrl *cc=CmpCtrlNew("Alpha@Beta",CCF_DONT_FREE_BUF|CCF_KEEP_AT_SIGN);
  CPrsStk *ps;
  CHashClass *cls;
  CHashFun *fun;
  CCodeCtrl *saved;
  CIntermediateCode *first,*second;
  CCodeMisc *label,*pool,*cm;
  CStreamBlk stream;
  Bool silent;
  if (sizeof(CPrsStk)==4096 && sizeof(CStreamBlk)==24 &&
      sizeof(CCodeMisc)==88 && sizeof(CCodeCtrl)==48 &&
      sizeof(CLexHashTableContext)==72 && sizeof(CCmpCtrl)==472)
    res|=1;
  if (CCmpCtrl.htc.hash_mask==160 && CCmpCtrl.abs_cnts.externs==228 &&
      CCmpCtrl.coc.coc_head==416 && CCmpCtrl.ps==440)
    res|=2;
  if (!cc->htc.next && !cc->htc.local_var_lst && !cc->htc.fun &&
      cc->htc.hash_mask==HTG_TYPE_MASK-HTT_IMPORT_SYS_SYM &&
      !cc->min_line && !cc->max_line && !cc->fun_lex_file)
    res|=4;
  if (!Bt(cc->char_bmp_alpha_numeric,'@') && Lex(cc)==TK_IDENT &&
      !StrCmp(cc->cur_str,"Alpha") && !cc->local_var_entry && Lex(cc)=='@')
    res|=8;
  if (cc->next_stream_blk==&cc->next_stream_blk &&
      cc->last_stream_blk==cc->next_stream_blk)
    res|=16;
  stream.body=StrNew("");
  QueIns(&stream,cc->last_stream_blk);
  QueIns(cc,Fs->last_cc);
  StreamPrint("one");
  StreamPrint(" %d",2);
  QueRem(cc);
  QueRem(&stream);
  if (!StrCmp(stream.body,"one 2") && cc->last_stream_blk==&cc->next_stream_blk)
    res|=32;
  Free(stream.body);
  cc->ps=ps=CAlloc(sizeof(CPrsStk));
  PrsPush(ps,777);
  PrsPush(ps,0x10024);
  PrsPush2(ps,99);
  PrsPush2(ps,-7);
  if (ps->ptr==2 && ps->stk[1]==777 && ps->ptr2==2 &&
      PrsPop2(ps)==-7 && PrsPop2(ps)==99 && !ps->ptr2)
    res|=64;
  PrsPopDeref(ps);
  if (!ps->ptr)
    res|=128;
  PrsPush(ps,888);
  PrsPush(ps,0x240001);
  PrsPopDeref(ps);
  if (ps->ptr==2 && PrsPop(ps)==0x240001 && PrsPop(ps)==888)
    res|=256;
  cls=PrsClassNew;
  fun=PrsFunNew;
  if (!cls->size && cls->last_in_member_lst==&cls->member_lst_and_root &&
      cls[4].size==8 && cls[4].ptr_stars_cnt==4 && cls[4].type==HTT_CLASS)
    res|=512;
  if (!fun->size && fun[3].ptr_stars_cnt==3 && fun[3].type==HTT_FUN &&
      !fun->used_reg_mask && !fun->clobbered_reg_mask)
    res|=1024;
  COCInit(cc);
  if (!cc->coc.coc_head.ic_code && cc->coc.coc_head.next==&cc->coc.coc_head &&
      cc->coc.coc_last_misc==&cc->coc.coc_next_misc)
    res|=2048;
  cc->pass_trace=cc->lock_cnt=1;
  cc->last_line_num=123;
  first=ICAdd(cc,0x10024,999,cls,8);
  if (first->ic_code==0x24 && first->ic_precedence==1 &&
      first->ic_data==999 && first->ic_class==cls && first->ic_line==123)
    res|=4096;
  if (first->ic_flags==(8|ICF_LOCK|ICF_PASS_TRACE) &&
      Bt(&cc->flags,CCf_PASS_TRACE_PRESENT))
    res|=8192;
  label=COCMiscNew(cc,CMT_GOTO_LABEL);
  label->str=StrNew("finish");
  label->flags=CMF_DEFINED;
  label->use_cnt=1;
  if (label->addr==INVALID_PTR && COCGoToLabelFind(cc,"finish")==label &&
      !COCGoToLabelFind(cc,"Finish"))
    res|=16384;
  COCPush(cc);
  COCInit(cc);
  if (cc->coc.coc_next->coc_head.next==first && !COCGoToLabelFind(cc,"finish"))
    res|=32768;
  cc->pass_trace=cc->lock_cnt=0;
  second=ICAdd(cc,1,555,NULL);
  cm=COCMiscNew(cc,CMT_STR_CONST);
  cm->str=StrNew("text");
  cm->st_len=5;
  if (!second->ic_flags && cm->range==5 && cm->rip==5 && cm->num_consts==5)
    res|=65536;
  saved=COCPopNoFree(cc);
  if (!cc->coc.coc_next && cc->coc.coc_head.next==first &&
      saved->coc_head.next==first && cc->coc.coc_next_misc==label)
    res|=131072;
  saved->coc_head.next=saved->coc_head.last=second;
  saved->coc_next_misc=saved->coc_last_misc=cm;
  COCAppend(cc,saved);
  if (first->next==second && second->last==first &&
      second->next==&cc->coc.coc_head && cc->coc.coc_head.last==second &&
      label->next==cm && cm->last==label && cm->next==&cc->coc.coc_next_misc)
    res|=262144;
  COCPush(cc);
  COCInit(cc);
  COCPop(cc);
  if (cc->coc.coc_head.last==second && cc->coc.coc_last_misc==cm)
    res|=524288;
  if (COCFloatConstFind(cc,1.25)==INVALID_PTR)
    res|=1048576;
  pool=cc->coc.coc_last_misc;
  pool->addr=4096;
  if (COCFloatConstFind(cc,1.25)==4096 && COCFloatConstFind(cc,2.5)==4104 &&
      pool->num_consts==2 && pool->float_consts[1]==2.5)
    res|=2097152;
  for (i=0;i<15;i++)
    COCFloatConstFind(cc,10.0+i);
  if (pool->num_consts==CM_CONSTS_NUM && pool->next==cc->coc.coc_last_misc &&
      pool->next->num_consts==1 && pool->next->float_consts[0]==24.0)
    res|=4194304;
  COCFloatConstFind(cc,0.0);
  COCFloatConstFind(cc,-0.0);
  COCFloatConstFind(cc,0x7FF8000000000023(F64));
  COCFloatConstFind(cc,0x7FF8000000000023(F64));
  COCFloatConstFind(cc,0x7FF8000000000024(F64));
  if (pool->next->num_consts==5 && pool->next->float_consts[2](I64)==I64_MIN &&
      pool->next->float_consts[3](I64)==0x7FF8000000000023 &&
      pool->next->float_consts[4](I64)==0x7FF8000000000024)
    res|=0x1000000;
  cm=COCMiscNew(cc,CMT_JMP_TABLE);
  cm->jmp_table=CAlloc(24);
  cm=COCMiscNew(cc,CMT_ARRAY_DIM);
  cm->dim=CAlloc(sizeof(CArrayDim));
  cm->dim->next=CAlloc(sizeof(CArrayDim));
  COCDel(cc,&cc->coc);
  Free(fun);
  Free(cls);
  cc->htc.next=CAlloc(sizeof(CLexHashTableContext));
  CmpCtrlDel(cc);
  if (Fs->data_heap->used_u8s==used)
    res|=8388608;
  silent=Silent(TRUE);
  cc=CmpCtrlNew("done;",CCF_DONT_FREE_BUF);
  Lex(cc);
  COCInit(cc);
  cm=COCMiscNew(cc,CMT_ASM_LABEL);
  cm->str=StrNew("unused");
  cm->flags=CMF_DEFINED;
  if (COCGoToLabelFind(cc,"unused")==cm)
    res|=0x2000000;
  COCDel(cc,&cc->coc);
  if (cc->warning_cnt==1 && !cc->error_cnt)
    res|=0x4000000;
  COCInit(cc);
  cm=COCMiscNew(cc,CMT_GOTO_LABEL);
  cm->str=StrNew("missing");
  try {
    COCDel(cc,&cc->coc);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1)
      res|=0x8000000;
    Fs->catch_except=TRUE;
  }
  CmpCtrlDel(cc);
  Silent(silent);
  "Parser library %X DONE\n",res;
}
PrsLibProbe;
