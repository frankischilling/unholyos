// Floating-point emission from Terry A. Davis's Compiler/BackFA.HC.
#ifaot
import U0 CmpNoteFloatOp(CCmpCtrl *cc,CIntermediateCode *i,Bool push,Bool pop,I64 pos);
import U0 CmpSetFloatOpPushPop(CCmpCtrl *cc,CIntermediateCode *i,Bool *push,Bool *pop);
import U0 ICCopyTemplate(CCmpCtrl *cc,CIntermediateCode *i,I64 op,Bool off,Bool push,Bool pop,I64 pos);
#else
extern U0 CmpNoteFloatOp(CCmpCtrl *cc,CIntermediateCode *i,Bool push,Bool pop,I64 pos);
extern U0 CmpSetFloatOpPushPop(CCmpCtrl *cc,CIntermediateCode *i,Bool *push,Bool *pop);
extern U0 ICCopyTemplate(CCmpCtrl *cc,CIntermediateCode *i,I64 op,Bool off,Bool push,Bool pop,I64 pos);
#endif

U64 TplHash(CCmpCtrl *cc,CIntermediateCode *i,I64 mode)
{
  I64 j,k;
  U64 h=0xCBF29CE484222325;
  cc->pass=8;
  for (j=0;j<=CMP_TEMPLATE_ATAN;j++) {
    i->ic_cnt=0;
    i->ic_flags=ICF_CODE_FINAL;
    if (mode&1) i->ic_flags|=1<<ICf_DONT_PUSH_FLOAT0;
    if (mode&2) i->ic_flags|=1<<ICf_DONT_POP_FLOAT0;
    if (mode&4) i->ic_flags|=ICF_ALT_TEMPLATE;
    cc->cur_ic_float_op_num=0;
    ICCopyTemplate(cc,i,j,FALSE,TRUE,TRUE,2);
    h=(h^i->ic_cnt)*0x100000001B3;
    for (k=0;k<i->ic_cnt;k++)
      h=(h^i->ic_body[k])*0x100000001B3;
  }
  return h;
}

I64 TplChain(CCmpCtrl *cc,CIntermediateCode *a,CIntermediateCode *b)
{
  I64 res=0;
  Bool push,pop;
  cc->pass=7;
  cc->last_float_op_ic=NULL;
  cc->cur_ic_float_op_num=0;
  a->ic_code=IC_MUL;
  b->ic_code=IC_ADD;
  a->ic_flags=ICF_CODE_FINAL;
  CmpSetFloatOpPushPop(cc,a,&push,&pop);
  if (!push && !pop && !a->ic_flags) res|=1;
  CmpNoteFloatOp(cc,a,TRUE,TRUE,2);
  if (cc->last_float_op_ic==a && cc->last_float_op_pos==2) res|=2;
  if (!cc->last_ic_float_op_num && cc->cur_ic_float_op_num==1) res|=4;
  CmpNoteFloatOp(cc,a,TRUE,TRUE,3);
  if (Bt(&a->ic_flags,ICf_DONT_POP_FLOAT0) && Bt(&a->ic_flags,ICf_DONT_PUSH_FLOAT0+1))
    res|=8;
  if (cc->last_float_op_pos==3 && cc->last_ic_float_op_num==1) res|=16;
  a->ic_flags|=ICF_CODE_FINAL;
  a->res.reg=9;
  b->ic_flags=ICF_CODE_FINAL;
  cc->cur_ic_float_op_num=0;
  cc->dont_push_float=TRUE;
  CmpNoteFloatOp(cc,b,TRUE,TRUE,2);
  if (!(a->ic_flags&ICF_CODE_FINAL) && !(b->ic_flags&ICF_CODE_FINAL)) res|=32;
  if (Bt(&a->ic_flags,ICf_DONT_POP_FLOAT0+1) && Bt(&b->ic_flags,ICf_DONT_PUSH_FLOAT0))
    res|=64;
  if (b->ic_flags&ICF_ALT_TEMPLATE) res|=128;
  CmpNoteFloatOp(cc,b,TRUE,TRUE,1);
  CmpNoteFloatOp(cc,b,TRUE,TRUE,2);
  if (!(b->ic_flags&ICF_ALT_TEMPLATE)) res|=256;
  if (Bt(&b->ic_flags,ICf_DONT_PUSH_FLOAT0+2) && Bt(&b->ic_flags,ICf_DONT_POP_FLOAT0+1))
    res|=512;
  cc->pass=8;
  cc->cur_ic_float_op_num=1;
  CmpSetFloatOpPushPop(cc,b,&push,&pop);
  if (!push && pop) res|=1024;
  CmpSetFloatOpPushPop(cc,a,&push,&pop);
  if (push && pop) res|=2048;
  a->ic_cnt=0;
  ICCopyTemplate(cc,a,CMP_TEMPLATE_SQR,TRUE,TRUE,TRUE,2);
  if (a->ic_cnt==10 && cc->cur_ic_float_op_num==1) res|=4096;
  if (a->ic_body[0]==0x50 && a->ic_body[9]==0x58) res|=8192;
  ICCopyTemplate(cc,a,CMP_TEMPLATE_SQR,FALSE,TRUE,TRUE,2);
  if (a->ic_cnt==12 && a->ic_body[10]==0xD8 && a->ic_body[11]==0xC8) res|=16384;
  if (cc->cur_ic_float_op_num==2 && cc->last_float_op_ic==a) res|=32768;
  return res;
}

U0 BackTplProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode)),*b=CAlloc(sizeof(CIntermediateCode));
  I64 res=TplChain(cc,i,b);
  U64 v=TplHash(cc,i,0),w=TplHash(cc,i,1),x=TplHash(cc,i,2);
  U64 y=TplHash(cc,i,3),z=TplHash(cc,i,5);
  Free(i);
  Free(b);
  CmpCtrlDel(cc);
  "Back tpl %X %X %X %X\nTpl modes %X %X DONE\n",res,v,w,x,y,z;
}
BackTplProbe;
