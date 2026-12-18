Bool AdamDCAOT()
{
  CHash *entry;
  return !BootProbeProject("::/AdamDCProbe.HC",,"B:/AdamDCProbe.BIN.Z") &&
      Load("B:/AdamDCProbe.BIN.Z",LDF_SILENT) &&
      (entry=HashFind("AdamDCModuleValue",Fs->hash_table,HTT_EXPORT_SYS_SYM)) &&
      Call(HashVal(entry))==GR_FILE_MAX;
}

"Adam device context module %d DONE\n",AdamDCAOT;
