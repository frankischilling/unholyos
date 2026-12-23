U0 DocTreeLockAOT()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=1023;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  if (!BootProbeProject("::/DocTreeLockProbe.HC",,"B:/TreeLock.BIN.Z") &&
      Load("B:/TreeLock.BIN.Z",LDF_SILENT))
    "Tree lock module DONE\n";
}

DocTreeLockAOT;
