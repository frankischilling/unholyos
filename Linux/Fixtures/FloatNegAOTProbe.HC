U0 FloatNegAOTRun()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  "FP minus compile %d\n",Cmp("::/FloatNegProbe.HC",,"B:/FloatNegProbe.BIN.Z");
  "FP minus load %d\n",!!Load("B:/FloatNegProbe.BIN.Z",LDF_SILENT);
}
FloatNegAOTRun;
