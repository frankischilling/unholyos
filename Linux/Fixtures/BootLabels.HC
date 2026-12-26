// Terry A. Davis's Adam/Opt/Boot/MakeBoot.HC includes DVD, HD, MHD and RAM in order.
// Hash Terry A. Davis's four live boot loaders before installing a disk.
U64 LoaderHash(U8 *p,I64 bytes)
{
  U64 h=0xCBF29CE484222325;
  while (bytes-->0) h=(h^*p++)*0x100000001B3;
  return h;
}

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
  if (BDVD_END-BDVD_START==465 &&
      BDVD_BLK_LO-BDVD_START==136 && BDVD_BLK_HI-BDVD_START==138 &&
      BDVD_BLK_CNT-BDVD_START==140 && BDVD_SHIFT_BLKS-BDVD_START==142 &&
      BDVD_PROGRESS_STEP-BDVD_START==144 && BDVD_PROGRESS_VAL-BDVD_START==148 &&
      BDVD_PUT_CHAR-BDVD_START==152 && BDVD_RET-BDVD_START==165 &&
      BDVD_PUTS-BDVD_START==166 && BDVD_MAIN-BDVD_START==176 &&
      LoaderHash(BDVD_START,465)==0x79BBF9A7F5655109)
    mask|=128;
  if (BHD_END-BHD_CODE==159 && BHD_BLK_CNT-BHD_CODE==54 &&
      BHD_DAP_BLK-BHD_CODE==64 && LoaderHash(BHD_CODE,159)==0x80193D92443FB9FA)
    mask|=256;
  if (BMHD_CODE==BMHD_START && BMHD_BLK_CNT-BMHD_START==90 &&
      BMHD_DAP_BLK-BMHD_START==100 && BMHD_END-BMHD_START==201 &&
      LoaderHash(BMHD_START,201)==0xF6CCCE212001E7CD)
    mask|=512;
  if (BMHD2_BOOT_MSG-BMHD2_START==60 && BMHD2_BLK_ARRAY-BMHD2_START==318 &&
      BMHD2_DAP_BLK-BMHD2_START==390 && BMHD2_PUT_CHAR-BMHD2_START==398 &&
      BMHD2_RET-BMHD2_START==411 && BMHD2_PUTS-BMHD2_START==412 &&
      BMHD2_END-BMHD2_START==574 && LoaderHash(BMHD2_START,574)==0x78B4F504098A5E7B)
    mask|=1024;
  "Boot labels %X DONE\n",mask;
}
U0 BootPatch()
{
  "PBR PATCH %d %d DONE\n",*BHD_BLK_CNT(U16 *),*BHD_DAP_BLK(I64 *);
}
BootLabels;
