U0 DocCallbacksBuild()
{
  CBlkDev *ram;
  I64 err;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  err=Cmp("::/DocCallbacksProbe.HC",,"B:/DocCallbacks.BIN");
  "Callback compile %d\n",err;
  if (!err)
    Load("B:/DocCallbacks.BIN",LDF_SILENT);
}

DocCallbacksBuild;
