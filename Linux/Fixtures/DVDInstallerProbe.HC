Bool DVDInstallerImage()
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  CFile *image;
  CDirEntry stage;
  U8 source[STR_LEN],*buf=CAlloc(DVD_BLK_SIZE),reader;
  I64 patch,stage_blk;
  Bool okay=FALSE;
  bd->max_blk=1023;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !buf || !DirMk("B:/DVDTree") ||
      !FileWrite("B:/DVDTree/Stage.BIN.C",buf,777))
    goto cleanup;
  if (ExePrint("RedSeaISO(\"B:/Installer.ISO.C\",\"B:/DVDTree\","
               "\"B:/DVDTree/Stage.BIN.C\");")<=0)
    goto cleanup;
  reader=MountFile("B:/Installer.ISO.C");
  if (!reader) goto cleanup;
  StrPrint(source,"%C:/Stage.BIN.C",reader);
  stage_blk=-1;
  if (FileFind(source,&stage,FUF_JUST_FILES)) {
    stage_blk=stage.clus;
    Free(stage.full_name);
  }
  Unmount(reader);
  patch=ExePrint("BDVD_BLK_LO-BDVD_START;");
  image=FOpen("B:/Installer.ISO.C","rc");
  if (image && stage_blk>0 && patch>0 && patch+4<=DVD_BLK_SIZE &&
      FBlkRead(image,buf,21*DVD_BLK_SIZE/BLK_SIZE,DVD_BLK_SIZE/BLK_SIZE))
    okay=buf[0]==0xFC && *(buf+patch)(U32 *)==stage_blk/4;
  FClose(image);
cleanup:
  if (bd->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(bd);
  Free(buf);
  return okay;
}

I64 DVDImageTransferProbe()
{
  CBlkDev *ram=BlkDevNextFreeSlot('B',BDT_RAM);
  CDrv *dv=Let2Drv(':');
  CFile *image=NULL;
  U8 *buf=CAlloc(DVD_BLK_SIZE);
  I64 size=dv->size,writes=blkdev.write_cnt,res=0;
  ram->max_blk=1023;
  if (BlkDevAdd(ram,,FALSE,TRUE)!=1 || !buf)
    goto cleanup;
  DVDImageWrite(':',"B:/Missing");
  if (!FileWrite("B:/Input.ISO",buf,DVD_BLK_SIZE))
    goto cleanup;
  writes=blkdev.write_cnt;
  try
    DVDImageWrite(':',"B:/Input",MT_CD);
  catch {
    if (Fs->except_ch=='BlkDev' && blkdev.write_cnt==writes)
      res|=32;
    Fs->catch_except=TRUE;
  }
  // Limit the copy to the system area and primary volume descriptor.
  dv->size=17*DVD_BLK_SIZE/BLK_SIZE;
  try {
    DVDImageRead(':',"B:/DiscCopy");
    image=FOpen("B:/DiscCopy.ISO","r");
    if (FSize(image)==17*DVD_BLK_SIZE &&
        FBlkRead(image,buf,16*DVD_BLK_SIZE/BLK_SIZE,DVD_BLK_SIZE/BLK_SIZE) &&
        !MemCmp(buf+1,"CD001",5))
      res|=64;
  } catch
    Fs->catch_except=TRUE;
cleanup:
  dv->size=size;
  FClose(image);
  if (ram->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(ram);
  Free(buf);
  return res;
}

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
  if (loaded && DVDInstallerImage()) res|=16;
  res|=DVDImageTransferProbe;
  "DVD installer %02X DONE\n",res;
}
DVDInstallerProbe;
