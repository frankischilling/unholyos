// Keep the original GodDict.HC intact, including its chars_bmp_word spelling.
U0 DictKeys()
{
  I64 flags=0;
  CHashDefineStr *previous=DefineLoad("chars_bmp_word","char_bmp_hex_numeric");
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'a',0,0);
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  if (dict_file)
    RunGodDict(dict_file);
  else
    RunGodDict;
  if (HashFind("chars_bmp_word",Fs->hash_table,HTT_DEFINE_STR)==previous)
    flags|=1;
  U8 *fail="throw('Dict');";
  FileWrite("B:/DictFail.HC",fail,StrLen(fail));
  try
    RunGodDict("B:/DictFail.HC");
  catch {
    if (Fs->except_ch=='Dict') flags|=2;
    Fs->catch_except=TRUE;
  }
  if (HashFind("chars_bmp_word",Fs->hash_table,HTT_DEFINE_STR)==previous)
    flags|=4;
  HashRemDel(previous,Fs->hash_table);
  if (!HashFind("chars_bmp_word",Fs->hash_table,HTT_DEFINE_STR))
    flags|=8;
  "        Dictionary aliases %X DONE\n",flags;
}
DictKeys;;

U0 DictWords()
{
  U64 hash=14695981039346656037;
  I64 i;
  U8 *word,*p;
  for (i=0;i<2048;i++) {
    p=word=ACDWord(i*7919);
    do
      hash=(hash^*p)*1099511628211;
    while (*p++);
    Free(word);
  }
  "        Dictionary words %016X DONE\n",hash;
}
DictWords;
