// Callback records from Terry A. Davis's Compiler/PrsStmt.HC and PrsVar.HC,
// TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c.
#help_index "Pointer signatures"
public noargpop I64 (*ps_fn)(I64 value);

class CPsBox
{
  U0 (**empty)();
  I64 (*spread)(I64 base,...);
};

noargpop I64 PsAdd(I64 value)
{
  return value+2;
}

I64 PsCheck()
{
  I64 bits=0;
  ps_fn=&PsAdd;
  if (ps_fn(40)==42) bits|=1;
#ifjit
  CHashGlblVar *g=HashFind("ps_fn",Fs->hash_table,8);
  CHashClass *c=HashFind("CPsBox",Fs->hash_table,16);
  CMemberLst *m;
  CHashFun *f,*e,*v;
  if (g && g->fun_ptr && c) {
    f=g->fun_ptr-1;
    if (!f->str && f->flags==0x8801 && f->arg_cnt==1 &&
        f->type&0x1000000) bits|=2;
    if (f->src_link && g->src_link && !StrCmp(f->src_link,g->src_link) &&
        f->idx && !StrCmp(f->idx,"Pointer signatures")) bits|=4;
    m=MemberFind("empty",c);
    if (m && m->fun_ptr && m->fun_ptr->ptr_stars_cnt==2) {
      e=m->fun_ptr-2;
      if (e->flags==1 && !e->arg_cnt && e->src_link && e->idx &&
          !StrCmp(e->idx,"Pointer signatures")) bits|=8;
      m=MemberFind("spread",c);
      if (m && m->fun_ptr) {
        v=m->fun_ptr-1;
        if (v->flags==0x4001 && v->arg_cnt==1 && v->src_link &&
            StrCmp(v->src_link,e->src_link)) bits|=16;
        if (f->exe_addr && f->exe_addr==e->exe_addr &&
            f->exe_addr==v->exe_addr) bits|=32;
      }
    }
  }
  c=HashFind("CTask",Fs->hash_table,16);
  if (c && (m=MemberFind("task_end_cb",c)) && m->fun_ptr) {
    e=m->fun_ptr-1;
    if (e->flags==1 && !e->arg_cnt) bits|=64;
  }
  g=HashFind("fp_set_std_palette",Fs->hash_table,8);
  if (g && g->fun_ptr) {
    e=g->fun_ptr-1;
    if (e->flags==1 && !e->arg_cnt) bits|=128;
  }
#endif
  return bits;
}

"Pointer signatures %X\n",PsCheck;
