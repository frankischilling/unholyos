// The host supplies two blank test disks with guards at the last LBA.
I64 ata_phase,ata_seen;

U0 AtaWatch(CBlkDev *bd)
{
  while (bd->lock_fwding) bd=bd->lock_fwding;
  ata_phase=1;
  while (ata_phase) {
    if (!bd->owning_task && !Bt(&bd->locked_flags,BDlf_LOCKED))
      ata_seen|=ata_phase;
    Yield;
  }
}

I64 AtaRelease(CBlkDev *bd,U8 *buf)
{
  I64 i,bits=0;
  CTask *watch;
  ata_phase=ata_seen=0;
  watch=Spawn(&AtaWatch,bd,"ATA release",Gs->num,Fs);
  if (!watch) return 0;
  for (i=0;i<500 && !ata_phase;i++) Sleep(1);
  if (!ata_phase) {
    Kill(watch);
    DeathWait(&watch);
    return 0;
  }
  PUSHFD
  CLI
  ata_phase=2;
  ATAReadBlks(bd,buf,300,1);
  if (ata_seen&2) bits|=1;
  ata_phase=4;
  ATAWriteBlks(bd,buf,300,1);
  if (ata_seen&4) bits|=2;
  if (BlkDevLock(bd)) {
    ata_phase=8;
    ATAReadBlks(bd,buf,300,1);
    ATAWriteBlks(bd,buf,300,1);
    if (!(ata_seen&8) && !BlkDevLock(bd)) bits|=4;
    ata_phase=16;
    if (BlkDevUnlock(bd) && ata_seen&16) bits|=8;
  }
  ata_phase=0;
  POPFD
  DeathWait(&watch);
  return bits;
}

U0 AtaUnits()
{
  CBlkDev *bd[2],*cur;
  U8 *buf=MAlloc(BLK_SIZE),*want=MAlloc(BLK_SIZE);
  I64 i,unit,blk,n=0,bits=0,writes;

  if (Let2Drv('C',FALSE) || Let2Drv('D',FALSE)) goto done;
  for (unit=0;unit<2;unit++) {
    cur=bd[unit]=BlkDevNextFreeSlot('C'+unit,BDT_ATA);
    cur->base0=0x1F0;
    cur->base1=0x3F4;
    cur->unit=unit;
    if (BlkDevAdd(cur,7,TRUE,TRUE)!=1) goto done;
    n++;
    if (unit && cur->max_blk!=8191 ||
        !unit && cur->max_blk!=16383 && cur->max_blk!=0x1000000FF) goto done;
    ATAReadBlks(cur,buf,cur->max_blk,1);
    if (buf[0]!=0x69+unit || buf[511]!=0x96-unit) goto done;
    cur->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
    bits|=1<<unit;
  }
  writes=blkdev.write_cnt;
  // Write twice on one unit before switching. Read back one at a time.
  for (i=0;i<8;i++) {
    unit=(i>>1)&1;
    blk=300+(i>>2)*2+(i&1);
    MemSet(buf,0x31+blk-300+unit*16,BLK_SIZE);
    if (i&1)
      ATAWriteBlks(bd[unit],buf,blk,1);
    else if (!BlkWrite(Let2Drv('C'+unit),buf,blk,1)) goto done;
    if (((InU8(0x1F0+ATAR0_SEL)>>4)&1)!=unit) goto done;
  }
  if (blkdev.write_cnt==writes+4) bits|=4;
  for (i=0;i<8;i++) {
    unit=i&1;
    ATAReadBlks(bd[unit],buf,300+(i>>1),1);
    MemSet(want,0x31+(i>>1)+unit*16,BLK_SIZE);
    if (MemCmp(buf,want,BLK_SIZE)) goto done;
  }
  bits|=8;
  "ATA release %X DONE\n",AtaRelease(bd[1],buf);
done:
  while (n) BlkDevDel(bd[--n]);
  if (!Let2Drv('C',FALSE) && !Let2Drv('D',FALSE)) bits|=16;
  Free(want);
  Free(buf);
  "ATA units %X DONE\n",bits;
}

AtaUnits;
