U0 DVDInstallerProbe()
{
  U8 *dir=DirCur;
  Bool loaded=FALSE;
  Cd("::/Adam/Opt/Boot");
  try {
    ExeFile2("::/Adam/Opt/Boot/BootDVDIns.HC",CCF_CMD_LINE);
    loaded=!!HashFind("MakeAll",Fs->hash_table,HTT_FUN) &&
          !!HashFind("RedSeaISOPass1",Fs->hash_table,HTT_FUN);
  } catch
    Fs->catch_except=TRUE;
  Cd(dir);
  Free(dir);

  CISOPriDesc desc;
  I64 res=0;
  if (loaded) res|=1;
  if (ExePrint("BDVD_END-BDVD_START>0 && BDVD_END-BDVD_START<DVD_BOOT_LOADER_SIZE;"))
    res|=2;
  if (sizeof(CISOPriDesc)==2044 && sizeof(CISODirEntry)==34 &&
      (&desc.root_dir_record)(I64)-(&desc)(I64)==152 &&
      (&desc.publisher_id)(I64)-(&desc)(I64)==314)
    res|=4;
  if (ISOT_PRI_VOL_DESC==1 && ISOT_SUPPLEMENTARY_DESC==2 &&
      ISOT_TERMINATOR==255 && BOOT_RAM_BASE==0x7C00 &&
      BOOT_RAM_LIMIT==0x97000 && BOOT_STK_SIZE==BLK_SIZE)
    res|=8;
  "DVD installer %02X DONE\n",res;
}
DVDInstallerProbe;
