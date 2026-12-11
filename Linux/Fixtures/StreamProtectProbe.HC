I64 StreamProtectedWrite(CFile *f,U8 *buf,I64 blk)
{
  I64 error=0;
  try {
    FBlkWrite(f,buf,blk);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 StreamProtectProbe()
{
  CFile *f;
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 bits=0,flags;
  U8 *buf=MAlloc(2*BLK_SIZE),*out=MAlloc(2*BLK_SIZE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    dv=Let2Drv('B');
  }
  bd=dv->bd;
  flags=bd->flags;
  f=FOpen("B:/StreamProtect.BIN","w",2);
  if (!f) goto done;
  MemSet(buf,0x39,2*BLK_SIZE);
  if (FBlkWrite(f,buf,0,2)) bits|=1;
  FClose(f);
  f=FOpen("B:/StreamProtect.BIN","w+");
  if (!f) goto done;
  MemSet(buf,0x7A,BLK_SIZE);
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  if (StreamProtectedWrite(f,buf,1)=='BlkDev' && !f->fblk_num &&
      !dv->owning_task && !bd->owning_task)
    bits|=2;
  if (DrvLock(dv)) {
    if (StreamProtectedWrite(f,buf,1)=='BlkDev' && !f->fblk_num &&
        dv->owning_task==Fs && bd->owning_task==Fs)
      bits|=4;
    DrvUnlock(dv);
  }
  if (!FBlkWrite(f,buf,2) && FBlkWrite(f,buf,0,0) && !f->fblk_num &&
      FBlkRead(f,out,0,2) && out[0]==0x39 && out[2*BLK_SIZE-1]==0x39)
    bits|=8;
  bd->flags|=BDF_READ_ONLY_OVERRIDE;
  if (FBlkWrite(f,buf,1) && f->fblk_num==2 && FBlkRead(f,out,0,2) &&
      out[0]==0x39 && !MemCmp(out+BLK_SIZE,buf,BLK_SIZE))
    bits|=16;
  bd->flags=flags;
  FClose(f);
  f=FOpen("B:/StreamProtect.BIN","r");
  if (f) {
    if (FBlkRead(f,out,0,2) && out[0]==0x39 &&
        !MemCmp(out+BLK_SIZE,buf,BLK_SIZE)) bits|=32;
    FClose(f);
  }
  Del("B:/StreamProtect.BIN",,,FALSE);
done:
  Free(out);
  Free(buf);
  "Stream protection %02X DONE\n",bits;
}
StreamProtectProbe;
