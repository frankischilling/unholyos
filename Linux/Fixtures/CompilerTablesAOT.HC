U0 CompilerTablesAOT()
{
  U8 *bin="B:/CompilerTables.BIN.Z";
  CBlkDev *bd;
  I64 errs;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  errs=Cmp("::/CompilerTablesProbe.HC",,bin);
  "Tables compile %d\n",errs;
  if (!errs)
    "Tables load %d\n",!!Load(bin,LDF_SILENT);
}

CompilerTablesAOT;
