U0 StreamDocBuild()
{
  CBlkDev *ram;
  I64 err;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=511;
    if (BlkDevAdd(ram,,FALSE,TRUE)!=1) return;
  }
  err=Cmp("::/StreamDocProbe.HC",,"B:/StreamDocProbe.BIN.Z");
  "StreamDoc AOT compile %d\n",err;
  if (!err)
    "StreamDoc AOT load %d\n",!!Load("B:/StreamDocProbe.BIN.Z",LDF_SILENT);
}

StreamDocBuild;
