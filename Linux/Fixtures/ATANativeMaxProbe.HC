// Terry A. Davis's Kernel/BlkDev/DskATA.HC reads both banks of the LBA registers.
U0 ATANativeMaxProbe()
{
  I64 (*maximum)(CBlkDev *bd,F64 timeout);
  CBlkDev bd;
  I64 last,sectors=0;
  maximum=&ATAReadNativeMax;
  MemSet(&bd,0,sizeof(CBlkDev));
  bd.base0=0x1F0;
  bd.base1=0x3F4;
  bd.type=BDT_ATA;
  bd.blk_size=BLK_SIZE;
  bd.flags=BDF_EXT_SIZE;
  last=(*maximum)(&bd,tS+1.0);
  if (bd.dev_id_record && bd.max_blk==last)
    sectors=bd.dev_id_record[100](U64);
  "ATA native %X %X %X DONE\n",last,bd.flags&BDF_EXT_SIZE,sectors;
  Free(bd.dev_id_record);
}

ATANativeMaxProbe;
