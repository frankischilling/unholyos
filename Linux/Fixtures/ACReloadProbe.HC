// Load Sup1CodeScraps/ACMisspell.HC before running this probe.
U0 ACSpellingProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *first,*last;
  I64 bits=0;
  DocPrint(doc,"Horse, ALBATROSS qzxqq!\nApple zzqqx.");
  DocRecalc(doc);
  first=doc->head.next;
  last=doc->head.last;
  doc->cur_entry=first;
  doc->cur_col=0;
  ACMisspelledFind(doc);
  if (doc->cur_entry==first && doc->cur_col==17 && !doc->owning_task)
    bits|=1;
  DocLock(doc);
  doc->cur_col=first->max_col;
  ACMisspelledFind(doc);
  if (doc->cur_entry==last && doc->cur_col==6 && doc->owning_task==Fs)
    bits|=2;
  doc->cur_col=last->max_col;
  ACMisspelledFind(doc);
  if (DocUnlock(doc) && doc->cur_entry==first && doc->cur_col==17)
    bits|=4;
  if (!StrCmp(first->tag,"Horse, ALBATROSS qzxqq!") && !StrCmp(last->tag,"Apple zzqqx."))
    bits|=8;
  DocDel(doc);
  "AC spelling %X DONE\n",bits;
}

U0 ACReloadProbe()
{
  CBlkDev *bd=Let2BlkDev('B',FALSE);
  CHashTable *saved_table=ac.hash_table;
  CAutoCompleteDictGlbls saved;
  CHashGeneric *apple,*again,*pear;
  CDoc *doc;
  U8 *dir,*defs,*prev,*s;
  U8 words[16];
  I64 bits=0,hits;
  Bool silent;
  // ACScanProbe created this RAM drive.
  if (!bd || bd->type!=BDT_RAM || FileFind("B:/Adam"))
    return;
  dir=DirCur;
  MemSet(words,0,sizeof(words));
  words[0]=ACD_WORD_CHAR;
  StrCpy(words+1,"Apple");
  StrCpy(words+9,"Pear");
  words[14]=1;
  words[15]=2;
  Cd("B:/");
  DirMk("Adam");
  DirMk("Adam/AutoComplete");
  MemCpy(&saved,&acd,sizeof(CAutoCompleteDictGlbls));
  ac.hash_table=HashTableNew(16,adam_task);
  acd.word_lst=prev=AStrNew("old");
  acd.word_lst_size=4;
  acd.num_words=123;
  acd.has_words=FALSE;
  acd.has_defs=TRUE;
  acd.num_fillins=2;
  acd.fillins[0]=words;

  silent=Silent;
  ACDWordsLoad;
  Silent(silent);
  if (!acd.num_words && acd.word_lst==prev && acd.word_lst_size==4)
    bits|=1;
  FileWrite(ACD_WORD_FILENAME,words,sizeof(words));
  ACDWordsLoad;
  apple=HashFind("APPLE",ac.hash_table,HTT_DICT_WORD);
  pear=HashFind("PEAR",ac.hash_table,HTT_DICT_WORD);
  if (acd.num_words==2 && acd.word_lst_size==16 &&
      !MemCmp(acd.word_lst,words,16))
    bits|=2;
  if (apple && pear && !apple->user_data0 && pear->user_data0==513 &&
      apple->str==apple+1 && apple->use_cnt==2)
    bits|=4;
  if (!acd.has_words && acd.has_defs && acd.num_fillins==2 &&
      acd.fillins[0]==words)
    bits|=8;

  ACDWordsLoad;
  again=HashFind("APPLE",ac.hash_table,HTT_DICT_WORD);
  if (apple && again && apple!=again &&
      HashFind("APPLE",ac.hash_table,HTT_DICT_WORD,2)==apple)
    bits|=16;
  if (again) {
    defs=CAlloc(2*ACD_BLK_SIZE);
    defs[0]=ACD_WORD_CHAR;
    StrCpy(defs+1,"Apple");
    defs[7]=defs[13]=ACD_DEF_CHAR;
    StrCpy(defs+8,"Pome");
    StrCpy(defs+14,"Fruit");
    defs[20]=ACD_WORD_CHAR;
    StrCpy(defs+21,"Pear");
    FileWrite(ACD_DEF_FILENAME,defs,2*ACD_BLK_SIZE);
    Free(defs);
    doc=DocNew;
    hits=again->use_cnt;
    ACDDefsPut(doc,"apple",2);
    if (again->use_cnt==hits+3)
      bits|=32;
    s=DocSave(doc);
    if (StrMatch("Fruit",s) && !StrMatch("Pome",s))
      bits|=64;
    Free(s);
    DocDel(doc);
    hits=again->use_cnt;
    if (!ACDDefGet("apple",0) && !ACDDefGet("apple",-1) &&
        again->use_cnt==hits+2)
      bits|=128;
  }
  HashTableDel(ac.hash_table);
  ac.hash_table=saved_table;
  Free(acd.word_lst);
  MemCpy(&acd,&saved,sizeof(CAutoCompleteDictGlbls));
  Cd(dir);
  Free(dir);
  "AC reload %X DONE\n",bits;
}

// ACFill.HC looks up the word before opening the dictionary on the current drive.
U0 ACDriveProbe()
{
  CHashTable *saved=ac.hash_table,*table=HashTableNew(16,adam_task);
  CHashGeneric *apple=ACAlloc(sizeof(CHashGeneric)+6);
  CDrv *dv=Fs->cur_dv;
  CDoc *doc=DocNew;
  I64 words=acd.num_words,i,err,bits=0;
  U8 *s,*list=acd.word_lst;
  Bool quiet=Silent(TRUE);
  ac.hash_table=table;
  apple->str=apple+1;
  StrCpy(apple->str,"APPLE");
  apple->type=HTT_DICT_WORD;
  HashAdd(apple,table);
  acd.num_words=123;
  for (i=0;i<9;i++) {
    err=0;
    s=NULL;
    try {
      Fs->cur_dv=NULL;
      switch (i) {
        case 0: s=ACDDefGet("Apple"); break;
        case 1: s=ACDDefsGet("Apple"); break;
        case 2: ACDDefsPut(doc,"Apple"); break;
        case 3: ACDDefsPut(doc,"Apple",2); break;
        case 4: s=ACDDefGet("Pear"); break;
        case 5: s=ACDDefGet("Apple",0); break;
        case 6: Ed("DN:Apple,1"); break;
        case 7: ACInit; break;
        case 8: ACDWordsLoad; break;
      }
    } catch {
      Fs->cur_dv=dv;
      err=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    Fs->cur_dv=dv;
    if (!s && (i==4 && !err || i!=4 && err=='Drv'))
      bits|=1<<i;
    if (i==7 && ac.hash_table==table && acd.num_words==123)
      bits|=512;
    Free(s);
  }
  Silent(quiet);
  if (ac.hash_table==table && apple->use_cnt==6)
    bits|=1024;
  if (!acd.num_words && acd.word_lst==list)
    bits|=2048;
  s=DocSave(doc);
  if (StrMatch("Apple:",s))
    bits|=4096;
  Free(s);
  acd.num_words=words;
  HashTableDel(ac.hash_table);
  ac.hash_table=saved;
  DocDel(doc);
  "AC drive %X DONE\n",bits;
}

ACSpellingProbe;
ACReloadProbe;
ACDriveProbe;
