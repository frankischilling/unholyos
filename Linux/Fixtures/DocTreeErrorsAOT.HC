U0 DocTreeErrorsAOT()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=1023;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  if (!BootProbeProject("::/DocTreeErrors.HC",,"B:/TreeErrors.BIN.Z") &&
      Load("B:/TreeErrors.BIN.Z",LDF_SILENT))
    "Tree file module DONE\n";
}

DocTreeErrorsAOT;
