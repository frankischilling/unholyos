// Terry A. Davis's Kernel/FunSeg.HC. Keep the test symbols off the task's hash chain.
Bool SegCacheCases()
{
  CFunSegCache *save,*scratch=CAlloc(256*sizeof(CFunSegCache)),*slot=&scratch[255];
  U8 *(*cached)(U8 *,I64 *);
  U8 *name,*idle=HashVal(HashFind("SYS_IDLE_PT",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  I64 i,off;
  U64 times[8],bits=0,miss=0,wrong=0,ord=0;
  cached=&FunSegCacheFind;
  times[0]=0x7FF8000000000001;
  times[1]=0x7FF0000000000001;
  times[2]=0x7FF0000000000000;
  times[3]=0xFFF8000000000001;
  times[4]=0xFFF0000000000000;
  times[5]=0x8000000000000000;
  times[6]=0;
  times[7]=0x7FEFFFFFFFFFFFFF;
  slot->base=100;
  slot->limit=108;
  StrCpy(slot->str,"Last");
  // Isolate the test from entries left by boot diagnostics.
  PUSHFD
  CLI
  save=dbg.fun_seg_cache;
  dbg.fun_seg_cache=scratch;
  for (i=0;i<10;i++) {
    if (i<8)
      MemCpy(&slot->time_stamp,&times[i],8);
    else if (i==8)
      slot->time_stamp=tS+5.0;
    else
      slot->time_stamp=tS+60.0;
    off=77;
    if (name=(*cached)(101,&off)) {
      bits|=1<<i;
      if (name!=slot->str || off!=1) wrong|=1<<i;
    } else if (off==77) miss|=1<<i;
  }
  for (i=99;i<=108;i++) {
    off=45;
    name=(*cached)(i,&off);
    if (100<=i<108) {
      if (name==slot->str && off==i-100) ord|=1<<(i-99);
    } else if (!name && off==45) ord|=1<<(i-99);
  }
  scratch->base=103;
  scratch->limit=106;
  scratch->time_stamp=tS+60.0;
  StrCpy(scratch->str,"First");
  name=(*cached)(105,&off);
  if (name==scratch->str && off==2) ord|=1024;
  name=(*cached)(idle,&off);
  if (name && !StrCmp(name,"SYS_IDLE_PT") && !off) ord|=2048;
  dbg.fun_seg_cache=save;
  POPFD
  Free(scratch);
  return bits==0x28F && miss==0x170 && !wrong && ord==0xFFF;
}

Bool SegTies()
{
  CHashTable table[2],*save=Fs->hash_table;
  CHashFun a,b;
  CHashExport label;
  CHash *heads[2];
  U8 *pc=CAlloc(64,Fs->code_heap);
  I64 bits=0,off;
  Bool single=SingleUser(TRUE);

  MemSet(table,0,sizeof(table));
  MemSet(&a,0,sizeof(CHashFun));
  MemSet(&b,0,sizeof(CHashFun));
  MemSet(&label,0,sizeof(CHashExport));
  table[0].body=&heads[0];
  table[1].body=&heads[1];
  table[0].next=&table[1];
  a.type=b.type=HTT_FUN;
  label.type=HTT_EXPORT_SYS_SYM;
  a.str="First";
  b.str="Second";
  label.str="Label";
  a.exe_addr=b.exe_addr=label.val=pc;
  heads[0]=&a;
  heads[1]=&b;
  Fs->hash_table=table;
  try {
    if (FunSegFind(pc,&off)==&a && !off) bits|=1;
    b.exe_addr=pc+1;
    if (FunSegFind(pc+1,&off)==&b && !off) bits|=2;
    b.exe_addr=pc;
    heads[0]=&label;
    if (FunSegFind(pc,&off)==&b && !off) bits|=4;
    heads[0]=&a;
    heads[1]=&label;
    if (FunSegFind(pc,&off)==&a && !off) bits|=8;
    a.str="FIRST";
    if (FunSegFind(pc,&off)==&label && !off) bits|=16;
    a.str="First";
    a.next=&b;
    if (FunSegFind(pc,&off)==&a && !off) bits|=32;
    a.flags=1<<Cf_EXTERN;
    if (FunSegFind(pc,&off)==&b && !off) bits|=64;
    b.flags=1<<Ff_INTERNAL;
    if (FunSegFind(pc,&off)==&label && !off) bits|=128;
  } catch {
    Fs->catch_except=TRUE;
  }
  Fs->hash_table=save;
  SingleUser(single);
  Free(pc);
  return bits==255;
}

U0 SegEntryProbe()
{
  CHashTable table;
  CHashExport ex;
  CHashFun fun;
  CHash *head=&ex,*match=NULL;
  CFunSegCache *slot;
  U32 lines[4];
  U8 *stk=GetRSP,buf[64],*name;
  I64 bits=0,best=9,index,offset;
  Bool lower=TRUE;
  I64 (*has)(U8 *);
  U0 (*find)(CHashTable *,U8 *,Bool *,U64 *,CHash **);
  U0 (*add)(CHash *,U8 *),(*format)(U8 *,I64,I64,I64);
  U8 *(*cached)(U8 *,I64 *);
  has=&HasLower;
  find=&HashFunSegFind;
  add=&FunSegCacheAdd;
  cached=&FunSegCacheFind;
  format=&StrPrintFunSeg;
  if (!(*has)("ABC_9") && (*has)("ABCz")) bits|=1;
  MemSet(&table,0,sizeof(CHashTable));
  MemSet(&ex,0,sizeof(CHashExport));
  MemSet(&fun,0,sizeof(CHashFun));
  table.body=&head;
  ex.type=HTT_EXPORT_SYS_SYM;
  ex.str="Label";
  ex.val=0x123400;
  (*find)(&table,0x123409,&lower,&best,&match);
  if (!match && best==9 && lower) bits|=2;
  lower=FALSE;
  (*find)(&table,0x123409,&lower,&best,&match);
  if (match==&ex && best==9 && lower) bits|=4;
  fun.type=HTT_FUN;
  fun.str="ENTRY";
  fun.exe_addr=ex.val;
  ex.next=&fun;
  (*find)(&table,0x123409,&lower,&best,&match);
  if (match==&fun && best==9 && !lower) bits|=8;
  lines[0]=lines[1]=12;
  lines[2]=0x123400;
  lines[3]=0x123410;
  fun.dbg_info=lines;
  index=dbg.fun_seg_cache_index;
  (*add)(&fun,0x123420);
  slot=&dbg.fun_seg_cache[index&255];
  if (dbg.fun_seg_cache_index==index+1 && slot->base==0x123400 &&
      slot->limit==0x123421 && !StrCmp(slot->str,"ENTRY")) bits|=16;
  offset=71;
  if (!(*cached)(0x123404,&offset) && offset==71) bits|=32;
  slot->time_stamp=tS+60.0;
  name=(*cached)(0x123404,&offset);
  if (name==slot->str && offset==4) bits|=64;
  (*format)(buf,0x123404,10,PRTF_TRUNCATE);
  slot->time_stamp=0;
  if (!StrCmp(buf,"&EN+0x0004") && GetRSP==stk) bits|=128;
  if (SegCacheCases) bits|=256;
  if (SegTies) bits|=512;
  "Segment calls %X DONE\n",bits;
}

SegEntryProbe;
