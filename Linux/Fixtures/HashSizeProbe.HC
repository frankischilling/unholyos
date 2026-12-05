I64 HashSizeProbe()
{
  CHashTable *table=HashTableNew(1);
  CHashGeneric *word=CAlloc(sizeof(CHashGeneric)),*dict=CAlloc(sizeof(CHashGeneric)),
      *file=CAlloc(sizeof(CHashGeneric));
  U8 *dict_name=StrNew("reference-dict"),*file_data=MAlloc(357);
  I64 bits=0,base=MSize2(table)+MSize2(table->body);
  if (!HashTableSize2(NULL))
    bits|=1;
  if (HashTableSize2(table)==base)
    bits|=2;
  word->type=HTT_WORD;
  word->str=StrNew("reference-word");
  HashAdd(word,table);
  base+=MSize2(word)+MSize2(word->str);
  if (HashTableSize2(table)==base)
    bits|=4;
  dict->type=HTT_DICT_WORD;
  dict->str=dict_name;
  HashAdd(dict,table);
  base+=MSize2(dict);
  if (HashTableSize2(table)==base)
    bits|=8;
  file->type=HTT_FILE;
  file->str=StrNew("reference-file");
  file->user_data0=file_data;
  HashAdd(file,table);
  base+=MSize2(file)+MSize2(file->str)+MSize2(file_data);
  if (HashTableSize2(table)==base)
    bits|=16;
  HashTableDel(table);
  Free(dict_name);
  return bits;
}
I64 HashSortCmp(U8 *left,U8 *right)
{
  return *left-*right;
}

Bool HashSortProbe()
{
  U8 keys[4];
  keys[0]=6;
  keys[1]=3;
  keys[2]=9;
  keys[3]=3;
  QSort(keys,4,1,&HashSortCmp);
  return keys[0]==3 && keys[1]==3 && keys[2]==6 && keys[3]==9;
}

"Hash size %X DONE\n",HashSizeProbe;
"Hash sort %d DONE\n",HashSortProbe;
