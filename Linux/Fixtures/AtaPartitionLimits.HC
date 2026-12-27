// DskAddDev.HC counts every nonempty entry, including both links in
// TestATAPartitions' three-volume image. These mounts only read the disk.
Bool AtaLimitDrive(CDrv *dv,CBlkDev *bd,I64 part,I64 offset,I64 size)
{
  return dv && dv->bd==bd && dv->fs_type==FSt_FAT32 &&
         dv->prt_num==part && dv->drv_offset==offset && dv->size==size;
}

Bool AtaLimitLink(U8 letter,CBlkDev *bd,I64 offset,I64 size)
{
  CDrv *dv=&blkdev.drvs[letter-'A'];
  return dv->bd==bd && !dv->dv_signature && !Let2Drv(letter,FALSE) &&
         dv->drv_let==letter && dv->drv_offset==offset && dv->size==size &&
         !dv->prt_num && !dv->fs_type && DrvNextFreeLet(letter)==letter;
}

Bool AtaLimit(I64 num,I64 count)
{
  CBlkDev *bd;
  CDrv *last;
  U8 *fat;
  Bool okay;
  if (Let2Drv('F',FALSE) || Let2Drv('G',FALSE) || Let2Drv('H',FALSE))
    return FALSE;
  bd=BlkDevNextFreeSlot('F',BDT_ATA);
  bd->base0=0x1F0;
  bd->base1=0x3F4;
  bd->flags|=BDF_READ_ONLY;
  okay=BlkDevAdd(bd,num,FALSE,FALSE)==count &&
       AtaLimitDrive(Let2Drv('F',FALSE),bd,0,2048,132130);
  if (count>=2)
    okay&=AtaLimitDrive(Let2Drv('G',FALSE),bd,2,134241,132130);
  else if (num==1)
    okay&=AtaLimitLink('G',bd,134178,132193);
  else if (Let2Drv('G',FALSE)) okay=FALSE;
  last=Let2Drv('H',FALSE);
  if (count==3)
    okay&=AtaLimitDrive(last,bd,4,266434,16002);
  else if (num==3)
    okay&=AtaLimitLink('H',bd,266371,16065);
  else if (last) okay=FALSE;
  if (okay && num==4) {
    fat=last->cur_fat_blk;
    if (BlkDevAdd(bd,1,FALSE,TRUE)!=1 ||
        !AtaLimitDrive(Let2Drv('F',FALSE),bd,0,2048,132130) ||
        !AtaLimitLink('G',bd,134178,132193) || Let2Drv('H',FALSE)!=last ||
        !AtaLimitDrive(last,bd,4,266434,16002) || last->cur_fat_blk!=fat)
      okay=FALSE;
  }
  if (bd->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(bd);
  return okay && !blkdev.drvs['F'-'A'].bd && !blkdev.drvs['G'-'A'].bd &&
         !blkdev.drvs['H'-'A'].bd;
}

U0 AtaPartitionLimits()
{
  I64 bits=0;
  CDrv *last=Let2Drv('E',FALSE);
  // The separate cyclic image deliberately leaves its last volume raw.
  if (last && last->fs_type!=FSt_FAT32) return;
  if (AtaLimit(0,1)) bits|=1;
  if (AtaLimit(1,1)) bits|=2;
  if (AtaLimit(2,2)) bits|=4;
  if (AtaLimit(3,2)) bits|=8;
  if (AtaLimit(4,3)) bits|=16;
  if (AtaLimit(5,3)) bits|=32;
  if (AtaLimit(I64_MAX,3)) bits|=64;
  if (AtaLimit(I64_MIN,3)) bits|=128;
  "ATA limits %X DONE\n",bits;
}
AtaPartitionLimits;
