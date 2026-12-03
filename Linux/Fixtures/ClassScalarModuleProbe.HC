U0 ClassScalarModule()
{
  U8 *source="::/ClassScalarWidthsProbe.HC";
  U8 *module="B:/ClassScalarWidthsProbe.BIN.Z";
  I64 errors,value=-1;
  CHash *entry;

  if (!FileFind(source))
    source="B:/ClassScalarWidthsProbe.HC";
  errors=Cmp(source,,module);
  if (!errors && Load(module,LDF_SILENT) &&
      (entry=HashFind("ClassScalarWidths",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    value=Call(HashVal(entry));
  "Class scalar compile %d\n",errors;
  "Class scalar module %X DONE\n",value;
}

ClassScalarModule;
