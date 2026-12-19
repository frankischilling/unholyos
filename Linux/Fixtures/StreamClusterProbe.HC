// Exercise Terry A. Davis's FSetClus and FClose in Kernel/BlkDev/DskCFile.HC.
U0 StreamClusterProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  CFile *f;
  I64 (*set_clus)(CFile *f,I64 c,I64 blk,Bool read);
  I64 c,n,flags,error=0,bits=0;
  U8 *buf=MAlloc(3*BLK_SIZE),*out;
  set_clus=&FSetClus;
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    dv=Let2Drv('B');
  }
  bd=dv->bd;
  flags=bd->flags;
  MemSet(buf,0x11,BLK_SIZE);
  MemSet(buf+BLK_SIZE,0x22,BLK_SIZE);
  MemSet(buf+2*BLK_SIZE,0x33,BLK_SIZE);
  c=FileWrite("B:/SetClus.BIN",buf,3*BLK_SIZE);
  f=FOpen("B:/SetClus.BIN","w+");
  if (!f) goto done;
  if ((*set_clus)(f,c,0,TRUE)==c+1 && f->clus==c &&
        !f->file_clus_num && !MemCmp(f->clus_buf,buf,BLK_SIZE)) bits|=1;
  f->clus_buf[0]=0x78;
  f->flags|=FF_BUF_DIRTY;
  if ((*set_clus)(f,c,1,TRUE)==c && !f->file_clus_num &&
        f->clus_buf[0]==0x78 && f->flags&FF_BUF_DIRTY) bits|=2;
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  try {
    (*set_clus)(f,c+1,1,TRUE);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
  if (error=='BlkDev' && f->clus==c && !f->file_clus_num &&
        f->flags&FF_BUF_DIRTY && !dv->owning_task && !bd->owning_task) bits|=4;
  if ((*set_clus)(f,c+1,1,TRUE)==c+2 && !(f->flags&FF_BUF_DIRTY) &&
        f->file_clus_num==1 && bd->RAM_dsk[c*BLK_SIZE]==0x78 &&
        !MemCmp(f->clus_buf,buf+BLK_SIZE,BLK_SIZE)) bits|=8;
  if ((*set_clus)(f,c+2,2,FALSE)==c+2 && f->file_clus_num==2 &&
        !MemCmp(f->clus_buf,buf+BLK_SIZE,BLK_SIZE)) bits|=16;
  if ((*set_clus)(f,c+3,3,TRUE)==c+3 && f->file_clus_num==3 &&
        !MemCmp(f->clus_buf,buf+BLK_SIZE,BLK_SIZE)) bits|=32;
  if ((*set_clus)(f,c+2,2,TRUE)==c+3 && !f->fblk_num &&
        !MemCmp(f->clus_buf,buf+2*BLK_SIZE,BLK_SIZE)) bits|=64;
  f->clus_buf[BLK_SIZE-1]=0x45;
  f->flags|=FF_BUF_DIRTY;
  FClose(f);
  buf[0]=0x78;
  buf[3*BLK_SIZE-1]=0x45;
  out=FileRead("B:/SetClus.BIN",&n);
  if (out && n==3*BLK_SIZE && !MemCmp(buf,out,n)) bits|=128;
  Free(out);
done:
  Del("B:/SetClus.BIN",,,FALSE);
  Free(buf);
  "Stream cluster %X DONE\n",bits;
}
StreamClusterProbe;
