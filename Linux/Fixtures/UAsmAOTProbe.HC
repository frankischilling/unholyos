// Run on a fresh guest with both probe sources on the boot volume.
U0 UAsmAOTRun()
{
  CBlkDev *bd;
  I64 uasm_errs,data_errs;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  uasm_errs=Cmp("::/UAsmProbe.HC",,"B:/UAsmProbe.BIN.Z");
  data_errs=Cmp("::/AsmDataListProbe.HC",,"B:/AsmDataListProbe.BIN.Z");
  "UAsm AOT compile %d\n",uasm_errs;
  "UAsm AOT load %d\n",!!Load("B:/UAsmProbe.BIN.Z",LDF_SILENT);
  "Asm data AOT compile %d\n",data_errs;
  "Asm data AOT load %d\n",!!Load("B:/AsmDataListProbe.BIN.Z",LDF_SILENT);
}

UAsmAOTRun;
