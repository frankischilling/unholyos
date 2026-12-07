U0 FloatConvertAOTRun()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  "FP AOT compile %d\n",Cmp("::/FloatConvertProbe.HC",,"B:/FloatConvertProbe.BIN.Z");
  "FP AOT load %d\n",!!Load("B:/FloatConvertProbe.BIN.Z",LDF_SILENT);
}

FloatConvertAOTRun;
