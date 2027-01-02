// Observe Terry A. Davis's MemRepTask through its AutoCompleteSize lookup.
// This task shadows the normal callback without changing Adam's table.
I64 mrf_count,mrf_pc[3][5];

I64 AutoCompleteSize()
{
  I64 i;
  if (mrf_count<3) {
    for (i=0;i<5;i++) mrf_pc[mrf_count][i]=Caller(i);
    if (++mrf_count==3) throw('Size');
  }
  return 0xACBB0000DD;
}

Bool MRFCaller(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(mrf_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

U0 MemoryFrames()
{
  I64 i,bits=0,sp,invalid,valid,adam;
  I64 noreg caught=0;
  // Read all 64 bits of the return register, including a failed validation.
  I64 (*report)(CTask *t,Bool force);
  CHashFun *h=HashFind("MemRepTask",adam_task->hash_table,HTT_FUN);
  CDoc *doc=DocNew,*old=Fs->put_doc;
  U8 *s,*p;
  report=h->exe_addr;
  mrf_count=0;
  Fs->put_doc=doc;
  sp=GetRSP;
  invalid=(*report)(NULL,FALSE);
  valid=(*report)(Fs,FALSE);
  adam=(*report)(adam_task,FALSE);
  MemRep;
  if (!invalid && valid==1 && adam==1) bits|=1;
  if (sp==GetRSP && mrf_count==2) bits|=2;
  try {
    (*report)(adam_task,FALSE);
  } catch {
    Fs->catch_except=TRUE;
    caught=Fs->except_ch=='Size';
  }
  Fs->put_doc=old;
  if (caught && sp==GetRSP && mrf_count==3) bits|=4;
  s=DocSave(doc);
  if ((p=StrMatch("ACBB0000DD",s)) && StrMatch("ACBB0000DD",p+10)) bits|=8;
  Free(s);
  DocDel(doc);
  for (i=0;i<3;i++)
    if (MRFCaller(i,0,"AutoCompleteSize") && MRFCaller(i,1,"CallExtStr") &&
        MRFCaller(i,2,"MemRepTask") &&
        (i==1 && MRFCaller(i,3,"MemRep") ||
         i!=1 && MRFCaller(i,3,"MemoryFrames"))) bits|=16<<i;
  if (MRFCaller(1,4,"MemoryFrames")) bits|=128;
  "Memory frames %X DONE\n",bits;
}

// Repeat keys in sparse and crowded buckets. A dictionary word keeps
// its name inside the entry. Only ordinary words own a second block.
Bool MRFBuckets(I64 n,I64 entries)
{
  CHashTable *t=HashTableNew(n);
  CHashGeneric *e;
  I64 i,bytes=MSize2(t)+MSize2(t->body);
  Bool ok=HashTableSize2(t)==bytes;
  for (i=0;i<entries;i++) {
    if (i&3) {
      e=CAlloc(sizeof(CHashGeneric)+16);
      e->type=HTT_DICT_WORD;
      e->str=e+1;
      StrPrint(e->str,"Dict%X",i%73);
    } else {
      e=CAlloc(sizeof(CHashGeneric));
      e->type=HTT_WORD;
      e->str=MStrPrint("Word%X",i%17);
      bytes+=MSize2(e->str);
    }
    HashAdd(e,t);
    bytes+=MSize2(e);
  }
  t->next=Fs->hash_table;
  if (HashTableSize2(t)!=bytes || HashTableSize2(t)!=bytes) ok=FALSE;
  t->next=NULL;
  HashTableDel(t);
  return ok;
}

U0 MRFTableSizes()
{
  I64 bits=0;
  if (MRFBuckets(1,33)) bits|=1;
  if (MRFBuckets(8,29)) bits|=2;
  if (MRFBuckets(16,80)) bits|=4;
  if (MRFBuckets(32,513)) bits|=8;
  if (MRFBuckets(2048,3)) bits|=16;
  if (MRFBuckets(2048,2048)) bits|=32;
  "Hash buckets %X DONE\n",bits;
}

U0 MRFValidate()
{
  CTask *t=CAlloc(sizeof(CTask));
  CHashFun *h=HashFind("MemRepTask",adam_task->hash_table,HTT_FUN);
  I64 (*valid)(CTask *task),(*report)(CTask *task,Bool force);
  I64 bits=0,sp=GetRSP;
  valid=&TaskValidate;
  report=h->exe_addr;
  if ((*valid)(Fs)==1 && (*valid)(adam_task)==1) bits|=1;
  if (!(*valid)(NULL) && !(*valid)(-1) && !(*valid)(0x80000000)) bits|=2;
  t->task_signature=TASK_SIGNATURE_VAL;
  if (!(*valid)(t) && !(*report)(t,FALSE)) bits|=4;
  t->addr=t;
  if ((*valid)(t)==1) bits|=8;
  t->task_signature^=1;
  if (!(*valid)(t) && !(*report)(t,FALSE)) bits|=16;
  if (sp==GetRSP) bits|=32;
  Free(t);
  "Report validation %X DONE\n",bits;
}

MemoryFrames;
MRFTableSizes;
MRFValidate;
