U0 ClassReturnModule()
{
  U8 *source="::/ClassReturnProbe.HC";
  U8 *module="B:/ClassReturnProbe.BIN.Z";
  I64 errors,value=-1;
  CHash *entry;

  if (!FileFind(source))
    source="B:/ClassReturnProbe.HC";
  errors=Cmp(source,,module);
  if (!errors && Load(module,LDF_SILENT) &&
      (entry=HashFind("ClassReturnChecks",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    value=Call(HashVal(entry));
  "Class return compile %d\n",errors;
  "Class return module %X DONE\n",value;
}

ClassReturnModule;
