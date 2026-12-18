U0 DocCallbacksBuild()
{
  CBlkDev *ram;
  I64 err,print_err;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  print_err=BootProbeProject("::/DocPrintProbe.HC",,"B:/DocPrint.BIN");
  err=BootProbeProject("::/DocCallbacksProbe.HC",,"B:/DocCallbacks.BIN");
  "Doc print compile %d\n",print_err;
  if (!print_err)
    Load("B:/DocPrint.BIN",LDF_SILENT);
  "Callback compile %d\n",err;
  if (!err)
    Load("B:/DocCallbacks.BIN",LDF_SILENT);
}

DocCallbacksBuild;
