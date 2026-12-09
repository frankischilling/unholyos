U0 hdfmt()
{
  Fmt('D',TRUE,FALSE,FSt_REDSEA);
  "PBR FORMAT %d DONE\n",Let2Drv('D')->fs_type;
}

U0 hdbad()
{
  Bool missing=BootHDInsRecord('D');
  U8 *bad=CAlloc(BLK_SIZE);
  Bool staged=FileWrite("/Kernel.BIN.C",bad,BLK_SIZE)!=0;
  Free(bad);
  Bool invalid=BootHDInsRecord;
  Del("/Kernel.BIN.C",FALSE,FALSE,FALSE);
  "PBR INVALID %d %d %d DONE\n",missing,staged,invalid;
}

U0 hdins()
{
  "PBR INSTALL %d DONE\n",BootHDInsRecord('D');
}

U0 hdbuildfail()
{
  BootHDIns('D');
  "PBR BUILD ABORT DONE\n";
}

U0 hdcopy()
{
  Bool ok=CopyTree("T:/Adam","D:/Adam") &&
      CopyTree("T:/Compiler","D:/Compiler") &&
      CopyTree("T:/Doc","D:/Doc") &&
      CopySingle("T:/HDBootProbe.HC","D:/HDBootProbe.HC") &&
      CopySingle("T:/Kernel.BIN.C","D:/Kernel.BIN.C") && DirMk("D:/Home");
  "PBR COPY %d DONE\n",ok;
}

U0 hdmbr()
{
  "PBR MASTER %d DONE\n",BootMHDIns('D',"D");
}

U0 hdram()
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  bd->max_blk=2047;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1) {
    "PBR RAM mount failed\n";
    return;
  }
  CDrv *dv=Let2Drv('B');
  U8 *old=MAlloc(BLK_SIZE),*br=MAlloc(BLK_SIZE);
  Bool ok=CopySingle("T:/Kernel.BIN.C","B:/Kernel.BIN.C") &&
      BlkRead(dv,old,dv->drv_offset,1) && BootHDInsRecord('B') &&
      BlkRead(dv,br,dv->drv_offset,1) && br[0]==0xEB && br[1]==0x58 &&
      br[2]==0x90 && !MemCmp(br+3,old+3,87) &&
      !MemCmp(br+510,old+510,2) && MemCmp(br+90,old+90,420);
  Free(old);
  Free(br);
  "PBR RAM %d DONE\n",ok;
}
