// Check the order of FAT edits in Terry A. Davis's FileSysFAT.HC.
I64 FatAllocOrderCase(CDrv *dv,I64 test)
{
  U32 disk[128],saved[128],want[128];
  U8 info[512];
  I64 error=0,bits=0;
  U0 (*select)(CDrv *drive,I64 cluster,I64 copy);
  select=&DrvFATBlkSet;
  (*select)(dv,90,3);
  MemCpy(saved,dv->cur_fat_blk,512);
  if (saved[90] || saved[91] || saved[92] || saved[126] || saved[127])
    return 0;
  dv->fis->most_recently_alloced=89;
  if (test==1) dv->fis->most_recently_alloced=125;
  MemCpy(info,dv->fis,512);
  if (test!=1) {
    dv->cur_fat_blk[90]=0x0FFFFFFF;
    dv->fat_blk_dirty|=1;
  }
  MemCpy(want,dv->cur_fat_blk,512);
  if (test==1)
    want[126]=127;
  else if (test!=2) {
    if (test==3) want[90]=91;
    want[91]=92;
    want[92]=0x0FFFFFFF;
  }
  try {
    ClusAlloc(dv,90*(test==3),2+(test==1),test==2);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error=='BlkDev' && !dv->owning_task && !dv->bd->owning_task) bits|=1;
  if (dv->fat_blk_dirty&1 && !dv->cur_fat_blk_num &&
      !MemCmp(want,dv->cur_fat_blk,512)) bits|=2;
  if (!MemCmp(info,dv->fis,512)) bits|=4;
  if (BlkRead(dv,disk,dv->fat1,1) && !MemCmp(saved,disk,512) &&
      BlkRead(dv,disk,dv->fat2,1) && !MemCmp(saved,disk,512)) bits|=8;
  MemCpy(dv->cur_fat_blk,saved,512);
  dv->fat_blk_dirty&=~1;
  return bits;
}

I64 FatAllocOrderChain(CDrv *dv)
{
  U32 disk[128],want[512];
  U8 info[512];
  I64 i,j,c,bits=0;
  U0 (*release)(CDrv *drive,I64 cluster);
  release=&FAT32FreeClus;
  MemSet(want,0,sizeof(want));
  for (i=0;i<4;i++)
    if (!BlkRead(dv,disk,dv->fat1+10+i,1) || MemCmp(want,disk,512) ||
        !BlkRead(dv,disk,dv->fat2+10+i,1) || MemCmp(want,disk,512))
      return 0;
  MemCpy(info,dv->fis,512);
  // Leave holes on opposite sides of two FAT sector boundaries.
  dv->fis->most_recently_alloced=1406;
  if (ClusAlloc(dv)!=1407) return 0;
  dv->fis->most_recently_alloced=1536;
  if (ClusAlloc(dv)!=1537) return 0;
  dv->fis->most_recently_alloced=1404;
  c=ClusAlloc(dv,0,258);
  if (c==1405 && dv->fis->most_recently_alloced==1664 &&
      dv->cur_fat_blk_num==13 && !dv->fat_blk_dirty &&
      dv->cur_fat_blk[0]==0x0FFFFFFF) bits|=1;
  if (ClusAlloc(dv,1664,2)==1665 && dv->fis->most_recently_alloced==1666 &&
      BlkRead(dv,disk,dv->file_system_info_sect,1) &&
      !MemCmp(disk,dv->fis,512)) bits|=2;
  for (i=1405;i<1666;i++)
    want[i-1280]=i+1;
  want[1406-1280]=1408;
  want[1536-1280]=1538;
  want[1407-1280]=want[1537-1280]=want[1666-1280]=0x0FFFFFFF;
  for (j=0;j<2;j++) {
    for (i=0;i<4;i++)
      if (!BlkRead(dv,disk,dv->fat1+10+i,1) || MemCmp(want+i*128,disk,512) ||
          !BlkRead(dv,disk,dv->fat2+10+i,1) || MemCmp(want+i*128,disk,512))
        break;
    if (i==4) bits|=4<<j;
    if (!j) {
      (*release)(dv,c);
      (*release)(dv,1407);
      (*release)(dv,1537);
      MemSet(want,0,sizeof(want));
    }
  }
  MemCpy(dv->fis,info,512);
  BlkWrite(dv,info,dv->file_system_info_sect,1);
  return bits;
}

U0 Fat32AllocOrderProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  I64 i,bits=0,flags,hint;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (dv && dv->fs_type==FSt_FAT32 && dv->fis && !(dv->fat_blk_dirty&1)) {
    bd=dv->bd;
    flags=bd->flags;
    hint=dv->fis->most_recently_alloced;
    bd->flags=(flags|BDF_READ_ONLY)&~(BDF_READ_ONLY_OVERRIDE|BDF_READ_CACHE);
    for (i=0;i<4;i++)
      bits|=FatAllocOrderCase(dv,i)<<(i*4);
    dv->fis->most_recently_alloced=hint;
    bd->flags&=~BDF_READ_ONLY;
    bits|=FatAllocOrderChain(dv)<<16;
    bd->flags=flags;
  }
  "FAT allocation order %X DONE\n",bits;
}
Fat32AllocOrderProbe;
