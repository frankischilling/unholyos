// Assembler operands from Terry A. Davis's Compiler/Asm.HC and AsmLib.HC.
#ifaot
import Bool PrsAsmImm(CCmpCtrl *cc,CAsmArg *arg);
import U0 PrsAsmArg(CCmpCtrl *cc,CAsmArg *arg,Bool rel);
import I64 AsmMakeArgMask(CCmpCtrl *cc,CAsmArg *arg);
import Bool AsmStoreNum(CCmpCtrl *cc,CAsmNum2 *n,I64 cnt,Bool U8_avail);
import I64 AsmLexExpression(CCmpCtrl *cc);
import U0 PrsAsmDefine(CCmpCtrl *cc,I64 U8_cnt);
import U0 PrsBinFile(CCmpCtrl *cc);
import U0 AOTLocalsResolve(CCmpCtrl *cc);
#else
extern Bool PrsAsmImm(CCmpCtrl *cc,CAsmArg *arg);
extern U0 PrsAsmArg(CCmpCtrl *cc,CAsmArg *arg,Bool rel);
extern I64 AsmMakeArgMask(CCmpCtrl *cc,CAsmArg *arg);
extern Bool AsmStoreNum(CCmpCtrl *cc,CAsmNum2 *n,I64 cnt,Bool U8_avail);
extern I64 AsmLexExpression(CCmpCtrl *cc);
extern U0 PrsAsmDefine(CCmpCtrl *cc,I64 U8_cnt);
extern U0 PrsBinFile(CCmpCtrl *cc);
extern U0 AOTLocalsResolve(CCmpCtrl *cc);
#endif

CCmpCtrl *OperandNew(U8 *src,CAOTCtrl *ctrl)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF|CCF_ASM_EXPRESSIONS);
  cc->htc.hash_table_lst=cc->htc.local_hash_table=HashTableNew(16);
  cc->htc.local_hash_table->next=cc->htc.glbl_hash_table=HashTableNew(16);
  cc->htc.glbl_hash_table->next=cmp.asm_hash;
  cc->aotc=ctrl;
  Lex(cc);
  return cc;
}

U0 OperandDel(CCmpCtrl *cc)
{
  HashTableDel(cc->htc.local_hash_table);
  HashTableDel(cc->htc.glbl_hash_table);
  CmpCtrlDel(cc);
}

U0 AsmOperandProbe()
{
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CCmpCtrl *cc;
  CAsmArg *a=&ctrl->arg1;
  CAsmIns ins;
  CAsmNum2 *n=&ins.disp;
  CAOTAbsAddr *addr;
  CHashExport *sym;
  I64 mask,res=0;
  Bool silent;
  U8 *b;
  ctrl->bin=CAlloc(sizeof(CAOTBinBlk));
  b=ctrl->bin->body;
  ctrl->seg_size=64;
  if (sizeof(CAsmNum2)==57 && CAsmNum2.imm_flag==56 && sizeof(CAsmIns)==170 &&
      CAsmIns.disp==65 && CAsmIns.U8_cnt==122 && CAsmIns.has_REX==162)
    res|=1;
  if (ARGT_NONE==0 && ARGT_UIMM64==11 && ARGT_SREG==39 && ARGT_XMM0==55)
    res|=2;
  cc=OperandNew("RAX,CL,FS,U32 12[RAX+RCX*4],[RSP],0[RBX];",ctrl);
  PrsAsmArg(cc,a,FALSE);
  if (a->size==8 && a->reg1==REG_RAX && a->reg1_type==REGT_R64 &&
      a->reg2==REG_NONE && a->seg==REG_NONE && a->scale==1 && cc->token==',')
    res|=4;
  if (AsmMakeArgMask(cc,a)==(1<<ARGT_RAX|1<<ARGT_R64|1<<ARGT_RM64))
    res|=8;
  Lex(cc);
  PrsAsmArg(cc,a,FALSE);
  mask=AsmMakeArgMask(cc,a);
  if (a->size==1 && a->reg1==REG_RCX && mask&(1<<ARGT_CL))
    res|=16;
  Lex(cc);
  PrsAsmArg(cc,a,FALSE);
  if (a->just_seg && a->seg==4 && AsmMakeArgMask(cc,a)==(1<<ARGT_FS|1<<ARGT_SREG))
    res|=32;
  Lex(cc);
  PrsAsmArg(cc,a,FALSE);
  if (a->indirect && a->size==4 && a->imm_or_off_present && a->num.i==12)
    res|=64;
  if (a->reg1==REG_RCX && a->reg2==REG_RAX && a->scale==4 &&
      AsmMakeArgMask(cc,a)==(1<<ARGT_M32|1<<ARGT_RM32))
    res|=128;
  Lex(cc);
  PrsAsmArg(cc,a,FALSE);
  if (a->indirect && a->reg1==REG_RSP && a->reg2==REG_RSP)
    res|=256;
  Lex(cc);
  PrsAsmArg(cc,a,FALSE);
  if (a->imm_or_off_present && AsmMakeArgMask(cc,a) && !a->imm_or_off_present)
    res|=512;
  a->reg1_type=REGT_FSTK;
  a->reg1=0;
  if (AsmMakeArgMask(cc,a)==(1<<ARGT_ST0|1<<ARGT_STI))
    res|=1024;
  a->reg1=3;
  if (AsmMakeArgMask(cc,a)==(1<<ARGT_STI))
    res|=2048;
  OperandDel(cc);
  cc=OperandNew("6*7,41+1;",ctrl);
  if (AsmLexExpression(cc)==42 && cc->token==',')
    res|=4096;
  Lex(cc);
  MemSet(a,0,sizeof(CAsmArg));
  if (PrsAsmImm(cc,a) && a->num.i==42 && !a->num.machine_code &&
      a->imm_or_off_present && cc->token==';')
    res|=8192;
  a->reg1=a->reg2=a->seg=REG_NONE;
  a->scale=1;
  a->num.i=-128;
  if (AsmMakeArgMask(cc,a)==0x8FE)
    res|=16384;
  a->num.i=-129;
  if (AsmMakeArgMask(cc,a)==0x8EE)
    res|=32768;
  a->num.i=128;
  if (AsmMakeArgMask(cc,a)==0xFEE)
    res|=65536;
  a->num.i=0xFFFFFFFF;
  if (AsmMakeArgMask(cc,a)==0xC8E)
    res|=131072;
  a->num.i=0x100000000;
  if (AsmMakeArgMask(cc,a)==0x88E)
    res|=262144;
  MemSet(&ins,0,sizeof(CAsmIns));
  n->U8_cnt=1;
  n->num.i=0x123;
  n->imm_flag=TRUE;
  n->num.abs_cnts.abs_addres=1;
  if (AsmStoreNum(cc,n,3,FALSE) && ctrl->rip==3 && b[0]==0x23 && b[2]==0x23)
    res|=524288;
  addr=ctrl->abss;
  if (addr->rip==2 && addr->type==AAT_ADD_U8 && addr->next->rip==1 &&
      !addr->next->next->rip && !addr->next->next->next)
    res|=0x100000;
  n->U8_cnt=2;
  n->imm_flag=FALSE;
  n->num.i=42;
  n->rel=300;
  n->num.abs_cnts.c_addres=1;
  if (AsmStoreNum(cc,n,1,FALSE) && n->num.i==-258 && b[3]==254 && b[4]==254 &&
      ctrl->abss->type==AAT_SUB_U16 && ctrl->abss->rip==3)
    res|=0x200000;
  n->U8_cnt=4;
  n->num.i=42;
  n->rel=4;
  silent=Silent(TRUE);
  if (!AsmStoreNum(cc,n,2,TRUE) && b[5]==38 && ctrl->rip==9 && cc->warning_cnt==1)
    res|=0x400000;
  Silent(silent);
  if (ctrl->abss->type==AAT_SUB_U32 && ctrl->abss->rip==5)
    res|=0x800000;
  n->U8_cnt=8;
  n->imm_flag=TRUE;
  n->num.i=0x123456789ABCDEF0;
  if (AsmStoreNum(cc,n,1,FALSE) && b[9]==0xF0 && b[16]==0x12 &&
      ctrl->abss->type==AAT_ADD_U64)
    res|=0x1000000;
  n->num.abs_cnts.abs_addres=2;
  addr=ctrl->abss;
  if (AsmStoreNum(cc,n,1,FALSE) && ctrl->abss==addr && ctrl->num_bin_U8s==25)
    res|=0x2000000;
  OperandDel(cc);
  cc=OperandNew("@@future+5;",ctrl);
  PrsAsmArg(cc,a,FALSE);
  if (a->num.local_asm_undef_hash && a->num.machine_code && !cc->asm_undef_hash &&
      !a->num.glbl_asm_undef_hash && a->size==4 && a->num.abs_cnts.abs_addres==1)
    res|=0x4000000;
  if (a->num.local_asm_undef_hash) {
    sym=a->num.local_asm_undef_hash->hash;
    MemCpy(&n->num,&a->num,sizeof(CAsmNum));
    n->U8_cnt=4;
    if (AsmStoreNum(cc,n,1,FALSE) && ctrl->local_unresolved->rip==25 &&
        ctrl->abss->type==AAT_ADD_U32)
      res|=0x8000000;
    sym->type&=~HTF_UNRESOLVED;
    sym->val=37;
    AOTLocalsResolve(cc);
    if (b[25]==42 && !b[26] && !ctrl->local_unresolved && ctrl->rip==29)
      res|=0x10000000;
  }
  OperandDel(cc);
  cc=OperandNew("\"B:/Operand\";123",ctrl);
  if (FileWrite("B:/Operand.BIN","abc",3)) {
    PrsBinFile(cc);
    if (b[29]=='a' && b[30]=='b' && b[31]=='c' && ctrl->rip==32)
      res|=0x20000000;
    if (cc->token==TK_I64 && cc->cur_i64==123)
      res|=0x40000000;
  }
  silent=Silent(TRUE);
  n->num.local_asm_undef_hash=NULL;
  n->U8_cnt=4;
  n->num.i=0x80000000;
  n->imm_flag=FALSE;
  n->rel=0;
  try {
    AsmStoreNum(cc,n,1,FALSE);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1 && ctrl->rip==32)
      res|=0x80000000;
    Fs->catch_except=TRUE;
  }
  Silent(silent);
  OperandDel(cc);
  cc=OperandNew("\"AB\",2 DUP(0x1234),0 DUP(99),1+2,@@finish+1;7",ctrl);
  PrsAsmDefine(cc,2);
  if (b[32]=='A' && b[33]=='B' && b[34]==0x34 && b[35]==0x12)
    res|=0x100000000;
  if (b[36]==0x34 && b[37]==0x12 && b[38]==3 && !b[39])
    res|=0x200000000;
  if (cc->token==TK_I64 && cc->cur_i64==7 && ctrl->rip==42 &&
      ctrl->local_unresolved && ctrl->local_unresolved->rip==40 &&
      ctrl->abss->rip==40 && ctrl->abss->type==AAT_ADD_U16)
    res|=0x400000000;
  sym=HashFind("@@finish",cc->htc.local_hash_table,HTT_EXPORT_SYS_SYM);
  if (sym) {
    sym->type&=~HTF_UNRESOLVED;
    sym->val=0x123;
    AOTLocalsResolve(cc);
    if (b[40]==0x24 && b[41]==1 && ctrl->num_bin_U8s==42)
      res|=0x800000000;
  }
  OperandDel(cc);
  cc=OperandNew("end;",ctrl);
  ctrl->rip=AOT_BIN_BLK_SIZE-3;
  MemSet(n,0,sizeof(CAsmNum2));
  n->imm_flag=TRUE;
  n->U8_cnt=8;
  n->num.i=0x8877665544332211;
  if (AsmStoreNum(cc,n,8194,FALSE) && ctrl->rip==2*AOT_BIN_BLK_SIZE+13 &&
      ctrl->num_bin_U8s==ctrl->rip)
    res|=0x1000000000;
  if (!b[AOT_BIN_BLK_SIZE-4] && b[AOT_BIN_BLK_SIZE-3]==0x11 &&
      b[AOT_BIN_BLK_SIZE-1]==0x33)
    res|=0x2000000000;
  b=ctrl->bin->next->body;
  if (b[0]==0x44 && b[4]==0x88 && b[5]==0x11 && b[AOT_BIN_BLK_SIZE-1]==0x33)
    res|=0x4000000000;
  b=ctrl->bin->next->next->body;
  if (b[0]==0x44 && b[5]==0x11 && b[12]==0x88 && !b[13])
    res|=0x8000000000;
  OperandDel(cc);
  LinkedLstDel(ctrl->abss);
  LinkedLstDel(ctrl->bin);
  Free(ctrl);
  "Asm operand %X DONE\n",res;
}
AsmOperandProbe;
