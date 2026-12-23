U0 RegistryDefaultsAOT()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=1023;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  if (!BootProbeProject("::/RegistryDefaultsProbe.HC",,"B:/Defaults.BIN.Z") &&
      Load("B:/Defaults.BIN.Z",LDF_SILENT))
    "Registry module DONE\n";
}

RegistryDefaultsAOT;
