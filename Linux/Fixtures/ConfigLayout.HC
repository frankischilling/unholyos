// Layout expressions used by the image packer. Compare with Terry A. Davis's
// Kernel/KernelA.HH and Compiler/PrsExp.HC on the TempleOS DVD.
I64 ConfigLayout()
{
  I64 bits=0;
  if (CDIR_SIZE==64 && sizeof(CDirEntry.start)==0 &&
      offset(CDirEntry.start)==48 && sizeof(CDirEntry.name)==CDIR_FILENAME_LEN)
    bits|=1;
  if (offset((CFile.de.datetime.date))==116 && CFile.de.size==104 &&
      sizeof(CFile.de.name)==38 && sizeof(CFile.de.name **)==8)
    bits|=2;
  if (sizeof(CMasterBoot.p)==64 && offset(CMasterBoot.p.type)==450 &&
      CBinFile.patch_table_offset+sizeof(CBinFile.file_size)==24)
    bits|=4;
  if (offset(CRedSeaBoot.signature2)+sizeof(CRedSeaBoot.signature2)==BLK_SIZE &&
      CFAT32Boot.signature-CFAT32Boot.code==420)
    bits|=8;
  if (offset(CFAT32FileInfoSect.signature3)==508 &&
      sizeof(CFAT32DirEntryLong.name2)==12 && sizeof(CFAT32DirEntry.name)==11)
    bits|=16;
  if (sizeof(CBlkDev.pad)+sizeof(CDrv.bd)==10 &&
      CBlkDev.max_blk+sizeof(CBlkDev.max_blk)==68 &&
      offset(CDrv.fat32_local_time_offset.date)==92)
    bits|=32;
  return bits;
}

"Config layout %X DONE\n",ConfigLayout;
