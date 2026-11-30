U0 NarrowRegisterAOTRun()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  "Narrow AOT compile %d\n",Cmp("::/NarrowRegisterProbe.HC",,"B:/NarrowRegisterProbe.BIN.Z");
  "Narrow AOT load %d\n",!!Load("B:/NarrowRegisterProbe.BIN.Z",LDF_SILENT);
}

NarrowRegisterAOTRun;
