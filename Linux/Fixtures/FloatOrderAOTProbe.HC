U0 FloatOrderAOTRun()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  "FP order compile %d\n",Cmp("::/FloatOrderProbe.HC",,"B:/FloatOrderProbe.BIN.Z");
  "FP order load %d\n",!!Load("B:/FloatOrderProbe.BIN.Z",LDF_SILENT);
}
FloatOrderAOTRun;
