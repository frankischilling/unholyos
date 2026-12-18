// Linked optimizer records from Terry A. Davis's Compiler/PrsLib.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
import U8 *COCCompile(CCmpCtrl *cc,I64 *size,CDbgInfo **dbg,I64 *type);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 type);
extern U8 *COCCompile(CCmpCtrl *cc,I64 *size,CDbgInfo **dbg,I64 *type);
#endif

U0 OcPush(CCmpCtrl *cc,I64 op,I64 data=0,I64 ty=RT_I64)
{
  ICAdd(cc,op,data,cmp.internal_types[ty]);
}

U64 OcHash(U8 *buf,I64 size,U64 h)
{
  I64 j;
  h=(h^size)*0x100000001B3;
  for (j=0;j<size;j++)
    h=(h^buf[j])*0x100000001B3;
  return h;
}

I64 OcExpr(CCmpCtrl *cc)
{
  I64 size,ty,res=0;
  U8 *code;
  CDbgInfo *dbg=NULL;
  cc->min_line=cc->last_line_num=10;
  cc->max_line=13;
  COCInit(cc);
  OcPush(cc,IC_IMM_I64,11);
  OcPush(cc,IC_IMM_I64,7);
  OcPush(cc,IC_MUL);
  OcPush(cc,IC_IMM_I64,13);
  OcPush(cc,IC_SUB);
  ICAdd(cc,IC_RETURN_VAL,0,NULL);
  cc->last_line_num=13;
  ICAdd(cc,IC_RET,0,NULL);
  code=COCCompile(cc,&size,&dbg,&ty);
  if (cc->pass==10 && size>1 && code[size-1]==0xC3) res|=1;
  if (ty==RT_I64 && Call(code)==64) res|=2;
  if (dbg && dbg->min_line==10 && dbg->max_line==13 && dbg->body[0]==code) res|=4;
  if (!dbg->body[1] && dbg->body[3]==code+size-1 && dbg->body[4]==code+size) res|=8;
  Free(dbg);
  Free(code);
  COCInit(cc);
  OcPush(cc,IC_IMM_F64,0x4004000000000000,RT_F64);
  OcPush(cc,IC_IMM_I64,4);
  OcPush(cc,IC_MUL,0,RT_F64);
  ICAdd(cc,IC_RETURN_VAL,0,NULL);
  ICAdd(cc,IC_RET,0,NULL);
  code=COCCompile(cc,&size,NULL,&ty);
  if (ty==RT_F64) res|=16;
  if (Call(code)==0x4024000000000000) res|=32;
  if (!cc->ps->ptr && cc->saved_pass_trace==cc->pass_trace) res|=64;
  if (cc->coc.coc_head.ic_last_start==-1 && !cc->coc.coc_head.ic_cnt) res|=128;
  Free(code);
  return res;
}

I64 OcFrame(CCmpCtrl *cc,Bool reg_arg)
{
  CHashFun *f=CAlloc(sizeof(CHashFun)),*save=Fs->last_fun;
  CMemberLst *m=CAlloc(sizeof(CMemberLst));
  CCodeMisc *lb;
  CDbgInfo *dbg=NULL;
  I64 size,res=0;
  I64 (*fn)(I64);
  U8 *code;
  COCInit(cc);
  f->return_class=cmp.internal_types[RT_I64];
  f->arg_cnt=f->member_cnt=1;
  f->flags=1<<Ff_ARGPOP;
  f->member_lst_and_root=m;
  m->str="Value";
  m->member_class=f->return_class;
  m->size=8;
  m->offset=16;
  m->reg=REG_NONE;
  if (reg_arg) m->reg=REG_RSI;
  cc->htc.fun=f;
  ICAdd(cc,IC_ENTER,0,NULL);
  lb=COCMiscNew(cc,CMT_LABEL);
  OcPush(cc,IC_RBP);
  OcPush(cc,IC_IMM_I64,16);
  OcPush(cc,IC_ADD);
  OcPush(cc,IC_DEREF);
  OcPush(cc,IC_IMM_I64,7);
  OcPush(cc,IC_MUL);
  OcPush(cc,IC_IMM_I64,3);
  OcPush(cc,IC_ADD);
  OcPush(cc,IC_RETURN_VAL);
  ICAdd(cc,IC_JMP,lb,NULL);
  ICAdd(cc,IC_LABEL,lb,NULL);
  OcPush(cc,IC_LEAVE);
  code=COCCompile(cc,&size,&dbg,NULL);
  if (Fs->last_fun==f && *(code)(U32 *)==0xEC8B4855) res|=1;
  Fs->last_fun=save;
  if (size>7 && code[size-3]==0xC2 && code[size-2]==8 && !code[size-1]) res|=2;
  if (dbg->body[4]==code+size && ToBool(f->used_reg_mask&1<<REG_RSI)==reg_arg) res|=4;
  fn=code;
  if (res&2 && (*fn)(5)==38 && (*fn)(-9)==-60) res|=8;
  Free(dbg);
  Free(code);
  cc->htc.fun=NULL;
  Free(m);
  Free(f);
  return res;
}

U64 OcSweep(CCmpCtrl *cc)
{
  U64 h=0xCBF29CE484222325;
  I64 j,k,size;
  U8 *buf;
  static I64 ops[16]={IC_MUL,IC_DIV,IC_MOD,IC_ADD,IC_SUB,IC_SHL,IC_SHR,IC_AND,
      IC_OR,IC_XOR,IC_LESS,IC_GREATER,IC_EQU_EQU,IC_NOT_EQU,IC_LESS_EQU,IC_GREATER_EQU};
  static I64 values[8]={-130,-2,1,2,7,63,256,0x100000001};
  for (j=0;j<16;j++)
    for (k=0;k<64;k++) {
      COCInit(cc);
      OcPush(cc,IC_IMM_I64,values[k>>3]);
      OcPush(cc,IC_IMM_I64,values[k&7]);
      OcPush(cc,ops[j]);
      ICAdd(cc,IC_RETURN_VAL,0,NULL);
      ICAdd(cc,IC_RET,0,NULL);
      buf=COCCompile(cc,&size,NULL,NULL);
      h=OcHash(buf,size,h);
      h=(h^Call(buf))*0x100000001B3;
      Free(buf);
    }
  return h;
}

U0 OptCodeProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  I64 res=OcExpr(cc);
  res|=OcFrame(cc,FALSE)<<8;
  res|=OcFrame(cc,TRUE)<<12;
  U64 h=OcSweep(cc);
  CmpCtrlDel(cc);
  "Opt code %X %X DONE\n",res,h;
}
OptCodeProbe;
