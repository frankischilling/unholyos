I64 ACScanPane()
{
  CDoc *doc=DocNew;
  I64 res=0;
  ACDocRst(51,13);
  if (Fs->win_left==51 && Fs->win_top==13 && DocPut->flags&DOCF_SIZE_MIN)
    res|=1;
  ACDDictWordsAdd("Albatross");
  if (acd.num_fillins && !StrICmp(acd.fillins[0]+1,"Albatross"))
    res|=2;
  DocPrint(doc,"Abc");
  doc->cur_entry=doc->head.next;
  doc->cur_col=2;
  DocLock(doc);
  ACPutChoices(doc,doc->head.next,Fs,TRUE);
  if (ac.partial_len==2 && !StrCmp(ac.cur_word,"Ab") &&
      ac.num_fillins && !StrCmp(ac.fillin_matches[0]->str,"Ab"))
    res|=4;
  DocDel(doc);
  return res;
}

U0 ACScanProbe()
{
  Bool on=AutoComplete(OFF);
  CAutoCompleteGlbls saved;
  CAutoCompleteDictGlbls saved_dict;
  CHashAC *a,*b,*c,rank[AC_FILLINS_NUM+2];
  U8 buf[32],*s="one_2...  Test3 ";
  I64 i,res=0;

  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  MemCpy(&saved_dict,&acd,sizeof(CAutoCompleteDictGlbls));
  ac.hash_table=HashTableNew(16,adam_task);
  ac.num_words=ac.num_fillins=0;
  if (ACSkipCrap(s,16)==15 && ACSkipCrap(s,10)==5 &&
      ACSkipCrap(s,0)==0 && ACSkipCrap("   ",3)==0)
    res|=1;
  if (ACPriorWordInStr(s,buf,15,4)==10 && !StrCmp(buf,"Tes") &&
      ACPriorWordInStr(s,buf,5,32)==0 && !StrCmp(buf,"one_2") &&
      ACPriorWordInStr(s,buf,16,32)==16 && !*buf &&
      ACPriorWordInStr(s,buf,5,1)==0 && !*buf)
    res|=2;
  a=ACHashAdd("Ab");
  if (a && a->hits==1 && a->use_cnt==1 && ACHashAdd("Ab")==a &&
      a->hits==2 && a->use_cnt==2 && ac.num_words==1)
    res|=4;
  StrCpy(buf,"A!b..Ab ab");
  buf[1]=CH_CURSOR;
  ACSingleFileAdd(buf);
  b=HashFind("ab",ac.hash_table,HTT_WORD);
  if (b && a!=b && a->hits==4 && b->hits==1 && ac.num_words==2 &&
      !StrCmp(buf,"Ab") && !StrCmp(buf+5,"Ab"))
    res|=8;
  ACMainFileLstTraverse("T:/Misc/Tour/Tour6.IN*");
  c=HashFind("BootHDIns",ac.hash_table,HTT_WORD);
  if (c && c->hits==1 && ac.num_words>10)
    res|=16;
  for (i=0;i<=AC_FILLINS_NUM;i++) {
    rank[i].hits=i/2;
    ACFillInAdd(&rank[i]);
  }
  if (ac.num_fillins==AC_FILLINS_NUM && ac.fillin_matches[0]==&rank[10] &&
      ac.fillin_matches[1]==&rank[8] && ac.fillin_matches[2]==&rank[9] &&
      ac.fillin_matches[9]==&rank[0] && ac.fillin_matches[10]==&rank[1])
    res|=32;
  rank[11].hits=0;
  ACFillInAdd(&rank[11]);
  if (ac.fillin_matches[9]==&rank[0] && ac.fillin_hits[1]==4 &&
      ac.fillin_matches[10]==&rank[1])
    res|=64;
  ac.cur_word=NULL;
  res|=PopUp("ACScanPane;",Fs)<<7;
  Free(ac.cur_word);
  HashTableDel(ac.hash_table);
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  MemCpy(&acd,&saved_dict,sizeof(CAutoCompleteDictGlbls));
  AutoComplete(on);
  "AutoComplete words %X DONE\n",res;
}

ACScanProbe;
