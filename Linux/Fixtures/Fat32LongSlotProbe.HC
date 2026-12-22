// Put an empty file between the last live entry and a volume label in SUB.
// Deleting the alias must also retire the two slots with the bad checksum.
I64 FatLongSlotDelete(CDrv *dv,U8 *pair)
{
  U8 *old=MAlloc(2*BLK_SIZE),*dir=MAlloc(2*BLK_SIZE),*slot=dir+96;
  I64 bits=0;
  ClusRead(dv,old,3,1);
  if (!old[64] || (old[96] && old[96]!=0xE5)) goto done;
  MemCpy(dir,old,2*BLK_SIZE);
  MemSet(slot,0,2*BLK_SIZE-96);
  MemCpy(slot,pair,96);
  MemSet(slot+64+26,0,6);
  slot[13]^=1;
  MemCpy(slot+96,"ENDLABEL   ",11);
  slot[96+11]=RS_ATTR_VOL_ID;
  ClusWrite(dv,dir,3,1);
  if (FileFind("C:/SUB/LONGNA~1.TXT") &&
      Del("C:/SUB/LONGNA~1.TXT",,,FALSE)) bits|=1;
  ClusRead(dv,dir,3,1);
  if (slot[0]==0xE5 && slot[32]==0xE5 && slot[64]==0xE5) bits|=2;
  if (!MemCmp(dir,old,96) && !MemCmp(slot+96,"ENDLABEL   ",11)) bits|=4;
  ClusWrite(dv,old,3,1);
done:
  Free(dir);
  Free(old);
  return bits;
}

// Terry A. Davis's FileSysFAT.HC keeps the checksum separate from the
// name. The last slot of cluster 2 and first slot of cluster 9 form a pair.
U0 Fat32LongSlotProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CDirEntry *list;
  U8 *name="C:/LongNameExample.txt",*alias="C:/LONGNA~1.TXT";
  U8 *prefix="C:/LongNameExamp",*data,*saved=MAlloc(4*BLK_SIZE);
  U8 *buf=MAlloc(4*BLK_SIZE),*one=buf+2*BLK_SIZE,*two=one-32;
  I64 flags,n,bits=0;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      dv->drv_offset!=2048 || dv->size!=132130 || dv->root_clus!=2 ||
      ClusRead(dv,saved,2,1)!=9) goto done;
  ClusRead(dv,saved+2*BLK_SIZE,9,1);
  MemCpy(buf,saved,4*BLK_SIZE);
  if (*two!=0x42 || *one!=1 || two[-32]!=0xE5 ||
      two[13]!=one[13] || !FileFind(name) || FileFind(alias)) goto done;
  bits|=1;
  flags=dv->bd->flags;
  dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);

  // Only continuation slots check type and the reserved cluster field.
  two[12]=7;
  two[26]=1;
  ClusWrite(dv,buf,2,1);
  if (FileFind(name) && !FileFind(alias)) bits|=2;
  data=FileRead(name,&n);
  if (data && n==333 && *data==3 && !data[n]) bits|=4;
  Free(data);
  list=FilesFind("C:/LongNameExamp*",FUF_JUST_FILES);
  if (list && !list->next && list->clus==11 && !StrCmp(list->name,name+3))
    bits|=8;
  DirTreeDel(list);

  // Unused ordinals carry the checksum without supplying any characters.
  two[12]=two[26]=0;
  MemCpy(two-32,two,32);
  two[-32]=0x44;
  *two=2;
  ClusWrite(dv,buf,2,1);
  if (FileFind(name) && !FileFind(alias)) bits|=16;
  *one=0x81;
  ClusWrite(dv,one,9,1);
  if (FileFind(name) && !FileFind(alias)) bits|=32;
  *one=1;
  one[12]=1;
  ClusWrite(dv,one,9,1);
  if (!FileFind(name) && FileFind(alias)) bits|=64;
  one[12]=0;
  one[27]=1;
  ClusWrite(dv,one,9,1);
  if (!FileFind(name) && FileFind(alias)) bits|=128;
  one[27]=0;
  one[13]^=1;
  ClusWrite(dv,one,9,1);
  if (!FileFind(name) && FileFind(alias)) bits|=256;
  one[13]^=1;
  ClusWrite(dv,one,9,1);
  *two=0xE5;
  ClusWrite(dv,buf,2,1);
  if (FileFind(prefix) && !FileFind(name) && !FileFind(alias)) bits|=512;
  *two=2;
  *one=0x41;
  ClusWrite(dv,buf,2,1);
  ClusWrite(dv,one,9,1);
  if (FileFind(prefix) && !FileFind(name) && !FileFind(alias)) bits|=1024;
  ClusWrite(dv,saved,2,1);
  ClusWrite(dv,saved+2*BLK_SIZE,9,1);
  bits|=FatLongSlotDelete(dv,saved+2*BLK_SIZE-32)<<12;
  dv->bd->flags=flags;
  if (FileFind(name) && !FileFind(prefix) && !FileFind(alias)) bits|=2048;
done:
  Free(buf);
  Free(saved);
  "FAT32 long slots %X DONE\n",bits;
}
Fat32LongSlotProbe;
