U0 DocConversionAOTRun()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
      return;
  }
  "Doc conversion compile %d\n",Cmp("::/DocToTXTProbe.HC",,"B:/DocToTXT.BIN.Z");
  "Doc conversion load %d\n",!!Load("B:/DocToTXT.BIN.Z",LDF_SILENT);
}

DocConversionAOTRun;
