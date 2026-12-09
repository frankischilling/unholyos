// Exercise the physical scan order in Terry A. Davis's FileSysRedSea.HC.
U0 FileFindOrderProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  CDirEntry de;
  U8 *block=CAlloc(BLK_SIZE),*name;
  U8 *filename="B:/ScanOrder/First";
  I64 dir,i,checks=0;
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=127;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) dv=Let2Drv('B',FALSE);
  }
  if (!block || !dv || dv->fs_type!=FSt_REDSEA || !DirMk("B:/ScanOrder") ||
      !FileWrite(filename,block,8) || !DirMk("B:/ScanOrder/Other")) goto done;
  dir=Name2DirClus(dv,"/ScanOrder");
  if (!dir || !BlkRead(dv,block,dir,1)) goto done;
  for (i=0;i<BLK_SIZE;i+=CDIR_SIZE) {
    name=block+i+offset(CDirEntry.name)-offset(CDirEntry.start);
    if (!StrCmp(name,"Other")) break;
  }
  if (i==BLK_SIZE) goto done;
  // Put a directory with the same name after the existing file entry.
  StrCpy(name,"First");
  if (!BlkWrite(dv,block,dir,1)) goto done;
  if (FileFind(filename,&de)) {
    if (!(de.attr&RS_ATTR_DIR) && de.size==8) checks|=1;
    Free(de.full_name);
  }
  if (FileFind(filename,&de,FUF_JUST_DIRS)) {
    if (de.attr&RS_ATTR_DIR) checks|=2;
    Free(de.full_name);
  }
  if (FileFind(filename,&de,FUF_JUST_FILES)) {
    if (!(de.attr&RS_ATTR_DIR) && de.size==8) checks|=4;
    Free(de.full_name);
  }
  if (!FileFind(filename,,FUF_JUST_DIRS|FUF_JUST_FILES)) checks|=8;
done:
  Free(block);
  "File find order %X\n",checks;
}

FileFindOrderProbe;
