// Terry A. Davis's Adam/Opt/Boot/MakeBoot.HC includes DVD, HD, MHD and RAM in order.
U0 BootLabels()
{
  I64 mask=0;
  CHashTable *table=Fs->hash_table;
  CHashFun *hd=HashFind("MakeAll",table,HTT_FUN),
           *dvd=HashFind("MakeAll",table,HTT_FUN,2);
  CHashDefineStr *m=HashFind("MODULE_SIZE",table,HTT_DEFINE_STR,2),
                 *h=HashFind("MODULE_SIZE",table,HTT_DEFINE_STR,3);
  if (hd && dvd && hd!=dvd && hd->exe_addr!=dvd->exe_addr &&
      StrMatch("BootHDIns.HC",hd->src_link) && StrMatch("BootDVDIns.HC",dvd->src_link))
    mask|=1;
  if (m && h && !StrCmp(m->data,"1*BLK_SIZE") && !StrCmp(h->data,"1*BLK_SIZE") &&
      StrMatch("BootMHD.HC",m->src_link) && StrMatch("BootHD.HC",h->src_link))
    mask|=2;
  if (MODULE_SIZE==1024 && BOOT_HIGH_LOC_DVD==0x9660 && BOOT_HIGH_LOC_MHD2==0x96A0)
    mask|=4;
  if (BOOT_HIGH_LOC_HD==BOOT_HIGH_LOC_MHD2 && BOOT_HIGH_LOC_MHD==BOOT_HIGH_LOC_MHD2 &&
      !StrCmp(Define("DD_BOOT_HIGH_LOC_HD"),"00096C00") &&
      !StrCmp(Define("DD_BOOT_HIGH_LOC_MHD"),"00096C00"))
    mask|=8;
  if (BHD_CODE-BHD_START==offset(CFAT32Boot.code) && *BHD_CODE(U8 *)==0xFC)
    mask|=16;
  if (BHD_BLK_CNT>BHD_CODE && BHD_BLK_CNT+2<=BHD_DAP_BLK &&
      BHD_DAP_BLK+8<=BHD_END && BHD_END-BHD_CODE<=sizeof(CFAT32Boot.code))
    mask|=32;
  if (!StrCmp(BOOT_DIR_KERNEL_BIN_C,"/0000Boot/0000Kernel.BIN.C") &&
      !StrCmp(BOOT_DIR_BOOTMHD2_BIN_C,"/0000Boot/BootMHD2.BIN.C") &&
      !StrCmp(BOOT_DIR_OLDMBR_BIN_C,"/0000Boot/OldMBR.BIN.C"))
    mask|=64;
  "Boot labels %X DONE\n",mask;
}
U0 BootPatch()
{
  "PBR PATCH %d %d DONE\n",*BHD_BLK_CNT(U16 *),*BHD_DAP_BLK(I64 *);
}
BootLabels;
