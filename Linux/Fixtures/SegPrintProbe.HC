// Terry A. Davis's Kernel/FunSeg.HC and Kernel/StrPrint.HC.
U0 SegPrintProbe()
{
  CHeapCtrl *save=Fs->data_heap;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  CHashTable table,*old=Fs->hash_table;
  CHashExport ex;
  CHashFun fun;
  CHash *head=&ex,*match=NULL;
  // ChkCodePtr excludes the high data heap on larger machines.
  U8 buf[1024],*pc=CAlloc(32,Fs->code_heap),*idle,*s;
  I64 bits=0,best=-1;
  Bool lower=FALSE,single,raw;
  U0 (*format)(U8 *,I64,I64,I64);
  U0 (*find)(CHashTable *,U8 *,Bool *,U64 *,CHash **);
  format=HashVal(HashFind("StrPrintFunSeg",old,HTT_EXPORT_SYS_SYM));
  find=HashVal(HashFind("HashFunSegFind",old,HTT_EXPORT_SYS_SYM));
  idle=HashVal(HashFind("SYS_IDLE_PT",old,HTT_EXPORT_SYS_SYM));
  MemSet(&table,0,sizeof(CHashTable));
  MemSet(&ex,0,sizeof(CHashExport));
  table.body=&head;
  table.next=old;
  ex.type=HTT_EXPORT_SYS_SYM;
  ex.str="SegLabel";
  ex.val=pc;
  ex.src_link="FL:B:/File,Part.HC,0x2A";
  (*find)(&table,pc-2,&lower,&best,&match);
  if (match==&ex && best==-2 && lower) bits|=1;
  single=SingleUser(TRUE);
  raw=Raw(TRUE);
  Fs->hash_table=&table;
  try {
    Fs->data_heap=hc;
    (*format)(buf,1,0,0);
    if (!StrCmp(buf,"1")) bits|=2;
    (*format)(buf,0,0,PRTF_COMMA);
    if (!StrCmp(buf,".")) bits|=4;
    (*format)(buf,idle,0,0);
    if (!StrCmp(buf,"SYS_IDLE_PT+0x0000")) bits|=8;
    (*format)(buf,pc+3,10,PRTF_TRUNCATE);
    if (!StrCmp(buf,"Seg+0x0003")) bits|=16;
    StrPrint(buf,"%p|%,p|%10tp",pc,pc,pc+2);
    if (!StrCmp(buf,"SegLabel+0x0000|SegLabel|Seg+0x0002")) bits|=32;
    StrPrint(buf,"%P",1);
    if (!StrCmp(buf,"$$LK,\"1\",A=\"AD:0x1\"$$")) bits|=64;
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    Fs->catch_except=TRUE;
  }
  try {
    Fs->data_heap=hc;
    SrcLineNum(pc);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && !hc->used_u8s) bits|=128;
    Fs->catch_except=TRUE;
  }
  if (SrcLineNum(pc)==42) bits|=256;
  s=SrcEdLink(pc);
  if (s && !StrCmp(s,"FL:B:/File,Part.HC,42")) bits|=512;
  Free(s);
  // A function still builds the temporary name with its leading ampersand.
  MemSet(&fun,0,sizeof(CHashFun));
  fun.type=HTT_FUN;
  fun.str="SegBody";
  fun.exe_addr=pc;
  head=&fun;
  StrCpy(buf,"before");
  try {
    Fs->data_heap=hc;
    (*format)(buf,pc+2,0,0);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && !StrCmp(buf,"before")) bits|=1024;
    Fs->catch_except=TRUE;
  }
  (*format)(buf,pc+2,0,0);
  if (!StrCmp(buf,"&SegBody+0x0002")) bits|=2048;
  (*format)(buf,pc,12,PRTF_TRUNCATE|PRTF_LEFT_JUSTIFY|PRTF_COMMA);
  if (!StrCmp(buf,"&SegBody")) bits|=4096;
  StrPrint(buf,"%-12t,p",pc);
  if (!StrCmp(buf,"&SegBody    ")) bits|=8192;
  // A short name skips padding inside StrPrintFunSeg. OutStr applies it once.
  (*format)(buf,pc+2,12,PRTF_COMMA);
  if (!StrCmp(buf,"&SegBody")) bits|=16384;
  (*format)(buf,pc+2,12,PRTF_COMMA|PRTF_TRUNCATE);
  if (!StrCmp(buf,"    &SegBody")) bits|=32768;
  (*format)(buf,pc+2,5,PRTF_COMMA|PRTF_TRUNCATE|PRTF_LEFT_JUSTIFY);
  if (!StrCmp(buf,"&SegB")) bits|=65536;
  (*format)(buf,idle,0,PRTF_COMMA);
  if (!StrCmp(buf,"SYS_IDLE_PT")) bits|=131072;
  Fs->hash_table=old;
  Raw(raw);
  SingleUser(single);
  HeapCtrlDel(hc);
  Free(bp);
  Free(pc);
  "Segment print %X DONE\n",bits;
}
SegPrintProbe;
