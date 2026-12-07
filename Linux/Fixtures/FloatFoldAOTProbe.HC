U0 FloatFoldAOTRun()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  "FP fold AOT compile %d\n",Cmp("::/FloatFoldProbe.HC",,"B:/FloatFoldProbe.BIN.Z");
  "FP fold AOT load %d\n",!!Load("B:/FloatFoldProbe.BIN.Z",LDF_SILENT);
}

FloatFoldAOTRun;
