U0 IntrinsicAOTProbe()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  "Intrinsic AOT compile %d\n",Cmp("::/IntrinsicProbe.HC",,"B:/Intrinsic.BIN.Z");
  "Intrinsic AOT load %d\n",!!Load("B:/Intrinsic.BIN.Z",LDF_SILENT);
}

IntrinsicAOTProbe;
