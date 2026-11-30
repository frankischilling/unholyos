I64 HashListProbe()
{
  CHashTable *table=HashTableNew(16);
  CHashGeneric *entry;
  I64 res=0;
  if (!HashLstAdd(NULL,HTT_FRAME_PTR,table) &&
      !HashDefineLstAdd("MISSING_HASH_LIST_PROBE",HTT_FRAME_PTR,table)) res|=1;
  if (HashLstAdd("@orphan\0first\0@same\0second\0",HTT_FRAME_PTR,table)==2)
    res|=2;
  if ((entry=HashFind("orphan",table,HTT_FRAME_PTR)) && entry->user_data0==-1)
    res|=4;
  if ((entry=HashFind("same",table,HTT_FRAME_PTR)) && !entry->user_data0)
    res|=8;
  if ((entry=HashFind("second",table,HTT_FRAME_PTR)) && entry->user_data0==1)
    res|=0x10;
  DefineLstLoad("HASH_LIST_PROBE","alpha\0beta\0@gamma\0");
  if (HashDefineLstAdd("HASH_LIST_PROBE",HTT_FRAME_PTR,table)==2 &&
      (entry=HashFind("gamma",table,HTT_FRAME_PTR)) && entry->user_data0==1)
    res|=0x20;
  HashTableDel(table);
  return res;
}

"Hash list ABI %X DONE\n",HashListProbe;
