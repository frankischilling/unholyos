// Terry A. Davis's Kernel/BlkDev/DskCDDVD.HC::ISOInit.
// Kernel/KExts.HC supplies this declaration during the kernel build.
extern Bool ISOInit(CDrv *dv,I64 blk);

// Give the copied RAM device its own sectors and no shared read cache.
U0 ISOInitProbe()
{
  CDrv *dv=Let2Drv('B',FALSE),scan;
  CBlkDev bd;
  CISOPriDesc *iso;
  U8 *stk=GetRSP;
  Bool (*init)(CDrv *,I64);
  I64 bits=0;
  init=&ISOInit;
  if (!dv || dv->bd->type!=BDT_RAM) goto done;
  MemCpy(&scan,dv,sizeof(CDrv));
  MemCpy(&bd,dv->bd,sizeof(CBlkDev));
  scan.bd=&bd;
  bd.flags=BDF_INITIALIZED;
  bd.max_blk=511;
  bd.blk_size=DVD_BLK_SIZE;
  bd.RAM_dsk=CAlloc(512*BLK_SIZE);
  iso=bd.RAM_dsk+7*DVD_BLK_SIZE;
  MemCpy(iso->id,"CD001",5);
  iso->type=ISOT_PRI_VOL_DESC;
  iso=bd.RAM_dsk+8*DVD_BLK_SIZE;
  MemCpy(iso->id,"CD001",5);
  iso->type=ISOT_SUPPLEMENTARY_DESC;
  iso->vol_space_size.little=120;
  iso->root_dir_record.loc.little=25;
  if (!DrvLock(&scan)) goto release;
  if (ISOInit(&scan,29) && scan.fs_type==FSt_ISO9660 &&
      scan.size==480 && scan.spc==4 && scan.root_clus==25 &&
      !scan.data_area) bits|=1;
  if (scan.owning_task==Fs && GetRSP==stk) bits|=2;
  DrvUnlock(&scan);
  iso->type=ISOT_TERMINATOR;
  try {
    (*init)(&scan,29);
  } catch {
    if (Fs->except_ch=='Drv' && scan.size==36 && !scan.root_clus &&
        !scan.data_area && !scan.drv_offset && !bd.drv_offset &&
        scan.spc==4 && scan.fs_type==FSt_ISO9660) bits|=4;
    Fs->catch_except=TRUE;
  }
  if (!scan.owning_task && !bd.owning_task && GetRSP==stk) bits|=8;
  iso->type=ISOT_SUPPLEMENTARY_DESC;
  StrCpy(iso->publisher_id,"TempleOS RedSea");
  iso=bd.RAM_dsk+7*DVD_BLK_SIZE;
  iso->type=ISOT_BOOT_RECORD;
  try {
    (*init)(&scan,29);
  } catch {
    if (Fs->except_ch=='Drv' && scan.size==392 && bd.max_blk==479 &&
        scan.fs_type==FSt_ISO9660 && scan.spc==4 &&
        !scan.drv_offset && !bd.drv_offset) bits|=16;
    Fs->catch_except=TRUE;
  }
  if (!scan.owning_task && !bd.owning_task && GetRSP==stk) bits|=32;
release:
  Free(bd.RAM_dsk);
done:
  "ISO init %X DONE\n",bits;
}

ISOInitProbe;
