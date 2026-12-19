// Exercise Terry A. Davis's Kernel/KDefine.HC on a private list of definitions.
U0 DefineEntryProbe()
{
  U0 (*load)(),(*undefined)(U8 *);
  CHashTable *table=HashTableNew(16),*saved=Fs->hash_table;
  CHashDefineStr *first,*last;
  U8 *stk=GetRSP;
  I64 bits=0;
  load=&SysDefinesLoad;
  undefined=&UndefinedDefine;
  table->next=saved;
  Fs->hash_table=table;
  (*load)();
  first=HashSingleTableFind("ST_OFF_ON",table,HTT_DEFINE_STR);
  last=HashSingleTableFind("ST_INT_NAMES",table,HTT_DEFINE_STR);
  if (first && last && first->cnt==2 && !StrCmp(first->sub_idx[1],"On") &&
      !StrCmp(last->sub_idx[14],"Page Fault")) bits|=1;
  if (first && last && first->src_link && last->src_link &&
      !StrNCmp(first->src_link,"AD:0x",5) && !StrNCmp(last->src_link,"AD:0x",5) &&
      Str2I64(first->src_link+5,16) && Str2I64(last->src_link+5,16) &&
      StrCmp(first->src_link,last->src_link)) bits|=2;
  (*load)();
  if (first && HashFind("ST_OFF_ON",table,HTT_DEFINE_STR,2)==first &&
      HashFind("ST_OFF_ON",table,HTT_DEFINE_STR)!=first) bits|=4;
  Fs->hash_table=saved;
  table->next=NULL;
  HashTableDel(table);
  try {
    (*undefined)("ProbeMissing");
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='UndefDef') bits|=8;
  }
  if (GetRSP==stk) bits|=16;
  "Define entries %X DONE\n",bits;
}

DefineEntryProbe;
