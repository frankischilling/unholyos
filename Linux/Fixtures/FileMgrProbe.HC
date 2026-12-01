U0 FileMgrProbe()
{
  CBlkDev *bd;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  DirMk("B:/Pick");
  if (FileWrite("B:/Pick/Choice.HC",";",1))
    "File picker ready\n";
}
FileMgrProbe;
