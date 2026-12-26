// Verify the two live templates that Terry A. Davis's BootMHDIns patches.
U0 MHDLive()
{
  CDirEntry de;
  CDrv *dv=Let2Drv('D');
  I64 *q=BMHD2_BLK_ARRAY,bytes=0,checks=0,i;
  U8 *stage=FileRead(BOOT_DIR_BOOTMHD2_BIN_C,&bytes);
  if (stage && bytes==BMHD2_END-BMHD2_START && !MemCmp(stage,BMHD2_START,bytes))
    checks|=1;
  Free(stage);
  if (FileFind(BOOT_DIR_BOOTMHD2_BIN_C,&de,FUF_JUST_FILES)) {
    Free(de.full_name);
    if (*BMHD_BLK_CNT(U16 *)==2 && *BMHD_DAP_BLK(I64 *)==Clus2Blk(dv,de.clus))
      checks|=2;
  }
  if (FileFind(BOOT_DIR_OLDMBR_BIN_C,&de,FUF_JUST_FILES)) {
    Free(de.full_name);
    if (q[0]==Clus2Blk(dv,de.clus) && q[1]==dv->drv_offset) checks|=4;
  }
  for (i=2;i<8 && !q[i];i++) {}
  if (i==8 && !StrCmp(BMHD2_BOOT_MSG,"\n\r\n\rTempleOS Boot Loader\n\r\n\r"
      "0. Old Boot Record\n\r1. Drive D\n\r\n\rSelection:")) checks|=8;
  "MHD live %X DONE\n",checks;
}

U0 MHDStep(I64 step)
{
  CDirEntry de;
  switch (step) {
    case 0:
      BootMHDOldWrite('D','D');
      break;
    case 1:
      Del("/0000Boot/OldMBR.BIN.C",FALSE,FALSE,FALSE);
      Del("/0000Boot/BootMHD2.BIN.C",FALSE,FALSE,FALSE);
      BootMHDOldRead('D','D');
      break;
    case 2:
      BootMHDZero('D');
      break;
    case 3:
      BootMHDOldWrite('D','D');
      break;
    case 4:
      Del("/0000Boot/OldMBR.BIN.C",FALSE,FALSE,FALSE);
      "MHD INSTALL=%d DONE\n",BootMHDIns('D');
      break;
    case 5:
      if (FileFind("/0000Boot/BootMHD2.BIN.C",&de,FUF_JUST_FILES)) {
        Free(de.full_name);
        // The previous native stage occupied 525 bytes in two blocks.
        de.size=525;
        DirNew(Let2Drv('D'),"/0000Boot",&de,FALSE);
      }
      if (FileFind("/0000Boot/BootMHD2.BIN.C",&de,FUF_JUST_FILES)) {
        Free(de.full_name);
        "MHD OLD SIZE %d\n",de.size;
      }
      "MHD REINSTALL=%d DONE\n",BootMHDIns('D',"td");
      if (FileFind("/0000Boot/BootMHD2.BIN.C",&de,FUF_JUST_FILES)) {
        Free(de.full_name);
        "MHD NEW SIZE %d\n",de.size;
        MHDLive;
      }
      break;
  }
  "MHD STEP %d DONE\n",step;
}

U0 mhd0() { MHDStep(0); }
U0 mhd1() { MHDStep(1); }
U0 mhd2() { MHDStep(2); }
U0 mhd3() { MHDStep(3); }
U0 mhd4() { MHDStep(4); }
U0 mhd5() { MHDStep(5); }
