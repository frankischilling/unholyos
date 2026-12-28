// HashFunSegFind in Terry A. Davis's Kernel/FunSeg.HC walks buckets
// and chains in order. The caller can supply an unsigned initial bound.
U0 SegFields()
{
  CHashTable table;
  CHash h[19],*heads[16],*match;
  CHashExport label;
  CHashFun fun;
  U64 best;
  Bool lower;
  I64 i,bits=0;
  U8 *pc=&h[1];
  U0 (*find)(CHashTable *,U8 *,Bool *,U64 *,CHash **);
  find=&HashFunSegFind;
  MemSet(&table,0,sizeof(table));
  MemSet(h,0,sizeof(h));
  MemSet(heads,0,sizeof(heads));
  MemSet(&label,0,sizeof(label));
  MemSet(&fun,0,sizeof(fun));
  table.mask=15;
  table.body=heads;
  heads[0]=h;
  for (i=0;i<19;i++) {
    h[i].type=HTT_DEFINE_STR|HTF_PUBLIC;
    h[i].str="Ignored";
    if (i<18) h[i].next=&h[i+1];
  }
  // The first link points at the requested address, but neither
  // that link nor any other word in these headers names code.
  best=U64_MAX;
  lower=FALSE;
  match=NULL;
  (*find)(&table,pc,&lower,&best,&match);
  if (!match && best==U64_MAX && !lower) bits|=1;
  label.str="Label";
  label.type=HTT_EXPORT_SYS_SYM;
  label.val=pc+1;
  h[18].next=&label;
  (*find)(&table,pc,&lower,&best,&match);
  if (match==&label && best==U64_MAX && lower) bits|=2;
  lower=FALSE;
  best=0xFFFF;
  match=NULL;
  (*find)(&table,pc,&lower,&best,&match);
  if (!match && best==0xFFFF && !lower) bits|=4;
  // A function with both bits set takes its address from exe_addr.
  fun.str="Mixed";
  fun.type=HTT_FUN|HTT_EXPORT_SYS_SYM|HTF_PUBLIC;
  fun.exe_addr=pc-7;
  (&fun)(CHashExport *)->val=pc;
  heads[15]=&fun;
  (*find)(&table,pc,&lower,&best,&match);
  if (match==&fun && lower && best==7) bits|=8;
  label.val=pc-7;
  match=NULL;
  best=0xFFFF;
  lower=FALSE;
  (*find)(&table,pc,&lower,&best,&match);
  if (match==&label && lower && best==7) bits|=16;
  fun.type=HTT_FUN|HTF_PUBLIC;
  (*find)(&table,pc,&lower,&best,&match);
  if (match==&fun && lower && best==7) bits|=32;
  label.str="LABEL";
  label.val=pc;
  fun.exe_addr=pc;
  fun.flags=1<<Cf_EXTERN;
  (*find)(&table,pc,&lower,&best,&match);
  if (match==&label && !best && !lower) bits|=64;
  fun.flags=1<<Ff_INTERNAL;
  (*find)(&table,pc,&lower,&best,&match);
  if (match==&label && !best && !lower) bits|=128;
  fun.flags=0;
  (*find)(&table,pc,&lower,&best,&match);
  if (match==&fun && !best && lower) bits|=256;
  label.val=fun.exe_addr=0;
  match=NULL;
  best=U64_MAX;
  lower=FALSE;
  (*find)(&table,pc,&lower,&best,&match);
  if (!match && best==U64_MAX && !lower && !fun.use_cnt && !label.use_cnt) bits|=512;
  "Segment fields %X DONE\n",bits;
}

SegFields;
