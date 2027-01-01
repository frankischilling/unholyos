// Stop AsmHashLoad at each class allocation in Compiler/AsmInit.HC.
#ifaot
import U0 AsmHashLoad();
#else
extern U0 AsmHashLoad();
#endif

U0 AsmHeapProbe()
{
  CCmpGlbls old;
  CHashTable *chain=adam_task->hash_table->next,*table;
  CHashClass *c,*types[16];
  CBlkPool *bp=CAlloc(sizeof(CBlkPool)),*empty=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc,*code=Fs->code_heap,*data=Fs->data_heap;
  U8 *dir=DirCur,*src="R64 XReg 5; OPCODE XAdd 0x01,/R RM64 R64 : XAlias;",
     *names="I0i\0I0\0U0i\0U0\0I8i\0I8\0Bool\0U8i\0U8\0I16i\0U16i\0I32i\0U32i\0I64i\0U64i\0F64i\0F64\0",
     *name,*arena=MAllocAligned(48*MEM_PAG_SIZE,MEM_PAG_SIZE),*slots[17];
  I64 i,j,flags,mask=0;
  Bool good,caught;
  MemCpy(&old,&cmp,sizeof(CCmpGlbls));
  for (i=0;i<3;i++) {
    MemSet(bp,0,sizeof(CBlkPool));
    hc=HeapCtrlInit(,Fs,bp);
    if (i) {
      BlkPoolAdd(bp,arena,16);
      slots[0]=MAlloc(sizeof(CHashTable),hc);
      Free(slots[0]);
      hc->malloc_free_lst=NULL;
      if (i==2) BlkPoolAdd(bp,arena+16*MEM_PAG_SIZE,17);
    }
    flags=GetRFlags;
    CLI
    caught=FALSE;
    try {
      Fs->data_heap=hc;
      AsmHashLoad;
      Fs->data_heap=data;
    } catch {
      Fs->data_heap=data;
      caught=Fs->except_ch=='OutMem';
      Fs->catch_except=TRUE;
    }
    table=cmp.asm_hash;
    good=caught && adam_task->hash_table->next==chain;
    if (i==0) good=good && table==old.asm_hash && !hc->used_u8s;
    if (i==1) good=good && table==old.asm_hash &&
                            hc->used_u8s==sizeof(CHashTable)+sizeof(CMemUsed);
    if (i==2) good=good && table!=old.asm_hash && table->mask==1023 &&
                            MHeapCtrl(table)==hc && MHeapCtrl(table->body)==hc;
    if (good) mask|=1<<(i+18);
    MemCpy(&cmp,&old,sizeof(CCmpGlbls));
    SetRFlags(flags);
    if (table!=old.asm_hash) HashTableDel(table);
    HeapCtrlDel(hc);
  }
  DirMk("B:/AsmHeap");
  if (Cd("B:/AsmHeap") && FileWrite("OpCodes.DD",src,StrLen(src))) {
    for (i=0;i<=17;i++) {
      MemSet(bp,0,sizeof(CBlkPool));
      BlkPoolAdd(bp,arena,48);
      hc=HeapCtrlInit(,Fs,bp);
      for (j=0;j<i;j++)
        slots[j]=MAlloc(sizeof(CHashClass)*(PTR_STARS_NUM+1),hc);
      for (j=0;j<i;j++)
        Free(slots[j]);
      hc->bp=empty;
      hc->malloc_free_lst=NULL;
      caught=FALSE;
      flags=GetRFlags;
      CLI
      try {
        Fs->code_heap=hc;
        AsmHashLoad;
        Fs->code_heap=code;
      } catch {
        Fs->code_heap=code;
        caught=Fs->except_ch=='OutMem';
        Fs->catch_except=TRUE;
      }
      table=cmp.asm_hash;
      good=table!=old.asm_hash && caught==(i<17) &&
           HashFind("XAlias",table,HTT_OPCODE) && HashFind("XReg",table,HTT_REG);
      if (i<17) good=good && adam_task->hash_table->next==chain;
      else good=good && adam_task->hash_table->next==table;
      MemCpy(types,old.internal_types,sizeof(types));
      name=names;
      for (j=0;j<17;j++) {
        c=HashFind(name,table,HTT_INTERNAL_TYPE);
        if (j<i) {
          if (c && MHeapCtrl(c)==hc && c->raw_type<16)
            types[c->raw_type]=c;
          else good=FALSE;
        } else if (c) good=FALSE;
        name+=StrLen(name)+1;
      }
      if (good && !MemCmp(types,cmp.internal_types,sizeof(types)))
        mask|=1<<i;
      adam_task->hash_table->next=chain;
      MemCpy(&cmp,&old,sizeof(CCmpGlbls));
      SetRFlags(flags);
      hc->bp=bp;
      if (table!=old.asm_hash) HashTableDel(table);
      HeapCtrlDel(hc);
    }
    Del("OpCodes.DD");
  }
  Cd(dir);
  Free(dir);
  Free(arena);
  Free(empty);
  Free(bp);
  "Asm heap %X DONE\n",mask;
}

AsmHeapProbe;
