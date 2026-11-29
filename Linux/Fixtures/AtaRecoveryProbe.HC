U0 AtaRecoveryProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  U8 *buf;
  I64 port,status,deadline,flags,i,res=0;
  if (!dv || dv->fs_type!=FSt_FAT32 || !(bd=dv->bd) || bd->type!=BDT_ATA)
    return;
  if (!(buf=MAlloc(BLK_SIZE)))
    return;
  flags=bd->flags;
  bd->flags&=~BDF_READ_CACHE;
  port=bd->base0;
  // Leave a two-sector read of the MBR pending on the scratch disk.
  OutU8(port+6,0xE0|bd->unit<<4);
  for (i=0;i<4;i++)
    InU8(port+7);
  OutU8(port+2,2);
  OutU8(port+3,0);
  OutU8(port+4,0);
  OutU8(port+5,0);
  OutU8(port+7,0x20);
  deadline=cnts.jiffies+1000;
  do {
    status=InU8(port+7);
    if ((status&0x89)==8)
      break;
  } while (cnts.jiffies<deadline);
  if ((status&0x89)==8) {
    res|=1;
    if (BlkRead(dv,buf,dv->drv_offset+dv->size-1,1)) {
      res|=2;
      for (i=0;i<BLK_SIZE && !buf[i];i++) {}
      if (i==BLK_SIZE)
        res|=4;
    }
  }
  bd->flags=flags;
  Free(buf);
  "ATA recovery probe %X\n",res;
}
AtaRecoveryProbe;
