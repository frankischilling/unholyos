I64 WDWord(I64 value="word default") {return value;}
U64 WDUWord(U64 value=("prefix word"+7)) {return value;}
U8 *WDPointer(U8 *value="pointer default") {return value;}

U0 WDProbe()
{
  I64 res=0,p=WDWord,q=WDUWord;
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
