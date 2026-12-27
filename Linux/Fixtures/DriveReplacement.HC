// Mounts use the physical drive array. DrvMap controls a separate lookup.
I64 DriveLinks()
{
  I64 flags=0;
  CDrv *alias=blkdev.let_to_drv['Z'-'A'],*y=&blkdev.drvs['Y'-'A'],*z=&blkdev.drvs['Z'-'A'];
  CBlkDev *first,*second=NULL,*dvd=Let2BlkDev('T');
  if (Let2Drv('Z',FALSE) || Let2Drv('Y',FALSE)) return 0;
  first=ATAMount('Y',BDT_ATAPI,dvd->base0,0,1);
  if (!first) return 0;
  if (DrvMap('Z',y) && Let2Drv('Z')==y && Let2Drv('Y')==y && Drv2Let(y)=='Z')
    flags|=1;
  if (DrvMakeFreeSlot('Z')==z && z->drv_let=='Z' &&
      Let2Drv('Z',FALSE)==y && DrvNextFreeLet('Z')=='Z') flags|=2;
  DrvMap('Z',y);
  second=ATAMount('Z',BDT_ATAPI,dvd->base0,0,0);
  if (second) {
    if (z->bd==second && z->dv_signature==DRV_SIGNATURE_VAL &&
        Let2Drv('Z')==y && Let2Drv('Y')==y) flags|=4;
    BlkDevDel(second);
    if (Let2Drv('Z',FALSE)==y && !z->dv_signature) flags|=8;
  }
  BlkDevDel(first);
  if (!Let2Drv('Z',FALSE) && !Let2Drv('Y',FALSE) &&
      blkdev.let_to_drv['Z'-'A']==y && !y->dv_signature) flags|=16;
  first=ATAMount('Y',BDT_ATAPI,dvd->base0,0,1);
  if (first) {
    if (Let2Drv('Y')==y && Let2Drv('Z',FALSE)==y && Drv2Let(y)=='Y') flags|=32;
    BlkDevDel(first);
  }
  blkdev.let_to_drv['Z'-'A']=alias;
  return flags;
}

I64 DriveReplacement()
{
  I64 flags=0,err=0;
  CBlkDev *first,*second,*pending;
  U8 *buf,*copy;
  if (Let2Drv('A',FALSE) || !Let2Drv('B',FALSE)) return 0;
  first=BlkDevNextFreeSlot('A',BDT_RAM);
  first->max_blk=255;
  if (!BlkDevAdd(first,,FALSE,TRUE)) return 0;
  buf=first->RAM_dsk;
  second=BlkDevNextFreeSlot('A',BDT_RAM);
  second->max_blk=127;
  if (BlkDevAdd(second,,FALSE,TRUE)) {
    copy=second->RAM_dsk;
    if (first!=second && Let2BlkDev('A')==second && buf!=copy) flags|=1;
    if (first->bd_signature==BD_SIGNATURE_VAL && first->RAM_dsk==buf) {
      flags|=2;
      BlkDevDel(first);
      if (!first->bd_signature && Let2BlkDev('A')==second) flags|=4;
    }
    pending=BlkDevNextFreeSlot('A',BDT_RAM);
    pending->max_blk=127;
    try BlkDevAdd(pending,,FALSE,FALSE);
    catch {
      err=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (err=='Drv' && Let2BlkDev('A')==second) flags|=8;
    if (pending->bd_signature==BD_SIGNATURE_VAL) {
      if (!pending->RAM_dsk && pending->max_blk==127) flags|=16;
      BlkDevDel(pending);
    }
    BlkDevDel(second);
    Free(copy);
  } else BlkDevDel(first);
  Free(buf);
  return flags;
}

// Both records refer to one caller-owned volume. Neither owns the buffer.
I64 DriveBuffer(Bool newest_first)
{
  I64 flags=0,size;
  U8 *buf,*data,*name="A:/Remain.BIN";
  CBlkDev *first,*second,*third;
  if (Let2Drv('A',FALSE)) return 0;
  first=BlkDevNextFreeSlot('A',BDT_RAM);
  first->max_blk=255;
  if (!BlkDevAdd(first,,FALSE,TRUE)) return 0;
  buf=first->RAM_dsk;
  if (FileWrite(name,"test",4)) flags|=1;
  second=BlkDevNextFreeSlot('A',BDT_RAM);
  second->max_blk=first->max_blk;
  second->RAM_dsk=buf;
  if (BlkDevAdd(second,,FALSE,TRUE)) {
    if (first->bd_signature==BD_SIGNATURE_VAL &&
        Let2BlkDev('A')==second && second->RAM_dsk==buf) flags|=2;
    if (newest_first) {
      third=BlkDevNextFreeSlot('A',BDT_RAM);
      third->max_blk=first->max_blk;
      third->RAM_dsk=buf;
      if (BlkDevAdd(third,,FALSE,TRUE)) {
        if (Let2BlkDev('A')==third && FileFind(name)) flags|=16;
        BlkDevDel(third);
      }
      BlkDevDel(second);
      if (first->bd_signature==BD_SIGNATURE_VAL &&
          first->RAM_dsk==buf && !Let2Drv('A',FALSE)) flags|=4;
      BlkDevDel(first);
    } else {
      BlkDevDel(first);
      data=FileRead(name,&size);
      if (data && size==4 && !MemCmp(data,"test",4)) flags|=4;
      Free(data);
      BlkDevDel(second);
    }
    if (!first->bd_signature && !second->bd_signature &&
        !Let2Drv('A',FALSE) && MSize(buf)>=256*BLK_SIZE) flags|=8;
  } else BlkDevDel(first);
  Free(buf);
  return flags;
}

U0 DriveReplacementProbe()
{
  Bool was=Silent(TRUE);
  I64 a=DriveLinks,b=DriveReplacement,c=DriveBuffer(FALSE),d=DriveBuffer(TRUE);
  Silent(was);
  "Drive replacement %X %X %X %X DONE\n",a,b,c,d;
}
DriveReplacementProbe;
