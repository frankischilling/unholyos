// Terry A. Davis's Adam/God/HolySpirit.HC and the Sup1Words command
// from Demo/AcctExample/TOS/TOSHolySpirit.HC at c26482bb6ad3f80106d28504ec5db3c6a360732c.
U64 WordListHash()
{
  U64 hash=0xCBF29CE484222325;
  I64 i;
  U8 *p;
  for (i=0;i<god.num_words;i++) {
    p=god.words[i];
    do
      hash=(hash^*p)*0x100000001B3;
    while (*p++);
  }
  return hash;
}

I64 WordMaskProbe()
{
  I64 bits=0,boot=god.num_words,count,flags;
  U8 *bad="?:/Bad/*",**saved,*old;
  U64 hash;
  Bool quiet;
  count=GodInit("~/Sup1/Sup1Words/HappyWords.TXT*");
  hash=WordListHash;
  "Happy words %d %016X\n",count,hash;
  if (!count) return 0;
  saved=god.words;
  old=god.word_file_mask;
  flags=god.word_fuf_flags;
  quiet=Silent;
  try
    GodInit(bad,"+p");
  catch {
    if (Fs->except_ch=='FUF' && god.word_file_mask==old &&
        god.word_fuf_flags==flags && god.words==saved)
      bits|=1;
    Fs->catch_except=TRUE;
  }
  try
    GodInit(bad,"-O");
  catch {
    if (Fs->except_ch=='Drv') bits|=2;
    Fs->catch_except=TRUE;
  }
  Silent(quiet);
  if (!StrCmp(god.word_file_mask,bad) && god.word_fuf_flags==(flags&~FUF_CLUS_ORDER))
    bits|=4;
  if (god.words==saved && god.num_words==count && WordListHash==hash)
    bits|=8;
  if (GodInit("~/Sup1/Sup1Words/HappyWords.TXT*")==count && WordListHash==hash)
    bits|=16;
  if (GodInit==boot) bits|=32;
  return bits;
}

"Word masks %X DONE\n",WordMaskProbe;
