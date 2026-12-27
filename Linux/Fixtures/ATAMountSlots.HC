// DskATAId.HC registers the drive before BlkDevInit sends any packets.
I64 ATAMountErrors()
{
  CBlkDev *bd,*failed,*dvd=Let2BlkDev('T');
  CDrv *dv;
  I64 flags=0,error=0;
  if (!ATAMount('t',BDT_ATAPI,0,0,0) && !ATAMount('Z',BDT_RAM,0,0,0) &&
      !ATAMount('Z',BDT_ATAPI,0,0,-1) && !ATAMount('Z',BDT_ATAPI,0,0,2)) flags|=1;
  try ATAMount('A',BDT_ATA,0,0,0);
  catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error=='BlkDev') flags|=2;
  error=0;
  try ATAMount('S',BDT_ATAPI,0,0,0);
  catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error=='BlkDev') flags|=4;

  if (Let2Drv('Z',FALSE)) return flags;
  bd=ATAMount('Z',BDT_ATAPI,dvd->base0,dvd->base1,dvd->unit);
  if (!bd) return flags;
  dv=Let2Drv('Z');
  if (bd==dv->bd && bd->lock_fwding==dvd && !dv->size && dv->fs_type==FSt_ISO9660 &&
      !bd->max_reads && !bd->max_writes && !(bd->flags&BDF_INITIALIZED))
    flags|=8;
  failed=BlkDevNextFreeSlot('Z',BDT_ATAPI);
  error=0;
  try ATAMount('Z',BDT_ATAPI,dvd->base0,0,1);
  catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error=='Drv' && Let2Drv('Z')==dv && dv->bd==bd) flags|=16;
  if (failed->bd_signature==BD_SIGNATURE_VAL) {
    if (failed->first_drv_let=='Z' && failed->base0==dvd->base0 &&
        failed->unit==1 && !failed->lock_fwding) flags|=32;
    BlkDevDel(failed);
  }
  BlkDevDel(bd);
  if (!Let2Drv('Z',FALSE) && DrvNextFreeLet('Z')=='Z') flags|=64;
  bd=ATAMount('Z',BDT_ATAPI,0,0,0);
  if (bd) {
    if (!bd->base0 && !bd->base1 && !bd->unit && Let2BlkDev('Z')==bd) flags|=128;
    BlkDevDel(bd);
  }
  return flags;
}

I64 ATAMountDrives()
{
  I64 flags=0;
  CBlkDev *dvd=Let2BlkDev('T'),*first,*second,*bd;
  CDrv *dv;
  Bool (*base_unit)(CBlkDev *bd);
  CBlkDev probe;
  if (Let2Drv('Y',FALSE) || Let2Drv('Z',FALSE)) return 0;
  first=ATAMount('Y',BDT_ATAPI,0x10170,0x10374,1);
  second=ATAMount('Y',BDT_ATAPI,0x10170,0x10370,0);
  if (first && second) {
    if (first->base0==0x10170 && first->base1==0x10374 &&
        first->unit==1 && Let2BlkDev('Y')==first) flags|=1;
    if (second->first_drv_let=='Y' && Let2BlkDev('Z')==second &&
        second->lock_fwding==first && !first->lock_fwding) flags|=2;
    if (BlkDevLock(second) && !BlkDevLock(first) && first->owning_task==Fs &&
        BlkDevUnlock(first)) flags|=4;
  }
  if (second) BlkDevDel(second);
  if (first) BlkDevDel(first);

  bd=BlkDevNextFreeSlot('Z',BDT_ATAPI);
  bd->base0=dvd->base0;
  bd->unit=dvd->unit;
  bd->drv_offset=29;
  bd->max_reads=7;
  bd->max_writes=9;
  if (BlkDevAdd(bd,,FALSE,FALSE)) {
    dv=Let2Drv('Z');
    if (dv->drv_offset==29 && !dv->size && bd->max_reads==7 && bd->max_writes==9)
      flags|=8;
    BlkDevDel(bd);
  }
  base_unit=&GetBaseUnit;
  MemCpy(&probe,dvd,sizeof(CBlkDev));
  probe.type=BDT_NULL;
  probe.base0=0x1F0;
  probe.base1=0x3F4;
  if (!(*base_unit)(&probe) && probe.base0==dvd->base0 && !probe.base1 &&
      probe.unit==dvd->unit && probe.type==BDT_NULL)
    flags|=16;
  return flags;
}

I64 ATASelectDrives()
{
  CATARep list[6],*hd,*dvd,*res;
  CDrv drive,*saved=blkdev.let_to_drv['Z'-'A'];
  CBlkDev boot;
  I64 i,flags=0,port=blkdev.ins_base0,unit=blkdev.ins_unit;
  U8 letter=blkdev.boot_drv_let;
  MemSet(list,0,sizeof(list));
  for (i=0;i<6;i++) {
    if (i) list[i].next=&list[i-1];
    list[i].num=i+1;
    list[i].type=BDT_ATA;
    if (i>=3) list[i].type=BDT_ATAPI;
    list[i].base0=0x100+i*8;
    list[i].base1=0x300+i*4;
  }
  list[0].unit=list[3].unit=1;
  MemSet(&boot,0,sizeof(CBlkDev));
  MemSet(&drive,0,sizeof(CDrv));
  drive.bd=&boot;
  drive.dv_signature=DRV_SIGNATURE_VAL;
  boot.bd_signature=BD_SIGNATURE_VAL;
  boot.type=BDT_ATA;
  boot.base0=list[0].base0;
  boot.base1=list[0].base1;
  boot.unit=1;
  blkdev.ins_base0=list[3].base0;
  blkdev.ins_unit=1;
  blkdev.let_to_drv['Z'-'A']=&drive;
  blkdev.boot_drv_let='Z';
  res=ATAIDDrvs(&list[5],&hd,&dvd);
  if (res==&list[0] && hd==res && dvd==&list[3] && IsSilent) flags|=1;
  boot.base1++;
  if (!ATAIDDrvs(&list[5],&hd,&dvd) && hd==&list[1] && dvd==&list[3]) flags|=2;
  blkdev.ins_unit=0;
  if (!ATAIDDrvs(&list[5],&hd,&dvd) && hd==&list[1] && dvd==&list[4]) flags|=4;
  boot.type=BDT_ATAPI;
  boot.base0=list[3].base0;
  res=ATAIDDrvs(&list[5],&hd,&dvd);
  if (res==&list[3] && dvd==res && hd==&list[1]) flags|=8;
  drive.dv_signature=0;
  if (!ATAIDDrvs(&list[5],&hd,&dvd) && hd==&list[1] && dvd==&list[4]) flags|=16;
  blkdev.boot_drv_let=letter;
  blkdev.let_to_drv['Z'-'A']=saved;
  blkdev.ins_unit=unit;
  blkdev.ins_base0=port;
  if (!ATAIDDrvs(NULL,&hd,&dvd) && !hd && !dvd) flags|=32;
  return flags;
}

I64 ATADeviceLimit()
{
  CBlkDev *saved=blkdev.blkdevs,*table=CAlloc(BLKDEVS_NUM*sizeof(CBlkDev));
  I64 error=0,i;
  for (i=0;i<BLKDEVS_NUM;i++) table[i].bd_signature=BD_SIGNATURE_VAL;
  blkdev.blkdevs=table;
  try ATAMount('Z',BDT_ATAPI,0x170,0,1);
  catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  blkdev.blkdevs=saved;
  Free(table);
  return error=='BlkDev';
}

U0 ATAMountSlots()
{
  Bool old=Silent(TRUE);
  I64 a=ATAMountErrors,b=ATAMountDrives,c=ATASelectDrives,d=ATADeviceLimit;
  Silent(old);
  "ATA slots %X %X %X %d DONE\n",a,b,c,d;
}

ATAMountSlots;
