// Run on a fresh guest with the probe sources on the boot volume.
U0 UAsmAOTRun()
{
  CBlkDev *bd;
  I64 uasm_errs,data_errs,member_errs,directive_errs;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  uasm_errs=Cmp("::/UAsmProbe.HC",,"B:/UAsmProbe.BIN.Z");
  data_errs=Cmp("::/AsmDataListProbe.HC",,"B:/AsmDataListProbe.BIN.Z");
  member_errs=Cmp("::/AsmMemberOffsetProbe.HC",,"B:/AsmMemberOffsetProbe.BIN.Z");
  directive_errs=Cmp("::/AsmDirectiveProbe.HC",,"B:/AsmDirectiveProbe.BIN.Z");
  "UAsm AOT compile %d\n",uasm_errs;
  "UAsm AOT load %d\n",!!Load("B:/UAsmProbe.BIN.Z",LDF_SILENT);
  "Asm data AOT compile %d\n",data_errs;
  "Asm data AOT load %d\n",!!Load("B:/AsmDataListProbe.BIN.Z",LDF_SILENT);
  "Asm members AOT compile %d\n",member_errs;
  "Asm members AOT load %d\n",!!Load("B:/AsmMemberOffsetProbe.BIN.Z",LDF_SILENT);
  "Asm directives AOT compile %d\n",directive_errs;
  "Asm directives AOT load %d\n",!!Load("B:/AsmDirectiveProbe.BIN.Z",LDF_SILENT);
}

UAsmAOTRun;
