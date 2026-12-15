// Report drive letters after discovery. Do not change or write files.
U0 MacDrives()
{
  I64 i,kind;
  CDrv *dv;
  MountIDEAuto;
  for (i='A';i<='Z';i++) {
    dv=Let2Drv(i,FALSE);
    if (dv && dv->bd) {
      kind=MacInfo('Drive',i);
      if (kind>0)
        "%c  %c  %d blocks\n",i,kind,dv->size;
      else if (kind<0)
        "%c  %d blocks\n",i,dv->size;
    }
  }
}
MacDrives;
