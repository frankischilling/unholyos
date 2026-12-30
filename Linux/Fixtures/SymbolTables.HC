// Walk the visible entries after MakeHome on each DVD. The record layouts
// follow Terry A. Davis's Kernel/KernelA.HH and Kernel/KHashA.HC.
U0 TableProbeWrite(U8 *s)
{
  U8 *start=s;
  OutU8(0x3FB,3);
  while (*s) {
    while (!(InU8(0x3FD)&32)) {}
    OutU8(0x3F8,*s++);
  }
  Free(start);
}

U8 *TableProbeName(U8 *s)
{
  if (s) return s;
  return "-";
}

U8 *TableProbeType(CHashClass *c)
{
  if (!c) return "-";
  if (c->type&HTT_FUN) return "fn";
  c-=c->ptr_stars_cnt;
  return TableProbeName(c->str);
}

I64 TableProbeHash(U8 *s,Bool list=FALSE)
{
  I64 h=0xCBF29CE484222325;
  if (!s) return 0;
  do {
    while (*s)
      h=(h^*s++)*0x100000001B3;
    h*=0x100000001B3;
    s++;
  } while (list && *s);
  return h;
}

// PrsClassNew and PrsFunNew put the four pointer types after the base.
// Compare all bytes, including the fields that must stay clear.
I64 TableProbePointers(CHashClass *base)
{
  CHashFun expected;
  U8 *p=base;
  I64 i,n=sizeof(CHashClass),bits=0;
  MemSet(&expected,0,sizeof(expected));
  if (base->type&HTT_FUN) {
    expected.type=HTT_FUN;
    n=sizeof(CHashFun);
  } else
    expected.type=HTT_CLASS;
  expected.size=sizeof(U8 *);
  expected.raw_type=RT_PTR;
  for (i=1;i<=PTR_STARS_NUM;i++) {
    p+=n;
    expected.ptr_stars_cnt=i;
    if (!MemCmp(p,&expected,n))
      bits|=1<<(i-1);
  }
  return bits;
}

U0 TableProbeDim(U8 *key,CArrayDim *d)
{
  I64 i;
  for (i=1,d=d->next;d;i++,d=d->next) {
    if (i>32) throw('Dim');
    TableProbeWrite(MStrPrint("Table DIM %s.%02d %d %d\n",key,i,d->cnt,d->total_cnt));
  }
}

extern U0 TableProbeCallback(U8 *key,CHashFun *f);

// Compare literal defaults by value. Pointers to a live screen or character
// table have the same meaning at different addresses in the two kernels.
U0 TableProbeArgs(U8 *key,CHashFun *f)
{
  CMemberLst *m=f->member_lst_and_root;
  CHashClass *c;
  I64 i,value,stars;
  U8 *kind,*name;
  for (i=0;i<f->arg_cnt;i++,m=m->next) {
    if (!m) throw('Args');
    c=m->member_class;
    stars=0;
    if (c) stars=c->ptr_stars_cnt;
    kind="value";
    value=0;
    if (m->flags&MLF_DFT_AVAILABLE) {
      value=m->dft_val;
      if (m->flags&MLF_STR_DFT_AVAILABLE) {
        value=TableProbeHash(value);
        kind="text";
      } else if (stars && value) {
        if (value==gr.dc) {
          kind="gr.dc";
          value=0;
        } else if (value==char_bmp_alpha) {
          kind="alpha";
          value=0;
        }
      }
    }
    name=MStrPrint("%s.%02d",key,i);
    TableProbeWrite(MStrPrint("Table ARG %s %s %s*%d %X %d %d %s %X %s %d %d\n",
        name,TableProbeName(m->str),TableProbeType(c),stars,m->flags,
        m->offset,m->size,kind,value,TableProbeType(m->member_class_base),
        m->dim.cnt,m->dim.total_cnt));
    TableProbeDim(name,&m->dim);
    if (m->fun_ptr)
      TableProbeCallback(name,m->fun_ptr);
    Free(name);
  }
}

// A native entry can omit HolyC locals. Identify it from the executable
// address, since the manual link can still lead to a HolyC declaration.
U0 TableProbeFrame(CHashFun *f)
{
  CMemberLst *m=f->member_lst_and_root;
  U8 *file,*regs;
  I64 i,n;
  Bool adapter=FALSE;
  if (f->exe_addr && !Bt(&f->flags,Ff_INTERNAL)) {
    file=SrcFileName(f->exe_addr,64);
    if (file) {
      n=StrLen(file);
      if (n>=4 && !StrCmp(file+n-4,".asm")) adapter=TRUE;
      Free(file);
    }
  }
  regs=CAlloc(6*f->arg_cnt+1);
  for (i=0;i<f->arg_cnt;i++,m=m->next) {
    if (!m) throw('Args');
    CatPrint(regs," %d",m->reg);
  }
  TableProbeWrite(MStrPrint("Table FRM %s %d %d %d %d%s\n",f->str,adapter,
      f->member_cnt,f->size,f->neg_offset,regs));
  Free(regs);
}

U0 TableProbeFun(CHashFun *f)
{
  CHashClass *r=f->return_class;
  I64 op=0,stars=0;
  if (Bt(&f->flags,Ff_INTERNAL))
    op=f->exe_addr;
  else if (f->exe_addr)
    op=1;
  if (r) stars=r->ptr_stars_cnt;
  TableProbeWrite(MStrPrint("Table FUN %s %X %X %X %d %X %s*%d %X %X %s %s\n",
      f->str,f->used_reg_mask,f->clobbered_reg_mask,f->flags,f->arg_cnt,op,
      TableProbeType(r),stars,f->type,TableProbePointers(f),
      TableProbeName(f->import_name),TableProbeName(f->idx)));
  TableProbeFrame(f);
  TableProbeArgs(f->str,f);
}

U0 TableProbeCallback(U8 *key,CHashFun *f)
{
  I64 stars;
  CHashClass *r;
  if (!f) return;
  stars=f->ptr_stars_cnt;
  f-=stars;
  r=f->return_class;
  TableProbeWrite(MStrPrint("Table PTR %s %d %d %X %X %X %s*%d %X\n",
      key,stars,f->arg_cnt,f->flags,f->used_reg_mask,f->clobbered_reg_mask,
      TableProbeType(r),r->ptr_stars_cnt,TableProbePointers(f)));
  TableProbeArgs(key,f);
}

U0 TableProbeClass(CHashClass *c)
{
  CMemberLst *m=c->member_lst_and_root;
  CMemberLstMeta *z;
  CHashClass *r;
  I64 i,j,a;
  U8 *key;
  TableProbeWrite(MStrPrint("Table CLS %s %X %X %d %d %d %d %s %s %X %s %s\n",
      c->str,c->type,c->flags,c->size,c->neg_offset,c->member_cnt,c->raw_type,
      TableProbeType(c->base_class),TableProbeType(c->fwd_class),TableProbePointers(c),
      TableProbeName(c->import_name),TableProbeName(c->idx)));
  for (i=0;i<c->member_cnt;i++,m=m->next) {
    if (!m) throw('Member');
    key=MStrPrint("%s.%04d",c->str,i);
    r=m->member_class;
    TableProbeWrite(MStrPrint("Table MBR %s %s %s*%d %X %d %d %d %d %d %s\n",
        key,TableProbeName(m->str),TableProbeType(r),r->ptr_stars_cnt,m->flags,
        m->reg,m->offset,m->size,m->dim.cnt,m->dim.total_cnt,TableProbeType(m->member_class_base)));
    TableProbeDim(key,&m->dim);
    for (z=m->meta,j=0;z;j++,z=z->next) {
      if (j>=32) throw('Meta');
      a=z->user_data;
      if (z->flags&MLMF_IS_STR) a=TableProbeHash(a);
      TableProbeWrite(MStrPrint("Table MTA %s.%02d %s %X %X\n",
          key,j,TableProbeName(z->str),z->flags,a));
    }
    TableProbeCallback(key,m->fun_ptr);
    Free(key);
  }
}

U0 TableProbeGlobal(CHashGlblVar *g)
{
  CHashClass *r=g->var_class;
  TableProbeWrite(MStrPrint("Table GLB %s %X %X %d %s*%d %d %d %s %s\n",
      g->str,g->type,g->flags,g->size,TableProbeType(r),r->ptr_stars_cnt,
      g->dim.cnt,g->dim.total_cnt,TableProbeName(g->import_name),TableProbeName(g->idx)));
  TableProbeDim(g->str,&g->dim);
  TableProbeCallback(g->str,g->fun_ptr);
}

U0 TableProbeDefine(CHashDefineStr *d)
{
  I64 i,index=0,value;
  U8 *expected=NULL;
  CBinFile *bfh;
  if (!StrCmp(d->str,"DD_KERNEL_END")) {
    bfh=mem_boot_base-sizeof(CBinFile);
    expected=MStrPrint("%08X",bfh(U8 *)+bfh->file_size-1);
  } else if (!StrCmp(d->str,"DD_MEM_HEAP_BASE"))
    expected=MStrPrint("%08X",mem_heap_base);
  if (expected) {
    if (StrCmp(expected,d->data)) throw('Address');
    Free(expected);
    value=0;
  } else
    value=TableProbeHash(d->data,d->sub_idx!=NULL);
  for (i=0;d->sub_idx && i<d->cnt;i++)
    index=index*131+TableProbeHash(d->sub_idx[i]);
  TableProbeWrite(MStrPrint("Table DEF %s %X %d %X %X %s %s\n",
      d->str,d->type,d->cnt,value,index,TableProbeName(d->import_name),TableProbeName(d->idx)));
}

U0 TableProbeOpcode(CHashOpcode *op)
{
  I64 i,*p;
  if (op->inst_entry_cnt>32 || sizeof(CInst)!=16) throw('Opcode');
  TableProbeWrite(MStrPrint("Table OPC %s %X %d %X\n",
      op->str,op->type,op->inst_entry_cnt,op->oc_flags));
  for (i=0;i<op->inst_entry_cnt;i++) {
    p=&op->ins[i];
    TableProbeWrite(MStrPrint("Table INS %s.%02d %016X %016X\n",op->str,i,p[0],p[1]));
  }
}

// Test the visible manual lookup, even when a function and an export
// have the same name. The debugger still uses the instruction map.
U0 TableProbeManual(CHash *h,Bool editor)
{
  U8 *link=MStrPrint("MN:%s",h->str),*file=NULL;
  I64 line=-1,kind=EdLinkCvt(link,&file,,&line,EDF_BAIL);
  I64 opened=-1;
  if (editor)
    opened=Ed(link,EDF_BAIL);
  TableProbeWrite(MStrPrint("Manual %s %d %d %d %s\n",
      h->str,opened,kind,line,TableProbeName(file)));
  Free(file);
  Free(link);
}

U0 TableProbe(Bool editor)
{
  CHashTable *t;
  CHash *h;
  CHashSrcSym *s;
  CHashReg *r;
  CHashGeneric *g;
  I64 slot,ty;
  TableProbeWrite(StrNew("Table Begin\n"));
  for (t=Fs->hash_table;t;t=t->next)
    for (slot=0;slot<=t->mask;slot++)
      for (h=t->body[slot];h;h=h->next) {
        ty=h->type&HTG_TYPE_MASK;
        if (h->str && ty&HTG_SRC_SYM && StrMatch("TableProbe",h->str)!=h->str &&
            HashFind(h->str,Fs->hash_table,HTG_SRC_SYM)==h)
          TableProbeManual(h,editor);
        if (h->str && HashFind(h->str,Fs->hash_table,ty)==h)
          switch (ty) {
            case HTT_FUN:
              if (StrMatch("TableProbe",h->str)!=h->str)
                TableProbeFun(h);
              break;
            case HTT_CLASS:
            case HTT_INTERNAL_TYPE:
              TableProbeClass(h);
              break;
            case HTT_GLBL_VAR:
              TableProbeGlobal(h);
              break;
            case HTT_DEFINE_STR:
              TableProbeDefine(h);
              break;
            case HTT_OPCODE:
              TableProbeOpcode(h);
              break;
            case HTT_REG:
              r=h;
              TableProbeWrite(MStrPrint("Table REG %s %X %d %d\n",
                  h->str,h->type,r->reg_type,r->reg_num));
              break;
            case HTT_ASM_KEYWORD:
            case HTT_KEYWORD:
              g=h;
              TableProbeWrite(MStrPrint("Table KEY %X.%s %d\n",h->type,h->str,g->user_data0));
              break;
            case HTT_HELP_FILE:
              s=h;
              TableProbeWrite(MStrPrint("Table HLP %s %X %s %s\n",
                  h->str,h->type,TableProbeName(s->idx),TableProbeName(s->src_link)));
              break;
            case HTT_EXPORT_SYS_SYM:
              s=h;
              TableProbeWrite(MStrPrint("Table EXP %s %X %s %s\n",h->str,h->type,
                  TableProbeName(s->import_name),TableProbeName(s->idx)));
              break;
          }
      }
}

Sleep(1000);
AutoComplete(OFF);
// The host calls TableProbe(TRUE) for the paired editor test.
