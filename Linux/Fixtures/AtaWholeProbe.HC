U0 AtaWholeProbe()
{
  CBlkDev *bd;
  CDrv *dv;
  I64 res=0,flags;
  U8 *buf=CAlloc(BLK_SIZE);
  if (!Let2Drv('C',FALSE)) res|=1;
  bd=BlkDevNextFreeSlot('C',BDT_ATA);
  bd->base0=0x1F0;
  bd->base1=0x3F4;
  bd->unit=0;
  bd->drv_offset=3;
  if (BlkDevAdd(bd,7,TRUE,TRUE)!=1) goto done;
  dv=Let2Drv('C',FALSE);
  if (!dv) goto done;
  if (dv->bd==bd && dv->fs_type==FSt_REDSEA && !dv->prt_num &&
      dv->drv_offset==3 && dv->size==11997 && bd->max_blk==11999)
    res|=2;
  if (BlkRead(dv,buf,3,1) && buf[0]==0x42 && buf[511]==0x81)
    res|=4;
  flags=bd->flags;
  bd->flags&=~(BDF_READ_ONLY|BDF_INITIALIZED);
  if (BlkRead(dv,buf,11999,1)) {
    if (!buf[0]) {
      MemSet(buf,0xA5,BLK_SIZE);
      BlkWrite(dv,buf,11999,1);
      MemSet(buf,0,BLK_SIZE);
    }
    if (BlkRead(dv,buf,11999,1) && buf[0]==0xA5 && buf[511]==0xA5)
      res|=8;
  }
  bd->flags=flags;
done:
  Free(buf);
  "Whole ATA device %02X\n",res;
}
AtaWholeProbe;
