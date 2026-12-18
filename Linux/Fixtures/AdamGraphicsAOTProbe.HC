Bool AdamGraphicsAOT()
{
  CBlkDev *bd;
  CHash *entry;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return FALSE;
  }
  return !BootProbeProject("::/AdamGraphicsStartupProbe.HC",,"B:/AdamGraphicsStartupProbe.BIN.Z") &&
      Load("B:/AdamGraphicsStartupProbe.BIN.Z",LDF_SILENT) &&
      (entry=HashFind("AdamGraphicsTextBase",Fs->hash_table,HTT_EXPORT_SYS_SYM)) &&
      Call(HashVal(entry))==gr.text_base;
}

"Adam graphics module %d DONE\n",AdamGraphicsAOT;
