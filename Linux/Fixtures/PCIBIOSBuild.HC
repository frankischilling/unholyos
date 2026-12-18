U0 PCIBIOSBuild()
{
  CBlkDev *ram;
  I64 err;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  err=BootProbeProject("::/PCIBIOSProbe.HC",,"B:/PCIBIOSProbe.BIN");
  "PCI compile %d\n",err;
  if (!err)
    Load("B:/PCIBIOSProbe.BIN",LDF_SILENT);
}

PCIBIOSBuild;
