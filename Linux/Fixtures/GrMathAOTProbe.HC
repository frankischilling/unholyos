Bool GrMathAOTProbe()
{
  CBlkDev *bd;
  CHash *entry;
  I64 *(*address)(I64 code);
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
      return FALSE;
  }
  if (BootProbeProject("::/GrMathDefaultProbe.HC",,"B:/GrMathDefaultProbe.BIN.Z") ||
      !Load("B:/GrMathDefaultProbe.BIN.Z",LDF_SILENT))
    return FALSE;
  entry=HashFind("GrMathAOTOffset",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry)
    return FALSE;
  address=HashVal(entry);
  return address(0)==gr_x_offsets && address(1)==gr_y_offsets &&
      address(2)==gr_x_offsets2 && address(3)==gr_y_offsets2 &&
      gr_x_offsets[7]==1 && gr_y_offsets[7]==1 &&
      !gr_x_offsets2[3] && gr_y_offsets2[3]==1;
}

"GrMath module %d DONE\n",GrMathAOTProbe;
