// Exercise the shared symbol and dictionary table from Adam/AutoComplete.
Bool ACProbeInput(U8 *expected)
{
  I64 ch;
  Bool match=TRUE;
  while (Fs->next_input_filter_task!=Fs) Yield;
  while (ScanKey(&ch)) {
    if (*expected) {
      if (ch!=*expected++) match=FALSE;
    } else
      match=FALSE;
  }
  return match && !*expected;
}

I64 ACProbePane()
{
  CDoc *doc=DocNew;
  CHashGeneric *dict=CAlloc(sizeof(CHashGeneric)+16);
  CHashAC *symbol=CAlloc(sizeof(CHashAC));
  I64 res=0;
  dict->type=HTT_DICT_WORD;
  dict->str=dict+1;
  StrCpy(dict->str,"ABBEY");
  dict->user_data0=42;
  HashAdd(dict,ac.hash_table);
  symbol->type=HTT_WORD;
  symbol->str=StrNew("ABS");
  symbol->hits=1;
  HashAdd(symbol,ac.hash_table);
  DocPrint(doc,"AB");
  doc->cur_entry=doc->head.next;
  doc->cur_col=2;
  DocLock(doc);
  ACPutChoices(doc,doc->head.next,Fs,TRUE);
  if (ac.partial_len==2 && !StrCmp(ac.cur_word,"AB") && ac.fillin_matches[0]==symbol)
    res|=1;
  if (ac.num_fillins==2 && ac.fillin_matches[1]==dict && !ac.fillin_hits[1])
    res|=2;
  HashRemDel(symbol,ac.hash_table);
  DocLock(doc);
  ACPutChoices(doc,doc->head.next,Fs,TRUE);
  if (ac.num_fillins==1 && ac.fillin_matches[0]==dict && !ac.fillin_hits[0])
    res|=4;
  HashRemDel(dict,ac.hash_table);
  DocDel(doc);
  return res;
}

U0 ACCompletionProbe()
{
  Bool old=AutoComplete(OFF);
  CAutoCompleteGlbls saved;
  CAutoCompleteDictGlbls saved_dict;
  CHashAC entry;
  U8 word[32];
  I64 bits=0;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  MemCpy(&saved_dict,&acd,sizeof(CAutoCompleteDictGlbls));

  // In receives the suffix as the format, with no additional arguments.
  word[0]=ACD_WORD_CHAR;
  acd.fillins[0]=word;
  ac.fillin_matches[0]=&entry;
  acd.num_fillins=ac.num_fillins=1;
  ac.partial_len=4;
  entry.str="Task%%ab";
  ACFillIn(1);
  if (ACProbeInput("%ab")) bits|=1;
  StrCpy(word+1,"Test%%xy");
  ACDFillin(0);
  if (ACProbeInput("%xy")) bits|=2;
  entry.str="Task%d";
  try {
    ACFillIn(1);
  } catch {
    if (Fs->except_ch=='StrPrint') bits|=4;
    Fs->catch_except=TRUE;
  }
  StrCpy(word+1,"Test%s");
  try {
    ACDFillin(0);
  } catch {
    if (Fs->except_ch=='StrPrint') bits|=8;
    Fs->catch_except=TRUE;
  }
  if (ACProbeInput("")) bits|=16;

  ac.hash_table=HashTableNew(16,adam_task);
  ac.cur_word=NULL;
  ac.num_fillins=0;
  acd.has_words=FALSE;
  bits|=PopUp("ACProbePane;",Fs)<<5;
  Free(ac.cur_word);
  HashTableDel(ac.hash_table);
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  MemCpy(&acd,&saved_dict,sizeof(CAutoCompleteDictGlbls));
  AutoComplete(old);
  "Completion inputs %X DONE\n",bits;
}

ACCompletionProbe;
