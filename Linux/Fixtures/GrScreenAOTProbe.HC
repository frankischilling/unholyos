#ifaot
public U8 *GrScreenZoomAddress()
{
  return &GrScaleZoom;
}
#else
Bool GrScreenAOTProbe()
{
  CHash *entry;
  U8 *(*zoom_address)();
  if (BootProbeProject("::/GrScreenAOTProbe.HC",,"B:/GrScreenAOTProbe.BIN.Z") ||
      !Load("B:/GrScreenAOTProbe.BIN.Z",LDF_SILENT))
    return FALSE;
  entry=HashFind("GrScreenZoomAddress",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry)
    return FALSE;
  zoom_address=HashVal(entry);
  return zoom_address()==&GrScaleZoom;
}

"GrScreen module %d DONE\n",GrScreenAOTProbe;
#endif
