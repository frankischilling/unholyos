// Exercise both sides of ACDPreprocess in Terry A. Davis's ACDictGen.HC.
U0 DictionaryErrors()
{
  I64 letter=DrvNextFreeLet('A'),bits=0,error=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *saved=DirCur,storage[BLK_SIZE],*disk=CAlloc(256*BLK_SIZE);
  CArcCompress *arc=storage;
  CDrv *dv;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  write=&RedSeaFileWrite;
  bd->max_blk=255;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    MemSet(storage,0,sizeof(storage));
    arc->compressed_size=sizeof(CArcCompress);
    arc->compression_type=255;
    if ((*write)(dv,Fs->cur_dir,"DICTIONARY.DD.Z",storage,
          sizeof(CArcCompress),Now,RS_ATTR_COMPRESSED)) {
      try {
        ACDictGen;
      } catch {
        error=Fs->except_ch;
        Fs->catch_except=TRUE;
      }
      if (error=='Compress' && !FileFind("DICTIONARY2.DD")) bits|=1;
    }
    if (FileWrite("DICTIONARY.DD","Word",4)) {
      bd->flags|=BDF_READ_ONLY;
      try {
        ACDictGen;
      } catch {
        error=Fs->except_ch;
        Fs->catch_except=TRUE;
      }
      if (error=='BlkDev' && !FileFind("DICTIONARY2.DD")) bits|=2;
      bd->flags&=~BDF_READ_ONLY;
      if (!dv->owning_task && !bd->owning_task) bits|=4;
      if (dv->fat_blk_dirty&1 &&
          BlkRead(dv,dv->cur_fat_blk,dv->fat1+dv->cur_fat_blk_num,1))
        dv->fat_blk_dirty&=~1;
    }
    Cd(saved);
    BlkDevDel(bd);
  }
  Free(disk);
  Free(saved);
  "Dictionary errors %X DONE\n",bits;
}

DictionaryErrors;
