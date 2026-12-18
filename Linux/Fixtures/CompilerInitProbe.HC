// Compare Terry A. Davis's Compiler/CompilerB.HH and Compiler/CMain.HC.
// Save the caller's tables before reloading the compiler in this guest.
U0 CompilerInitProbe()
{
  CCmpGlbls old;
  CUAsmGlbls saved;
  CHashTable *chain=adam_task->hash_table->next,*task=Fs->hash_table,*tmp,*table;
  CHashFun *f=HashFind("CInit",task,HTT_FUN);
  CHashDefineStr *d;
  CHashOpcode *op;
  I64 noreg top=0,after=0;
  I64 res=0,i;
  U8 *dir=DirCur;
  if (f && f->exe_addr && f->arg_cnt==1 && f->flags==(1<<Ff_RET1) &&
      !(f->type&HTF_PUBLIC) && !f->import_name && f->idx && !StrCmp(f->idx,"Compiler"))
    res|=1;
#ifjit
  if (f && f->exe_addr!=&CInit)
    res=0;
#endif
  if (Cd("::/Compiler")) {
    MemCpy(&old,&cmp,sizeof(CCmpGlbls));
    MemCpy(&saved,&uasm,sizeof(CUAsmGlbls));
    tmp=HashTableNew(64);
    tmp->next=task;
    Fs->hash_table=tmp;
    top=GetRSP;
    CInit(FALSE);
    after=GetRSP;
    // CompilerB.HH supplies one argument. CMain.HC returns without popping it.
    if (top-after==8) {
      asm {
        ADD RSP,8
      }
    }
    table=cmp.asm_hash;
    if (table!=old.asm_hash && table==adam_task->hash_table->next)
      res|=2;
    if (cmp.ic_nop.next==&cmp.ic_nop && cmp.ic_nop.last==&cmp.ic_nop &&
        cmp.ic_nop.ic_code==IC_NOP1 && cmp.ic_nop.ic_class==old.internal_types[RT_I64])
      res|=4;
    if (cmp.binary_ops!=old.binary_ops && !MemCmp(cmp.binary_ops,old.binary_ops,4*TK_TKS_NUM) &&
        cmp.dual_U16_tokens1!=old.dual_U16_tokens1 && cmp.to_reg_vars_map!=old.to_reg_vars_map)
      res|=8;
    d=HashFind("ST_ARG_TYPES",tmp,HTT_DEFINE_STR);
    if (d && d->cnt==56)
      res|=16;
    op=HashFind("MOV",table,HTT_OPCODE);
    if (op && op->inst_entry_cnt==31 && op->ins[0].opcode[0]==0xA1)
      res|=32;
    if (uasm.table_64_entries==909 && uasm.table_64!=saved.table_64 &&
        uasm.table_16_32_entries==924 && uasm.table_16_32!=saved.table_16_32)
      res|=64;
    Fs->hash_table=task;
    adam_task->hash_table->next=chain;
    for (i=0;i<=tmp->mask;i++)
      for (d=tmp->body[i];d;d=d->next)
        if (d->type&HTT_DEFINE_STR)
          Free(d->sub_idx);
    HashTableDel(tmp);
    if (uasm.table_64!=saved.table_64) Free(uasm.table_64);
    if (uasm.table_16_32!=saved.table_16_32) Free(uasm.table_16_32);
    MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
    if (cmp.binary_ops!=old.binary_ops) {
      Free(cmp.binary_ops);
      Free(cmp.dual_U16_tokens1);
      Free(cmp.dual_U16_tokens2);
      Free(cmp.dual_U16_tokens3);
      Free(cmp.to_reg_vars_map);
      Free(cmp.non_ptr_vars_map);
    }
    MemCpy(&cmp,&old,sizeof(CCmpGlbls));
    if (table!=old.asm_hash) HashTableDel(table);
  }
  Cd(dir);
  Free(dir);
  "Compiler init %X %d DONE\n",res,top-after;
}
CompilerInitProbe;
