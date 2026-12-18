// Exercise the entry points in Terry A. Davis's Compiler/AsmResolve.HC.
#ifaot
import U0 AsmResolve(CCmpCtrl *cc,CAsmUnresolvedRef *ref,U8 *label,Bool undefined);
import U0 AsmUnresolvedAdd(CCmpCtrl *cc,U8 *code,I64 type,I64 rip,I64 rel_rip,
    CAsmUndefHash *local,CAsmUndefHash *glbl,I64 line_num,Bool U8_avail);
import U0 AOTLocalsResolve(CCmpCtrl *cc);
import U0 AOTGlblsResolve(CCmpCtrl *cc,CAOT *aot);
#else
extern U0 AsmResolve(CCmpCtrl *cc,CAsmUnresolvedRef *ref,U8 *label,Bool undefined);
extern U0 AsmUnresolvedAdd(CCmpCtrl *cc,U8 *code,I64 type,I64 rip,I64 rel_rip,
    CAsmUndefHash *local,CAsmUndefHash *glbl,I64 line_num,Bool U8_avail);
extern U0 AOTLocalsResolve(CCmpCtrl *cc);
extern U0 AOTGlblsResolve(CCmpCtrl *cc,CAOT *aot);
#endif

U8 *ResolveCode()
{
  I64 type;
  CCmpCtrl *cc=CmpCtrlNew("40+2;",CCF_DONT_FREE_BUF);
  U8 *code;
  Lex(cc);
  code=LexStmt2Bin(cc,&type);
  CmpCtrlDel(cc);
  return code;
}

CAsmUndefHash *ResolveNode(CHashExport *sym)
{
  CAsmUndefHash *node=CAlloc(sizeof(CAsmUndefHash));
  node->hash=sym;
  return node;
}

U0 AsmResolveProbe()
{
  I64 res=0,n=AOT_BIN_BLK_SIZE;
  CCmpCtrl *cc=CmpCtrlNew("label;",CCF_DONT_FREE_BUF);
  CAOT *aot=CAlloc(sizeof(CAOT));
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CAOTBinBlk *blk=CAlloc(sizeof(CAOTBinBlk));
  CAsmUnresolvedRef ref,*use;
  CAOTImportExport *ie,*head=&aot->next_ie;
  CHashTable *table=HashTableNew(16);
  CHashExport *sym,*alias,*jump,*constant;
  CHashGlblVar *var;
  CHashFun *fun;
  Bool silent;
  U8 *b=blk->body;
  Lex(cc);
  QueInit(head);
  cc->aot=aot;
  cc->aotc=ctrl;
  ctrl->bin=blk;
  ctrl->rip=17;
  cc->htc.glbl_hash_table=table;
  cc->htc.hash_table_lst=cc->htc.local_hash_table=HashTableNew(16);
  cc->htc.local_hash_table->next=table;
  if (sizeof(CExternUsage)==16 && CExternUsage.rip==8 &&
      sizeof(CAsmUndefHash)==16 && sizeof(CAsmUnresolvedRef)==74)
    res|=1;
  MemSet(&ref,0,sizeof(CAsmUnresolvedRef));
  ref.machine_code=ResolveCode;
  ref.type=IET_REL_I8;
  ref.rel_rip=170;
  AsmResolve(cc,&ref,"low",FALSE);
  if (b[0]==128 && ctrl->num_bin_U8s==1)
    res|=2;
  ref.rip=1;
  ref.rel_rip=-85;
  AsmResolve(cc,&ref,"high",FALSE);
  if (b[1]==127 && ctrl->num_bin_U8s==2)
    res|=4;
  ref.rip=2;
  ref.rel_rip=32810;
  ref.type=IET_REL_I16;
  AsmResolve(cc,&ref,"low",FALSE);
  if (!b[2] && b[3]==128 && ctrl->num_bin_U8s==4)
    res|=8;
  ref.rip=4;
  ref.rel_rip=-32725;
  AsmResolve(cc,&ref,"high",FALSE);
  if (b[4]==255 && b[5]==127 && ctrl->num_bin_U8s==6)
    res|=16;
  ref.rip=6;
  ref.type=IET_IMM_U16;
  AsmResolve(cc,&ref,"imm",FALSE);
  if (b[6]==42 && !b[7] && ctrl->num_bin_U8s==8)
    res|=32;
  ref.rip=n-3;
  ref.type=IET_REL_I64;
  ref.rel_rip=44;
  AsmResolve(cc,&ref,"back",FALSE);
  if (b[n-3]==254 && b[n-1]==255 && blk->next &&
      blk->next->body[0]==255 && blk->next->body[4]==255 && !blk->next->body[5])
    res|=64;
  if (ctrl->num_bin_U8s==n+5 && ctrl->rip==17)
    res|=128;
  sym=CAlloc(sizeof(CHashExport));
  sym->str=StrNew("local");
  sym->type=HTT_EXPORT_SYS_SYM;
  HashAdd(sym,cc->htc.local_hash_table);
  AsmUnresolvedAdd(cc,ResolveCode,IET_REL_I16,8,512,ResolveNode(sym),NULL,37,TRUE);
  use=ctrl->local_unresolved;
  if (use && !use->next && use->line_num==37 && use->U8_avail && use->aot==aot &&
      use->asm_undef_hash->hash==sym && use->rip==8 && use->rel_rip==512)
    res|=256;
  AOTLocalsResolve(cc);
  if (!ctrl->local_unresolved && b[8]==42 && b[9]==254)
    res|=512;
  if (cc->htc.hash_table_lst==cc->htc.local_hash_table &&
      cc->htc.local_hash_table->next==table && cc->htc.local_hash_table->mask==15 &&
      !HashFind("local",cc->htc.hash_table_lst,HTT_EXPORT_SYS_SYM))
    res|=1024;
  sym=CAlloc(sizeof(CHashExport));
  sym->str=StrNew("alias");
  sym->type=HTT_EXPORT_SYS_SYM|HTF_IMPORT|HTF_UNRESOLVED|HTF_IMM;
  sym->use_cnt=2;
  sym->import_name=StrNew("actual");
  HashAdd(sym,table);
  AsmUnresolvedAdd(cc,ResolveCode,IET_IMM_U32,10,21,NULL,ResolveNode(sym),41,FALSE);
  AsmUnresolvedAdd(cc,ResolveCode,IET_REL_I32,14,101,NULL,ResolveNode(sym),42,FALSE);
  use=ctrl->glbl_unresolved;
  if (use && use->next && use->line_num==42 && use->next->line_num==41)
    res|=2048;
  if (use->imm_flag && !StrCmp(use->str,"alias") && use->str!=sym->str)
    res|=4096;
  fun=CAlloc(sizeof(CHashFun));
  fun->str=StrNew("target");
  fun->src_link=StrNew("file,15");
  fun->type=HTT_FUN|HTF_EXPORT|HTF_RESOLVE;
  fun->exe_addr=128;
  fun->ext_lst=CAlloc(sizeof(CExternUsage));
  fun->ext_lst->rip=20;
  HashAdd(fun,table);
  alias=CAlloc(sizeof(CHashExport));
  alias->str=StrNew("target");
  alias->type=HTT_EXPORT_SYS_SYM|HTF_UNRESOLVED;
  HashAdd(alias,table);
  AsmUnresolvedAdd(cc,ResolveCode,IET_REL_I32,24,43,NULL,ResolveNode(alias),44,FALSE);
  jump=CAlloc(sizeof(CHashExport));
  jump->str=StrNew("exit");
  jump->type=HTT_EXPORT_SYS_SYM|HTF_UNRESOLVED;
  HashAdd(jump,table);
  cc->htc.local_var_lst=fun;
  AsmUnresolvedAdd(cc,ResolveCode,IET_REL_I32,32,36,NULL,ResolveNode(jump),45,FALSE);
  constant=CAlloc(sizeof(CHashExport));
  constant->str=StrNew("constant");
  constant->type=HTT_EXPORT_SYS_SYM|HTF_EXPORT|HTF_IMM;
  constant->val=345;
  HashAdd(constant,table);
  var=CAlloc(sizeof(CHashGlblVar));
  var->str=StrNew("storage");
  var->type=HTT_GLBL_VAR|HTF_EXPORT;
  var->data_addr_rip=456;
  HashAdd(var,table);
  AOTGlblsResolve(cc,aot);
  cc->htc.local_var_lst=NULL;
  var->data_addr_rip=0;
  if (!sym->ie_lst && b[10]==42 && b[14]==42 && !b[17])
    res|=8192;
  if (b[20]==104 && !b[21] && !b[22] && !b[23])
    res|=16384;
  if (!(alias->type&HTF_UNRESOLVED) && alias->val==128 && b[24]==255 && b[27]==255)
    res|=32768;
  if (jump->use_cnt==1 && jump->type&HTF_GOTO_LABEL && !jump->ie_lst && b[32]==42)
    res|=0x1000000;
  ie=head->next;
  while (ie!=head) {
    if (ie->type==IET_IMM_U32 && ie->rip==10 && ie->aot==aot &&
        ie->next!=head && ie->next->last==ie && ie->next->rip==14 &&
        !StrCmp(ie->str,"actual") && ie->str!=sym->import_name)
      res|=65536;
    if (ie->type==IET_REL_I32 && ie->rip==14 && !ie->str && ie->aot==aot)
      res|=131072;
    if (ie->type==IET_REL32_EXPORT && ie->rip==128 && !StrCmp(ie->str,"target"))
      res|=262144;
    if (ie->src_link && ie->src_link!=fun->src_link && !StrCmp(ie->src_link,"file,15"))
      res|=524288;
    if (ie->rip==32 && ie->flags&IEF_GOTO_LABEL && !StrCmp(ie->str,"exit"))
      res|=0x2000000;
    if (ie->type==IET_IMM32_EXPORT && ie->rip==345 && !StrCmp(ie->str,"constant"))
      res|=0x4000000;
    if (ie->type==IET_REL32_EXPORT && ie->rip==456 && !StrCmp(ie->str,"storage"))
      res|=0x8000000;
    QueRem(ie);
    Free(ie->str);
    Free(ie->src_link);
    Free(ie);
    ie=head->next;
  }
  if (aot->last_ie==head && ctrl->rip==17 && ctrl->num_bin_U8s==n+5)
    res|=1048576;
  silent=Silent(TRUE);
  ref.rip=28;
  ref.rel_rip=171;
  ref.type=IET_REL_I8;
  try {
    AsmResolve(cc,&ref,"far",FALSE);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1)
      res|=2097152;
    Fs->catch_except=TRUE;
  }
  Silent(silent);
  if (!b[28] && !cc->warning_cnt)
    res|=4194304;
  ref.type=IET_REL_I32;
  ref.rel_rip=0x100000001;
  AsmResolve(cc,&ref,"wide",FALSE);
  if (b[28]==41 && !b[29] && !b[30] && !b[31] && ctrl->rip==17 &&
      ctrl->num_bin_U8s==n+5)
    res|=8388608;
  Free(ref.machine_code);
  HashTableDel(cc->htc.local_hash_table);
  HashTableDel(table);
  LinkedLstDel(blk);
  Free(ctrl);
  Free(aot);
  CmpCtrlDel(cc);
  "Asm resolve %X DONE\n",res;
}
AsmResolveProbe;
