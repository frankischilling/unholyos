// Terry A. Davis's Kernel/BlkDev/DskATAId.HC reads the live boot globals.
U0 DVDIdentity()
{
  Bool (*probe)(CBlkDev *bd);
  CBlkDev bd;
  I64 bits=0,n;
  U32 blk=sys_boot_blk,src=sys_boot_src,tm=sys_compile_time.time;
  probe=&BootDVDProbe;
  MemCpy(&bd,Let2BlkDev('T'),sizeof(CBlkDev));
  n=blkdev.read_cnt;
  if ((*probe)(&bd) && blkdev.read_cnt==n+4) bits|=1;
  sys_boot_blk=16;
  n=blkdev.read_cnt;
  if (!(*probe)(&bd) && blkdev.read_cnt==n+8) bits|=2;
  sys_boot_blk=blk;
  sys_boot_src=src^0x10000;
  n=blkdev.read_cnt;
  if (!(*probe)(&bd) && blkdev.read_cnt==n+8) bits|=4;
  sys_boot_src=src;
  sys_compile_time.time=tm^1;
  n=blkdev.read_cnt;
  if (!(*probe)(&bd) && blkdev.read_cnt==n+8) bits|=8;
  sys_compile_time.time=tm;
  if ((*probe)(&bd)) bits|=16;
  "DVD identity %X DONE\n",bits;
}

DVDIdentity;
