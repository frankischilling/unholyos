// Raw IDE calls in Terry A. Davis's Kernel/BlkDev/DskATA.HC.
// The primary master is the test runner's private 4 MiB disk.
#assert SYS_TIMER_FREQ==1201471 && SYS_TIMER0_PERIOD==1192
#assert HPET_GCAP_ID==0xFED00000 && HPET_GEN_CONF==0xFED00010
#assert HPET_MAIN_CNT==0xFED000F0

Bool ATACmdSymbol(U8 *name,I64 addr)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return e && e->type&HTF_IMM && e->val==addr &&
        !HashFind(name,Fs->hash_table,HTT_FUN);
}

I64 ATACmdExports()
{
  I64 bits=0;
  if (ATACmdSymbol("ATABlkSel",&ATABlkSel)) bits|=1;
  if (ATACmdSymbol("ATACmd",&ATACmd)) bits|=2;
  if (ATACmdSymbol("ATAGetRes",&ATAGetRes)) bits|=4;
  if (ATACmdSymbol("ATAPIWritePktWord",&ATAPIWritePktWord)) bits|=8;
  if (ATACmdSymbol("ATAPISetMaxSpeed",&ATAPISetMaxSpeed)) bits|=16;
  if (ATACmdSymbol("ATAPISeek",&ATAPISeek)) bits|=32;
  if (ATACmdSymbol("ATAInit",&ATAInit)) bits|=64;
  if (ATACmdSymbol("ATAPISync",&ATAPISync)) bits|=128;
  if (ATACmdSymbol("ATAPIClose",&ATAPIClose)) bits|=256;
  if (ATACmdSymbol("ATAPIReadBlks2",&ATAPIReadBlks2)) bits|=512;
  if (ATACmdSymbol("ATAPIReadBlks",&ATAPIReadBlks)) bits|=1024;
  if (ATACmdSymbol("ATARBlks",&ATARBlks)) bits|=2048;
  return bits;
}

I64 ATACmdDisk()
{
  U0 (*sel)(CBlkDev *,I64,I64),(*cmd)(CBlkDev *,U8);
  Bool (*init)(CBlkDev *),(*res)(CBlkDev *,F64,U8 *,I64,I64,Bool),
       (*idle)(CBlkDev *,F64);
  CBlkDev bd;
  U16 id[258];
  I64 (*identify)(CBlkDev *,F64,Bool);
  I64 bits=0;
  U8 *stk=GetRSP;
  sel=&ATABlkSel;
  cmd=&ATACmd;
  init=&ATAInit;
  res=&ATAGetRes;
  idle=&ATAWaitNotBUSY;
  MemSet(&bd,0,sizeof(CBlkDev));
  bd.bd_signature=BD_SIGNATURE_VAL;
  bd.base0=0x1F0;
  bd.base1=0x3F4;
  bd.type=BDT_ATA;
  bd.blk_size=BLK_SIZE;
  identify=&ATAGetDevId;
  if ((*identify)(&bd,tS+1.0,TRUE)!=BDT_ATA || !bd.dev_id_record ||
        bd.dev_id_record[60](U32)!=8192) {
    Free(bd.dev_id_record);
    return 0;
  }
  if ((*init)(&bd) && bd.max_blk==8191 && bd.dev_id_record &&
        !bd.owning_task) bits|=1;
  if (BlkDevLock(&bd)) {
    if ((*init)(&bd) && !BlkDevLock(&bd)) bits|=2;
    BlkDevUnlock(&bd);
  }
  bd.flags=BDF_LAST_WAS_WRITE;
  (*sel)(&bd,0x1234567,3);
  if (InU8(0x1F2)==3 && InU8(0x1F3)==0x67 && InU8(0x1F4)==0x45 &&
        InU8(0x1F5)==0x23 && InU8(0x1F6)==0xE1) bits|=4;
  (*sel)(&bd,0,0);
  bd.last_time=0;
  (*cmd)(&bd,ATA_NOP);
  if ((*idle)(&bd,tS+1.0) && bd.last_time>0) bits|=8;
  (*cmd)(&bd,ATA_ID_DEV);
  MemSet(id,0x55,sizeof(id));
  if ((*res)(&bd,tS+1.0,id,514,512,TRUE) && id[60]==8192 && !id[256] &&
        id[257]==0x5555 && !(bd.flags&BDF_LAST_WAS_WRITE)) bits|=16;
  (*cmd)(&bd,ATA_ID_DEV);
  id[63]=0x5555;
  if ((*res)(&bd,tS+1.0,id,126,512,FALSE) && id[60]==8192 &&
        id[63]==0x5555) bits|=32;
  id[0]=0x5555;
  if (!(*res)(&bd,0.000001,id,2,2,FALSE) && !id[0]) bits|=64;
  Free(bd.dev_id_record);
  if (GetRSP==stk) bits|=128;
  return bits;
}

I64 ATACmdDisc()
{
  CBlkDev *bd=Let2BlkDev('T');
  U0 (*cmd)(CBlkDev *,U8),(*close)(CBlkDev *,I64,I64);
  Bool (*pkt)(CBlkDev *,F64,...),(*res)(CBlkDev *,F64,U8 *,I64,I64,Bool),
       (*speed)(CBlkDev *),(*seek)(CBlkDev *,I64),(*sync)(CBlkDev *);
  U32 buf[2];
  U8 *stk=GetRSP;
  I64 bits=0;
  cmd=&ATACmd;
  close=&ATAPIClose;
  pkt=&ATAPIWritePktWord;
  res=&ATAGetRes;
  speed=&ATAPISetMaxSpeed;
  seek=&ATAPISeek;
  sync=&ATAPISync;
  BlkDevLock(bd);
  if ((*pkt)(bd,0.0)) bits|=1;
  OutU8(bd->base0+ATAR0_SEL,0xE0|bd->unit<<4);
  OutU8(bd->base0+ATAR0_LCYL,8);
  OutU8(bd->base0+ATAR0_HCYL,0);
  (*cmd)(bd,ATA_PACKET);
  if ((*pkt)(bd,tS+2.0,0x2500,0,0,0,0,0)) bits|=2;
  if ((*res)(bd,tS+2.0,buf,8,0,TRUE) && buf[0] &&
        EndianU32(buf[1])==DVD_BLK_SIZE) bits|=4;
  if ((*speed)(bd)) bits|=8;
  if ((*seek)(bd,16)) bits|=16;
  if ((*sync)(bd)) bits|=32;
  bd->last_time=0;
  (*close)(bd,0x200,0);
  if (bd->last_time>0 && !BlkDevLock(bd)) bits|=64;
  BlkDevUnlock(bd);
  if (GetRSP==stk) bits|=128;
  return bits;
}

I64 ATACmdReads()
{
  CDrv *dv=Let2Drv('T');
  CBlkDev *bd=dv->bd;
  Bool (*native)(CBlkDev *,F64,U8 *,I64,I64,Bool),
       (*read)(CDrv *,U8 *,I64,I64);
  U0 (*window)(CBlkDev *,U8 *,I64,I64);
  I64 bits=0,n,old=bd->max_reads;
  U8 *stk=GetRSP,*buf=MAlloc(2*DVD_BLK_SIZE),*cmp=MAlloc(2*DVD_BLK_SIZE);
  native=&ATAPIReadBlks2;
  window=&ATAPIReadBlks;
  read=&ATARBlks;
  if (!(*native)(bd,0.0,NULL,16,0,TRUE) &&
        !(*native)(bd,0.0,NULL,16,-1,FALSE)) bits|=1;
  n=blkdev.read_cnt;
  if ((*native)(bd,tS+5.0,buf,16,2,FALSE) && !MemCmp(buf+1,"CD001",5) &&
        blkdev.read_cnt>=n+8) bits|=2;
  if (BlkDevLock(bd)) {
    if ((*native)(bd,tS+5.0,cmp,16,1,TRUE) && !BlkDevLock(bd) &&
          !MemCmp(cmp,buf,DVD_BLK_SIZE)) bits|=4;
    // Keep the original read-ahead allocation aligned to a DVD sector.
    bd->max_reads=DVD_BLK_SIZE/BLK_SIZE;
    MemSet(cmp,0,2*DVD_BLK_SIZE);
    (*window)(bd,cmp,65,3);
    if (!MemCmp(cmp,buf+BLK_SIZE,3*BLK_SIZE)) bits|=8;
    if ((*read)(dv,cmp,64,8) && !MemCmp(cmp,buf,2*DVD_BLK_SIZE)) bits|=16;
    if ((*read)(dv,NULL,64,0) && (*read)(dv,NULL,64,-1)) bits|=32;
    bd->max_reads=old;
    BlkDevUnlock(bd);
  }
  Free(cmp);
  Free(buf);
  if (GetRSP==stk) bits|=64;
  return bits;
}

U0 ATACommandProbe()
{
  I64 syms=ATACmdExports,disk=ATACmdDisk,reads=ATACmdReads,disc=ATACmdDisc;
  "ATA command %X %X %X %X DONE\n",syms,disk,disc,reads;
}

ATACommandProbe;
