I64 HashLogicalProbe()
{
  CHashGeneric *entry=CAlloc(sizeof(CHashGeneric));
  CHashDefineStr *def=CAlloc(sizeof(CHashDefineStr));
  I64 checks=0;
  entry->str=StrNew("test-word");
  entry->type=HTT_WORD;
  if (HashEntrySize(entry)==9)
    checks|=1;
  entry->type=HTT_FILE;
  entry->user_data0=MAlloc(123);
  if (HashEntrySize(entry)==MSize(entry->user_data0))
    checks|=2;
  def->type=HTT_DEFINE_STR;
  def->data=StrNew("defined string");
  if (HashEntrySize(def)==MSize(def->data))
    checks|=4;
  entry->type=HTT_DICT_WORD;
  if (HashEntrySize(entry)==-1)
    checks|=8;
  Free(entry->user_data0);
  Free(entry->str);
  Free(entry);
  Free(def->data);
  Free(def);
  return checks;
}
"Hash logical %X DONE\n",HashLogicalProbe;
