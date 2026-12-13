// Compare the entries produced by Terry A. Davis's Adam/Training.HC.
U8 training_keys[256][192],training_tips[4][4096];
I64 training_sort[64][2];

U8 *TrainingFun(U8 *name)
{
  CHashFun *fun=HashFind(name,adam_task->hash_table,HTT_FUN);
  return fun->exe_addr;
}

U0 TrainingRun()
{
  U8 *(*format)(I64 sc,U8 *h,U8 *desc,CTask *task);
  U0 (*prep)(U8 *dst,U8 *src);
  I64 (*compare)(U8 *left,U8 *right);
  U8 buf[64],*s,*desc,*handler;
  I64 i,sc,size;
  CDoc *doc,*old=Fs->put_doc;
  CHashTable *table=Fs->hash_table;
  format=TrainingFun("KeyMapKeyMStrPrint");
  prep=TrainingFun("KMComparePrepare");
  compare=TrainingFun("KMCompare");
  MemSet(training_keys,0,sizeof(training_keys));
  MemSet(training_sort,0,sizeof(training_sort));
  MemSet(training_tips,0,sizeof(training_tips));
  for (i=0;i<256;i++) {
    sc=i;
    if (i&1) sc|=SCF_CTRL;
    if (i&2) sc|=SCF_ALT;
    if (i&4) sc|=SCF_SHIFT;
    else if (i&8) sc|=SCF_NO_SHIFT;
    switch (i%4) {
      case 0: desc="Cmd /Run"; break;
      case 1: desc="Edit/Save \"now\""; break;
      case 2: desc="Dol /Cost $$1"; break;
      case 3: desc="Misc/Other"; break;
    }
    handler=NULL;
    switch (i) {
      case 0: handler=TrainingFun("KeyMapKeyMStrPrint"); break;
      case 1: handler=TrainingFun("KeyMapKeyPrint"); break;
      case 2: handler=TrainingFun("KeyMapCtrlAltFamily"); break;
      case 3: handler=TrainingFun("KMComparePrepare"); break;
      case 4: handler=TrainingFun("KMCompare"); break;
      case 5: handler=TrainingFun("KeyMapFamily2"); break;
      case 6: handler=TrainingFun("KeyMapFamily"); break;
      case 7: handler=TrainingFun("KeyMap"); break;
      case 8: handler=TrainingFun("TipOfDay"); break;
    }
    s=(*format)(sc,handler,desc,adam_task);
    if (StrLen(s)>=128 || Fs->hash_table!=table) return;
    StrCpy(training_keys[i],s);
    Free(s);
    MemSet(buf,65+i%26,64);
    if (i&1) StrCpy(buf,"ALT SHIFT K $$");
    else if (i&2) StrCpy(buf,"CTRL C");
    else buf[63]=0;
    if (i&4) (*prep)(training_keys[i]+128,NULL);
    else (*prep)(training_keys[i]+128,buf);
  }
  for (i=0;i<64;i++) {
    training_sort[i][0]=(*compare)(training_keys[i],training_keys[63-i]);
    training_sort[i][1]=(*compare)(NULL,training_keys[i]);
  }
  for (i=0;i<4;i++) {
    doc=DocNew;
    Fs->put_doc=doc;
    Seed(12345+i);
    TipOfDay;
    Fs->put_doc=old;
    s=DocSave(doc,&size);
    if (size<=0 || size>=4096) return;
    MemCpy(training_tips[i],s,size);
    Free(s);
    DocDel(doc);
  }
  "TRDATA %X %X %X\n",training_keys,training_sort,training_tips;
}
