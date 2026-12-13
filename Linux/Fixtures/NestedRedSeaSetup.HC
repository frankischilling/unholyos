// The next probe needs an empty slot for a 1,024-block RAM drive.
// Only the nested image test DVD includes this setup file.
U0 NestedRedSeaSetup()
{
  CDrv *dv=Let2Drv('B',FALSE);
  if (dv && dv->bd->type==BDT_RAM)
    BlkDevDel(dv->bd);
}

NestedRedSeaSetup;
