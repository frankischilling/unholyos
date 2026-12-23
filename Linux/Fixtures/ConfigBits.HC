// Compare boot expressions with Terry A. Davis's Kernel/KernelA.HH,
// Kernel/KernelB.HH and Kernel/KMisc.HC on the stock DVD.
I64 ConfigBits()
{
  I64 bits=0,i,x;
  if (Bsf(0)==-1 && Bsr(0)==-1 && Bsf(I64_MIN)==63 && Bsr(-1)==63)
    bits|=1;
  for (i=0;i<64;i++) {
    x=1<<i;
    if (Bsf(x)!=i || Bsr(x)!=i || BCnt(x)!=1 || BCnt(~x)!=63)
      break;
  }
  if (i==64 && BCnt(-1)==64 && BCnt(0)==0)
    bits|=2;
  if (EndianU16(0x123456)==0x5634 && EndianU32(0x123456789A)==0x9A785634 &&
      EndianI64(0x0102030405060708)==0x0807060504030201 && EndianI64(128)>>63==-1)
    bits|=4;
  if (FAT32_ENTRIES_PER_BLK==16 && FAT32_ENTRIES_BITS==4 &&
      Bsf(BLK_SIZE)==BLK_SIZE_BITS && DRVS_NUM==26 && BLKDEVS_NUM==26 &&
      INVALID_CLUS<0)
    bits|=8;
  if (Bsr(MEM_FREE_PAG_HASH_SIZE)+1==9 && MEM_HEAP_HASH_SIZE==1024 &&
      MEM_EXTRA_HASH2_PAGS==2 && MEM_MIN_MEG==512 && MEM_E820_ENTRIES_NUM==48)
    bits|=16;
  if (BOOT_RAM_LIMIT-BOOT_RAM_BASE==0x8F400 && BOOT_STK_SIZE==512 &&
      MP_PROCESSORS_NUM==128 && AOT_BIN_BLK_BITS==16 && AOT_BIN_BLK_SIZE==65536)
    bits|=32;
  if (sizeof(CKernel)==5280 && offset(CKernel.start)==60 &&
      sizeof(CKernel.start)==0 && CKernel.boot_base==CKernel.start &&
      CKernel.compile_time.date==56 && CKernel.h.file_size==24)
    bits|=64;
  if (sizeof(CKernel.mem_E820)==960 && sizeof(CMemE820)==20 &&
      CKernel.mem_E820.type==84 && sizeof(CKernel.mem_E820.pad)==3 &&
      CKernel.mem_physical_space==1028)
    bits|=128;
  if (sizeof(CGDT)==4224 && sizeof(CGDTEntry)==16 &&
      sizeof(CKernel.sys_gdt.tr)==2048 && CKernel.sys_gdt.tr_ring3.hi==3240)
    bits|=256;
  if (sizeof(CSysLimitBase)==10 && CKernel.sys_gdt_ptr.base==1038 &&
      sizeof(CAP16BitInit)==14 && CAP16BitInit.ap_gdt_ptr.base==6)
    bits|=512;
  if (sizeof(CPatchTableAbsAddr)==10 && CPatchTableAbsAddr.abs_addres==6 &&
      sizeof(CPatchTableAbsAddr.abs_addres)==4)
    bits|=1024;
  if (Scale2Mem(1<<Bsf(0x20000),AOT_BIN_BLK_SIZE,1)==65536 &&
      1<<DRVS_NUM==0x4000000 && BCnt(255)*sizeof(CKernel.sys_gdt.tr)/8==2048)
    bits|=2048;
  return bits;
}

"Config bits %X DONE\n",ConfigBits;
