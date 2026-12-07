U0 FloatPromoteAOTRun()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  "FP promote AOT compile %d\n",Cmp("::/FloatPromoteProbe.HC",,"B:/FloatPromoteProbe.BIN.Z");
  "FP promote AOT load %d\n",!!Load("B:/FloatPromoteProbe.BIN.Z",LDF_SILENT);
}

FloatPromoteAOTRun;
