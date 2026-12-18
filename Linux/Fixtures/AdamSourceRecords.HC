// Terry A. Davis's Compiler/PrsStmt.HC::PrsFunJoin and
// Compiler/OptPass789A.HC, TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c.
U8 *AdamHandlerEntry(U8 *name)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN),*sig;
  CMemberLst *m;
  if (!f || !(m=MemberFind("fp_hndlr",f)) || !m->fun_ptr ||
        m->fun_ptr->ptr_stars_cnt!=1)
    return NULL;
  sig=m->fun_ptr-1;
  if (sig->arg_cnt!=1 || !(sig->flags&1) || !sig->src_link ||
        !f->src_link || StrCmp(sig->src_link,f->src_link) ||
        !sig->idx || StrCmp(sig->idx,"Help System"))
    return NULL;
  return sig->exe_addr;
}

U0 AdamSourceRecords()
{
  CHashFun *f=HashFind("ODEMPTask",Fs->hash_table,HTT_FUN);
  CDbgInfo *di;
  I64 n;
  U8 *a=AdamHandlerEntry("KeyMapKeyPrint"),
     *b=AdamHandlerEntry("KeyMapKeyMStrPrint");
  if (f && (di=f->dbg_info)) {
    n=di->max_line-di->min_line;
    "Adam records %d %d %d %d DONE\n",a && a==b,di->max_line,n,
          di->body[n]==di->body[n+1];
  }
}

AdamSourceRecords;
