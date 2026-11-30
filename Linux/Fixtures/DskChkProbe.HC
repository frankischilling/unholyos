I64 DskChkProbeDrive(U8 letter,U8 *dir,U8 *file)
{
  CDrv *dv=Let2Drv(letter,FALSE);
  CDirEntry de;
  I64 res=0,unused,c,size,flags;
  U8 *old_dir=DirCur,*cwd,*data,*read_back;
  if (!dv || !old_dir) {
    Free(old_dir);
    return 0;
  }
  flags=dv->bd->flags;
  dv->bd->flags&=~BDF_READ_ONLY;
  data=CAlloc(700);
  data[699]=42;
  if (!DirMk(dir) || !FileWrite(file,data,700) || !Cd(dir)) goto done;
  unused=DrvUnused;
  if (unused>0 && !DskChk) res|=1;
  cwd=DirCur;
  if (!StrCmp(cwd,dir)) res|=2;
  Free(cwd);
  c=ClusAlloc(dv,,2,TRUE);
  if (c<=0 || c>=0x0FFFFFF8) goto done;
  if (DrvUnused(letter)==unused-2*dv->spc*BLK_SIZE && DskChk(letter)==2 &&
      DrvUnused(letter)==unused-2*dv->spc*BLK_SIZE)
    res|=4;
  if (DskChk(letter,TRUE,FALSE)==2 && DrvUnused(letter)==unused &&
      !DskChk(letter))
    res|=8;
  if (FileFind(file,&de) && de.size==700) {
    read_back=FileRead(file,&size);
    if (read_back && size==700 && !MemCmp(data,read_back,700)) res|=16;
    Free(read_back);
    Free(de.full_name);
  }
done:
  Cd(old_dir);
  dv->bd->flags=flags;
  Free(old_dir);
  Free(data);
  return res;
}

U0 DskChkProbe()
{
  CBlkDev *bd;
  Bool made_ram=!Let2Drv('A',FALSE);
  if (made_ram) {
    bd=BlkDevNextFreeSlot('A',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (!Let2Drv('C',FALSE)) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
  }
  I64 redsea=DskChkProbeDrive('A',"A:/DskChk","A:/DskChk/Data.BIN");
  I64 fat32=DskChkProbeDrive('C',"C:/DskChk","C:/DskChk/Data.BIN");
  if (made_ram) Unmount('A');
  "Disk checks %02X %02X\n",redsea,fat32;
}
DskChkProbe;
