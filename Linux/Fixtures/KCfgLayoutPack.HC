// Compare every byte of a kernel configured with the live class records
// to a second kernel configured with the corresponding integer literals.
I64 LayoutImage(U8 *name,U8 *cache,U8 *blocks)
{
  CHashExport *entry=HashFind("NativeKernelConfigFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*pack)(U8 *,U8 *,CKCfg *,CHeapCtrl *);
  CKCfg c;
  I64 result;
  if (!entry || Let2BlkDevType('B')!=BDT_RAM) return -1;
  pack=entry->val;
  MemSet(&c,0,sizeof(CKCfg));
  c.boot_drv_let='T';
  c.home_dir="::/Home";
  c.dsk_cache_size_exp=cache;
  c.add_dev=DocNew;
  DocPrint(c.add_dev,"bd=BlkDevNextFreeSlot('B',1);bd->unit=0;\n"
    "bd->RAM_dsk=0;\nbd->max_blk=(%s)-1;\n"
    "bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;\n"
    "BlkDevAdd(bd,-9223372036854775808,0,0);\n"
    "bd=BlkDevNextFreeSlot('T',5);bd->unit=0;\nGetBaseUnit(bd);\n"
    "BlkDevAdd(bd,-9223372036854775808,0,1);\n",blocks);
  result=(*pack)("T:/0000Boot/0000Kernel.BIN.C",name,&c,Fs->data_heap);
  DocDel(c.add_dev);
  return result;
}

Bool LayoutImages(U8 *cache,U8 *blocks,I64 bytes,I64 count)
{
  U8 *actual="B:/Layout.BIN.C",*wanted="B:/Literal.BIN.C";
  U8 *n=MStrPrint("%d",bytes),*m=MStrPrint("%d",count);
  Bool same=!LayoutImage(wanted,n,m) && !LayoutImage(actual,cache,blocks) &&
            KernelBytesMatch(actual,wanted);
  Free(n);
  Free(m);
  Del(wanted,,,FALSE);
  Del(actual,,,FALSE);
  return same;
}

#define LAYOUT_LOOP LAYOUT_LOOP

I64 LayoutPack()
{
  I64 bits=0;
  U8 *bad="B:/BadLayout.BIN.C";
  if (LayoutImages("sizeof(CBootRecord)*512","4096+CBootRecord.part.words",
      sizeof(CBootRecord)*512,4096+CBootRecord.part.words)) bits|=1;
  if (LayoutImages("sizeof(boot_records.part.words)*1024","2048+offset(boot_records.tail)",
      sizeof(boot_records.part.words)*1024,2048+offset(boot_records.tail))) bits|=2;
  if (LayoutImages("sizeof(CTask)+offset(CTask.hash_table)","2048+sizeof(LayoutValue)",
      sizeof(CTask)+offset(CTask.hash_table),2048+sizeof(LayoutValue))) bits|=4;
  if (LayoutImages("sizeof(CBootLongRecord.long_member_after_the_header)",
      "CBootLongRecord.last",70001,70001)) bits|=8;
  if (LayoutImages("sizeof(CBootRecord **)*1024","sizeof(boot_records)*16",
      sizeof(CBootRecord **)*1024,sizeof(boot_records)*16)) bits|=16;
  Bool old=Silent(TRUE);
  if (LayoutImage(bad,"sizeof(CBootRecord.part.bad)","2048")==10) bits|=32;
  if (LayoutImage(bad,"1024","offset(CBootRecord)")==10) bits|=64;
  if (LayoutImage(bad,"boot_records.tail","2048")==10 && !FileFind(bad)) bits|=128;
  Silent(old);
  if (LayoutImages("LAYOUT_MUL*512","2048+LAYOUT_MUL",4*2+3*512,2048+11)) bits|=256;
  if (LayoutImages("LAYOUT_SIZE*LAYOUT_MUL","2048+LAYOUT_GUARD+LAYOUT_OFFSET",
      24*4*2+3,2048+9+9)) bits|=512;
  if (LayoutImages("512 LAYOUT_PLUS LAYOUT_EMPTY 9","LAYOUT_LEFT 2048)",
      521,2560)) bits|=1024;
  if (LayoutImages("sizeof(LAYOUT_TYPE)*BLK_SIZE","2048+LAYOUT_WORD",
      8*512,2048+'L')) bits|=2048;
  if (LayoutImages("(-2)(LAYOUT_TYPE)>>62","4096+(LAYOUT_NODE.LAYOUT_SUB)",
      3,4105)) bits|=4096;
  old=Silent(TRUE);
  if (LayoutImage(bad,"LAYOUT_LOOP","2048")==10) bits|=8192;
  if (LayoutImage(bad,"512","2048+LAYOUT_LOOP")==10) bits|=16384;
  if (LayoutImage(bad,"512","2048+LAYOUT_LEFT 0")==10 && !FileFind(bad)) bits|=32768;
  Silent(old);
  return bits;
}

"Packed layouts %X DONE\n",LayoutPack;
