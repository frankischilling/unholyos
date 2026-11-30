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
        de.size=574;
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
