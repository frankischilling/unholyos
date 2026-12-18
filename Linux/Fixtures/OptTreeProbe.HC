// Linked optimizer records from Terry A. Davis's Compiler/OptPass012.HC.
#ifaot
import CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import CIntermediateCode *OptPass012(CCmpCtrl *cc);
#else
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CIntermediateCode *OptPass012(CCmpCtrl *cc);
#endif

CIntermediateCode *TreeNode(CCmpCtrl *cc,I64 op,I64 val=0,I64 raw=RT_I64,I64 flags=0)
{
  return ICAdd(cc,op,val,cmp.internal_types[raw],flags);
}

U64 TreeHash(CCmpCtrl *cc,I64 raw)
{
  I64 op,j,a,b,lit=IC_IMM_I64;
  U64 h=1;
  CIntermediateCode *i;
  if (raw==RT_F64) lit=IC_IMM_F64;
  for (j=0;j<4;j++) {
    a=-12345+j*4115;
    b=3+j*21;
    if (raw==RT_F64) {
      a=0xC02D000000000000+j;
      b=0x4002000000000000+j;
      if (j==3) a=0;
    }
    for (op=IC_COM;op<=IC_XOR_XOR;op++)
      if (op>=IC_COM && op<=IC_UNARY_MINUS ||
          op>=IC_SHL && op<=IC_SHR_CONST ||
          op>=IC_MUL && op<=IC_SUB ||
          op>=IC_EQU_EQU && op<=IC_LESS_EQU ||
          op>=IC_AND_AND) {
        COCInit(cc);
        TreeNode(cc,lit,a,raw,ICF_LOCK);
        if (op==IC_SHL || op==IC_SHR || op>=IC_MUL)
          TreeNode(cc,lit,b,raw);
        TreeNode(cc,op,3,raw);
        i=OptPass012(cc);
        h=h*65599+i->ic_code;
        h=h*65599+i->ic_data;
        h=h*65599+i->ic_flags;
        h=h*65599+i->ic_class->raw_type;
        if (raw!=RT_F64 || op<IC_AND_AND)
          h=h*65599+i->ic_class2->raw_type;
        COCDel(cc,&cc->coc);
      }
  }
  return h;
}

I64 TreeChain(CCmpCtrl *cc)
{
  I64 res=0;
  CIntermediateCode *a,*b,*c,*d,*i;
  COCInit(cc);
  cc->pass=0;
  a=TreeNode(cc,IC_IMM_I64,27,RT_I16);
  b=TreeNode(cc,IC_IMM_F64,0x4008000000000000,RT_F64);
  i=TreeNode(cc,IC_SUB);
  MemSet(&i->arg1,0x55,3*sizeof(CICArg)+1);
  if (OptPass012(cc)==i && cc->ps->ptr==2 && !cc->ps->ptr2) res|=1;
  if (i->t.arg1_tree==a && i->t.arg2_tree==b) res|=2;
  if (i->t.arg1_class==cmp.internal_types[RT_I16] && i->t.arg2_class==b->ic_class) res|=4;
  if (!i->arg1.type && !i->arg2.reg && !i->res.disp && !i->arg1_type_pointed_to) res|=8;
  if (i->ic_class->raw_type==RT_F64 && i->ic_class2==i->ic_class) res|=16;
  if (i->ic_code==IC_IMM_F64 && a->ic_data==0x403B000000000000) res|=32;
  cc->pass=2;
  OptPass012(cc);
  if (i->ic_code==IC_IMM_F64 && i->ic_data==0x4038000000000000) res|=64;
  if (a->ic_code==IC_NOP1 && b->ic_code==IC_NOP1 && !a->ic_flags) res|=128;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  a=TreeNode(cc,IC_RBP,-8);
  b=TreeNode(cc,IC_IMM_I64,5);
  c=TreeNode(cc,IC_SUB);
  d=TreeNode(cc,IC_IMM_I64,3);
  i=TreeNode(cc,IC_ADD);
  OptPass012(cc);
  if (b->ic_data==2 && c->ic_code==IC_SUB && c->t.arg1_tree==a) res|=256;
  if (d->ic_code==IC_NOP1 && i->ic_code==IC_NOP1) res|=512;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  a=TreeNode(cc,IC_RBP,-8);
  b=TreeNode(cc,IC_IMM_I64,4);
  c=TreeNode(cc,IC_MUL);
  d=TreeNode(cc,IC_IMM_I64,8);
  i=TreeNode(cc,IC_MUL);
  cc->pass=1;
  OptPass012(cc);
  if (c->ic_code==IC_SHL_CONST && c->ic_data==2) res|=1024;
  if (i->ic_code==IC_SHL_CONST && i->ic_data==3) res|=2048;
  cc->pass=2;
  OptPass012(cc);
  if (i->ic_data==5 && c->ic_code==IC_NOP1) res|=4096;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  TreeNode(cc,IC_ABS_ADDR,0xABC0);
  TreeNode(cc,IC_IMM_I64,0xD);
  i=TreeNode(cc,IC_ADD);
  OptPass012(cc);
  if (i->ic_code==IC_ABS_ADDR && i->ic_data==0xABCD) res|=8192;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  a=TreeNode(cc,IC_IMM_I64,9);
  b=TreeNode(cc,IC_IMM_I64,0);
  i=TreeNode(cc,IC_DIV);
  OptPass012(cc);
  if (i->ic_code==IC_DIV && i->t.arg1_tree==a && i->t.arg2_tree==b) res|=16384;
  if (b->ic_code==IC_IMM_I64 && cc->ps->ptr==2) res|=32768;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  TreeNode(cc,IC_IMM_F64,0,RT_F64);
  i=TreeNode(cc,IC_NOT,,RT_F64);
  OptPass012(cc);
  if (i->ic_code==IC_IMM_F64 && i->ic_data==1) res|=65536;
  COCDel(cc,&cc->coc);
  COCInit(cc);
  TreeNode(cc,IC_IMM_F64,0xBFF0000000000000,RT_F64);
  a=TreeNode(cc,IC_SHR_CONST,3,RT_F64);
  b=TreeNode(cc,IC_SHL_CONST,5,RT_F64);
  i=TreeNode(cc,IC_UNARY_MINUS,,RT_F64);
  OptPass012(cc);
  if (a->ic_data==0xBFF0000000000000) res|=131072;
  if (b->ic_data==0xBFF0000000000000) res|=262144;
  if (i->ic_data==0x3FF0000000000000) res|=524288;
  COCDel(cc,&cc->coc);
  return res;
}

U0 OptTreeProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  I64 res=TreeChain(cc);
  U64 a=TreeHash(cc,RT_I64),b=TreeHash(cc,RT_U64),c=TreeHash(cc,RT_F64);
  CmpCtrlDel(cc);
  "Opt tree %X %X %X %X DONE\n",res,a,b,c;
}
OptTreeProbe;
