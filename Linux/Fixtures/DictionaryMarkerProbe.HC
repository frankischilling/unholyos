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
