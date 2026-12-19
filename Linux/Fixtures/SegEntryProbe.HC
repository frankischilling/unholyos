// Terry A. Davis's Kernel/FunSeg.HC. Keep the test symbols off the task's hash chain.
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
  "Segment calls %X DONE\n",bits;
}

SegEntryProbe;
