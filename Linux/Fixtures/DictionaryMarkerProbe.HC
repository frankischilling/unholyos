U0 DictionaryMarkerProbe()
{
  U8 *list=CAlloc(512*72),*record=list,*queries=CAlloc(1024*64),*word;
  U8 *saved_list=acd.word_lst;
  I64 saved_size=acd.word_lst_size,i,len,rep,elapsed;
  U64 digest=14695981039346656037;
  F64 start;

  for (i=0;i<512;i++) {
    len=(i*17)%49;
    record[0]=ACD_WORD_CHAR;
    StrPrint(record+1,"A%04d",i*2);
    MemSet(record+6,'X',len);
    record[len+6]=0;
    if (i<511) {
      // Exercise a marker in either or both bytes of the definition index.
      record[len+7]=i%3==0;
      record[len+8]=i%5==0;
    }
    word=queries+i*128;
    StrCpy(word,record+1);
    word[0]='a';
    StrPrint(word+64,"A%04d",2*i+1);
    record+=len+9;
  }

  acd.word_lst=list;
  acd.word_lst_size=record-list+1;
  if (ACDWordPtAt(NULL)!=list || ACDWordPtAt("")!=list ||
      ACDWordPtAt("000")!=list || ACDWordPtAt("Z")!=list)
    digest=0;
  start=tS;
  for (rep=0;rep<32;rep++)
    for (i=0;i<1024;i++)
      digest=(digest^(ACDWordPtAt(queries+64*i)-list))*1099511628211;
  elapsed=ToI64((tS-start)*1000000);
  acd.word_lst=saved_list;
  acd.word_lst_size=saved_size;
  Free(queries);
  Free(list);
  "DICT marker %016X %d DONE\n",digest,elapsed;
}

DictionaryMarkerProbe;

U0 DictionaryOffsets()
{
  U8 *list=acd.word_lst,*p=list,*end=list+acd.word_lst_size;
  U64 digest=14695981039346656037;
  I64 count=0;
  // Walk the records as ACInit.HC does and include the exact marker offset.
  while (p<end) {
    if (*p==ACD_WORD_CHAR) p++;
    if (*p) {
      digest=(digest^(ACDWordPtAt(p)-list))*1099511628211;
      count++;
    }
    p+=StrLen(p)+3;
  }
  "DICT offsets %d %d %016X DONE\n",acd.word_lst_size,count,digest;
}

DictionaryOffsets;

U0 ACScanProbe()
{
  U8 *buf=CAlloc(512*1024),*out=buf,*p;
  I64 i,rep,count=0,bytes,checks=0;
  U64 digest=14695981039346656037;
  CHashAC *word;
  CHashTable *table;
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  bd->max_blk=2047;
  BlkDevAdd(bd,,0,1);
  for (rep=0;rep<8;rep++)
    for (i=0;i<2048;i++) {
      StrPrint(out,"Frequent W%04X Case case ",i);
      out+=StrLen(out);
    }
  FileWrite("B:/ACScan.TXT",buf,out-buf);
  Free(buf);
  ACInit("B:/ACScan.TXT*");
  AutoComplete(0);
  for (i=0;i<=ac.hash_table->mask;i++) {
    word=ac.hash_table->body[i];
    while (word) {
      if (word->type&HTT_WORD) {
        count++;
        digest=(digest^i)*1099511628211;
        for (p=word->str;*p;p++)
          digest=(digest^*p)*1099511628211;
        digest=(digest^word->hits)*1099511628211;
        digest=(digest^word->use_cnt)*1099511628211;
      }
      word=word->next;
    }
  }
  "AC scan %d %d %d %016X DONE\n",ac.hash_table->mask,ac.num_words,count,digest;
  bytes=HashTableSize2(ac.hash_table)+MSize2(acd.word_lst);
  if (bytes>0 && CallExtStr("AutoCompleteSize")==bytes)
    checks|=1;
  table=ac.hash_table;
  ac.hash_table=NULL;
  if (!CallExtStr("AutoCompleteSize")) checks|=2;
  ac.hash_table=table;
  "AC memory %d DONE\n",checks;
}
