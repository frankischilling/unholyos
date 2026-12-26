// FatSectorCacheNativeProbe.HC writes 4096 and only restores the old
// sector if the in-memory hint changed with it. TempleOS keeps 18.
U0 FatSectorRestore()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CFAT32Boot br;
  CFAT32FileInfoSect disk,expected;
  I64 bits=0,flags,blk;
  if (!dv || !(bd=dv->bd) || bd->type!=BDT_ATA || dv->fs_type!=FSt_FAT32 ||
      !dv->fis || dv->drv_offset!=2048 || dv->size!=132130 ||
      dv->file_system_info_sect!=2049 || dv->fis->most_recently_alloced!=18)
    goto done;
  ATAReadBlks(bd,&br,dv->drv_offset,1);
  if (br.serial_num!=0x12345678 || MemCmp(br.vol_name,"FATPROBE   ",11))
    goto done;
  blk=dv->file_system_info_sect;
  ATAReadBlks(bd,&disk,blk,1);
  MemCpy(&expected,dv->fis,BLK_SIZE);
  expected.most_recently_alloced=4096;
  if (MemCmp(&disk,&expected,BLK_SIZE)) goto done;
  bits|=1;
  flags=bd->flags;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  if (BlkWrite(dv,dv->fis,blk,1)) bits|=2;
  bd->flags=flags;
  ATAReadBlks(bd,&disk,blk,1);
  if (!MemCmp(&disk,dv->fis,BLK_SIZE)) bits|=4;
done:
  "Restore FSInfo %X DONE\n",bits;
}
FatSectorRestore;
