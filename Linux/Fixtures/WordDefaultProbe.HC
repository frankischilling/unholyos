I64 WDWord(I64 value="word default") {return value;}
U64 WDUWord(U64 value=("prefix word"+7)) {return value;}
U8 *WDPointer(U8 *value="pointer default") {return value;}

class WDRecord
{
  I64 value;
};

U8 *WDClass(U8 *value,U8 *name=lastclass) {return name;}

U0 WDProbe()
{
  I64 res=0,p=WDWord,q=WDUWord;
  WDRecord records[4],*rec=records+1;
  U8 bytes[4],*bp=bytes+1;
  "WD pointer classes %s %s\n",WDClass(rec+1),WDClass(1+rec);
  "WD chained classes %s %s\n",WDClass(1+rec+1),WDClass(2-rec);
  "WD nested classes %s %s\n",WDClass(2+(1+rec)),WDClass(2-(1+rec));
  "WD byte classes %s %s\n",WDClass(1+bp),WDClass(2-bp);
  if (!StrCmp(WDPointer,"pointer default")) res|=1;
  if (WDWord(123)==123 && WDUWord(456)==456) res|=2;
#ifjit
  CHashFun *f=HashFind("WDWord",Fs->hash_table,HTT_FUN),
    *g=HashFind("WDUWord",Fs->hash_table,HTT_FUN);
  // MLF_STR_DFT_AVAILABLE is bit 2 in the pinned member record.
  if (f->member_lst_and_root->flags&4 &&
      f->member_lst_and_root->dft_val==p && !StrCmp(p,"word default")) res|=4;
  if (g->member_lst_and_root->flags&4 &&
      g->member_lst_and_root->dft_val==q && !StrCmp(q,"word")) res|=8;
#else
  I64 word_base=&WDWord,uword_base=&WDUWord;
  if (AbsI64(p-word_base)<65536 && !StrCmp(p,"word default")) res|=4;
  if (AbsI64(q-uword_base)<65536 && !StrCmp(q,"word")) res|=8;
#endif
  "Word defaults %X DONE\n",res;
}

WDProbe;
