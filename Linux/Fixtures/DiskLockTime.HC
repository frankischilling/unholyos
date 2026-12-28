// Time only repeated lock requests and unlocks by a non-owner.
// Changing ownership can yield. Keep it outside the timed batches.
Bool DiskLockTime()
{
  CBlkDev primary,other,image;
  CDrv dv;
  I64 mode,i,j,t,bad=0;
  MemSet(&primary,0,sizeof(CBlkDev));
  primary.bd_signature=BD_SIGNATURE_VAL;
  primary.type=BDT_ATA;
  primary.base0=0x1F0;
  MemCpy(&other,&primary,sizeof(CBlkDev));
  other.unit=1;
  other.lock_fwding=&primary;
  MemCpy(&image,&other,sizeof(CBlkDev));
  image.type=BDT_ISO_FILE_READ;
  image.lock_fwding=&other;
  MemSet(&dv,0,sizeof(CDrv));
  dv.dv_signature=DRV_SIGNATURE_VAL;
  for (mode=0;mode<5;mode++) {
    if (mode==1) dv.bd=&primary;
    else dv.bd=&image;
    if (mode!=4 && !DrvLock(&dv)) return FALSE;
    for (i=-1;i<9;i++) {
      t=GetTSC;
      switch (mode) {
        case 0:
          for (j=0;j<16384;j++) if (BlkDevLock(&primary)) bad++;
          break;
        case 1:
        case 3:
          for (j=0;j<16384;j++) if (DrvLock(&dv)) bad++;
          break;
        case 2:
          for (j=0;j<16384;j++) if (BlkDevLock(&image)) bad++;
          break;
        case 4:
          for (j=0;j<16384;j++) if (DrvUnlock(&dv) || BlkDevUnlock(&image)) bad++;
          break;
      }
      t=GetTSC-t;
      if (i>=0) "Lock clocks %d %d %d\n",mode,i,t;
    }
    if (mode!=4 && (primary.owning_task!=Fs || dv.owning_task!=Fs || !DrvUnlock(&dv)))
      return FALSE;
    if (dv.owning_task || primary.owning_task || other.owning_task || image.owning_task)
      return FALSE;
  }
  return !bad;
}

"Lock timing %d DONE\n",DiskLockTime;
