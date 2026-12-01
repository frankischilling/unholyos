U0 DocRunKeyProbe()
{
  CBlkDev *bd;
  U8 *source="\"DR file ran\\n\";\n";
  U8 *project="I64 DRAdamValue=57;\"DR project ran\\n\";\n";
  U8 *doc="\"DR doc only\\n\";\n";

  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  DirMk("B:/DocRun");
  DirMk("B:/DocRun/Project");
  "DR setup %d\n",
      FileWrite("B:/DocRun/Saved.HC",source,StrLen(source)) &&
      FileWrite("B:/DocRun/Project/Entry.HC",doc,StrLen(doc)) &&
      FileWrite("B:/DocRun/Project/Run.HC.Z",project,StrLen(project));
}
DocRunKeyProbe;
