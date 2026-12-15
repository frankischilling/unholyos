// Report drive letters after discovery. Do not change or write files.
U0 MacDrives()
{
  I64 i;
  CDrv *dv;
  MountIDEAuto;
  for (i='A';i<='Z';i++) {
    dv=Let2Drv(i,FALSE);
    if (dv && dv->bd)
      "%c  %d blocks\n",i,dv->size;
  }
}
MacDrives;
