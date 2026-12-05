U0 InlineAsmRegisterModule()
{
  CBlkDev *bd;
  U8 *source="::/InlineAsmRegisterProbe.HC";
  U8 *module="B:/InlineAsmRegisterProbe.BIN.Z";
  I64 errors,value=-1;
  CHash *entry;

  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  if (!FileFind(source))
    source="B:/InlineAsmRegisterProbe.HC";
  errors=Cmp(source,,module);
  if (!errors && Load(module,LDF_SILENT) &&
      (entry=HashFind("InlineAsmRegisterChecks",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    value=Call(HashVal(entry));
  "Inline asm compile %d\n",errors;
  "Inline asm module %X DONE\n",value;
}

InlineAsmRegisterModule;
