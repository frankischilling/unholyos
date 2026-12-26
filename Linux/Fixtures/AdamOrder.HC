// MakeAdam.HC includes Gr/MakeGr before DolDoc/MakeDoc, then sets RLf_DOC.
// Check that Adam owns one copy of each definition.
Bool AdamListOwn(U8 *name)
{
  CHashTable *table=Fs->hash_table;
  if (!HashSingleTableFind(name,table,HTT_DEFINE_STR))
    return FALSE;
  while (table=table->next)
    if (HashSingleTableFind(name,table,HTT_DEFINE_STR))
      return FALSE;
  return TRUE;
}

U0 AdamOrder()
{
  I64 bits=0;
  if (AdamListOwn("ST_RAINBOW_10")) bits|=1;
  if (AdamListOwn("ST_DOC_CMDS")) bits|=2;
  if (AdamListOwn("ST_DOC_FLAGS")) bits|=4;
  if (AdamListOwn("ST_LINK_TYPES")) bits|=8;
  if (sys_clip_doc && Bt(&sys_run_level,RLf_DOC)) bits|=16;
  if (AdamListOwn("ST_HOST_OSES")) bits|=32;
  if (AdamListOwn("ST_BIBLE_LINES")) bits|=64;
  if (AdamListOwn("DD_KERNEL")) bits|=128;
  "Adam definitions %X DONE\n",bits;
}

AdamOrder;
