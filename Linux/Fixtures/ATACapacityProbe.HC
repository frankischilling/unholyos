// Device identification and capacity from Terry A. Davis's Kernel/BlkDev/DskATA.HC.
#assert ATA_NOP==0 && ATA_DEV_RST==8 && ATA_PACKET==0xA0 && ATA_ID_DEV==0xEC
#assert ATA_READ_NATIVE_MAX==0xF8 && ATA_READ_NATIVE_MAX_EXT==0x27
#assert ATA_SET_MAX==0xF9 && ATA_SET_MAX_EXT==0x37
#assert ATA_READ_MULTI==0xC4 && ATA_READ_MULTI_EXT==0x29
#assert ATA_WRITE_MULTI==0xC5 && ATA_WRITE_MULTI_EXT==0x39
#assert ATAS_ERR==1 && ATAS_DRQ==8 && ATAS_DF==0x20 && ATAS_DRDY==0x40 && ATAS_BSY==0x80
#assert ATAR0_DATA==0 && ATAR0_FEAT==1 && ATAR0_NSECT==2 && ATAR0_SECT==3
#assert ATAR0_LCYL==4 && ATAR0_HCYL==5 && ATAR0_SEL==6 && ATAR0_STAT==7
#assert ATAR0_CMD==7 && ATAR1_CTRL==2

Bool ATASymbol(U8 *name,I64 addr)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return e && e->type&HTF_IMM && e->val==addr &&
        !HashFind(name,Fs->hash_table,HTT_FUN);
}

I64 ATADiskCapacity()
{
  I64 (*identify)(CBlkDev *bd,F64 timeout,Bool keep),
      (*maximum)(CBlkDev *bd,F64 timeout);
  Bool (*idle)(CBlkDev *bd,F64 timeout),(*request)(CBlkDev *bd,F64 timeout),
       (*nop)(CBlkDev *bd,F64 timeout);
  CBlkDev bd;
  U16 *old;
  I64 bits=0,last;
  U8 *stk=GetRSP;
  idle=&ATAWaitNotBUSY;
  request=&ATAWaitDRQ;
  nop=&ATANop;
  identify=&ATAGetDevId;
  maximum=&ATAReadNativeMax;
  MemSet(&bd,0,sizeof(CBlkDev));
  bd.base0=0x1F0;
  bd.base1=0x3F4;
  bd.type=BDT_ATA;
  bd.blk_size=BLK_SIZE;
  bd.flags=BDF_LAST_WAS_WRITE;
  if ((*identify)(&bd,tS+1.0,TRUE)==BDT_ATA && bd.dev_id_record &&
        bd.dev_id_record[60]==8192 && !bd.dev_id_record[61] &&
        !(bd.flags&BDF_LAST_WAS_WRITE) && bd.last_time>0) bits|=1;
  old=bd.dev_id_record;
  if ((*identify)(&bd,tS+1.0,FALSE)==BDT_ATA && old==bd.dev_id_record)
    bits|=2;
  if ((*idle)(&bd,tS+0.1) && !(*request)(&bd,0.000001)) bits|=4;
  if ((*nop)(&bd,tS+0.1)) bits|=8;
  last=(*maximum)(&bd,tS+1.0);
  if (last==8191 && bd.max_blk==last && bd.dev_id_record &&
        bd.dev_id_record!=old) bits|=16;
  bd.base1=0;
  last=(*maximum)(&bd,tS+1.0);
  if (last==8191 && bd.max_blk==last) bits|=32;
  bd.base0=0x170;
  bd.base1=0;
  bd.type=BDT_ATAPI;
  bd.flags=0;
  if ((*identify)(&bd,tS+1.0,TRUE)==BDT_ATAPI && !bd.dev_id_record) bits|=64;
  Free(bd.dev_id_record);
  if (stk==GetRSP) bits|=128;
  return bits;
}

I64 ATADiscCapacity()
{
  I64 (*capacity)(CBlkDev *bd,I64 *size);
  Bool (*ready)(CBlkDev *bd,F64 timeout);
  CBlkDev *bd=Let2BlkDev('T');
  I64 bits=0,size=0,last,max=bd->max_blk;
  ready=&ATAPIWaitReady;
  capacity=&ATAPIReadCapacity;
  if ((*ready)(bd,tS+5.0)) bits|=1;
  last=(*capacity)(bd,&size);
  if (last>0 && size==DVD_BLK_SIZE) bits|=2;
  if (last==(*capacity)(bd,NULL) && bd->max_blk==max) bits|=4;
  if (BlkDevLock(bd)) {
    if ((*capacity)(bd,&size)==last && !BlkDevLock(bd)) bits|=8;
    BlkDevUnlock(bd);
  }
  return bits;
}

U0 ATACapacityProbe()
{
  I64 bits=0,disk,disc;
  if (ATASymbol("ATAWaitNotBUSY",&ATAWaitNotBUSY)) bits|=1;
  if (ATASymbol("ATAWaitDRQ",&ATAWaitDRQ)) bits|=2;
  if (ATASymbol("ATANop",&ATANop)) bits|=4;
  if (ATASymbol("ATAGetDevId",&ATAGetDevId)) bits|=8;
  if (ATASymbol("ATAReadNativeMax",&ATAReadNativeMax)) bits|=16;
  if (ATASymbol("ATAPIReadCapacity",&ATAPIReadCapacity)) bits|=32;
  if (ATASymbol("ATAPIWaitReady",&ATAPIWaitReady)) bits|=64;
  disk=ATADiskCapacity;
  disc=ATADiscCapacity;
  "ATA capacity %X %X %X DONE\n",bits,disk,disc;
}

ATACapacityProbe;
