U0 DocTreeStateAOT()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=1023;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  if (!BootProbeProject("::/DocTreeStateProbe.HC",,"B:/TreeState.BIN.Z") &&
      Load("B:/TreeState.BIN.Z",LDF_SILENT))
    "Tree state module DONE\n";
}

DocTreeStateAOT;
