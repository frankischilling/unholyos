U0 FloatPoolAOTRun()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  "FP pool AOT compile %d\n",Cmp("::/FloatPoolProbe.HC",,"B:/FloatPoolProbe.BIN.Z");
  "FP pool AOT load %d\n",!!Load("B:/FloatPoolProbe.BIN.Z",LDF_SILENT);
}

FloatPoolAOTRun;
