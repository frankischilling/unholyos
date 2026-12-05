_extern SYS_VAR_INIT_FLAG Bool aot_zero_init_flag;
_extern SYS_VAR_INIT_VAL U8 aot_zero_init_value;

U0 AOTZeroGlobalBuild()
{
  CBlkDev *ram;
  I64 errs;
  Bool init_flag=aot_zero_init_flag;
  U8 init_value=aot_zero_init_value;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=511;
    if (BlkDevAdd(ram,,FALSE,TRUE)!=1) return;
  }
  aot_zero_init_flag=TRUE;
  aot_zero_init_value=0xA5;
  errs=Cmp("::/AOTZeroGlobalProbe.HC",,"B:/AOTZeroGlobal.BIN.Z");
  aot_zero_init_flag=init_flag;
  aot_zero_init_value=init_value;
  "AOT zero globals compile %d\n",errs;
  if (!errs)
    "AOT zero globals load %d\n",!!Load("B:/AOTZeroGlobal.BIN.Z",LDF_SILENT);
}

AOTZeroGlobalBuild;
