U0 ClassDeclModule()
{
  CBlkDev *bd;
  U8 *source="::/ClassDeclProbe.HC";
  CHashClass *first=HashFind("CDeclFirst",Fs->hash_table,HTT_CLASS),
      *second=HashFind("CDeclSecond",Fs->hash_table,HTT_CLASS);
  CHash *entry;
  I64 value=-1;
  Bool linked=first && second && second->fwd_class==first;

  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  if (!FileFind(source))
    source="B:/ClassDeclProbe.HC";
  "Class declaration compile %d\n",
        Cmp(source,,"B:/ClassDeclProbe.BIN.Z");
  if (Load("B:/ClassDeclProbe.BIN.Z",LDF_SILENT) &&
      (entry=HashFind("ClassDeclValues",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    value=Call(HashVal(entry));
  "Class declaration module %d link %d\n",value,linked;
}

ClassDeclModule;
