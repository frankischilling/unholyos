// Terry A. Davis's Kernel/BlkDev/DskFile.HC, DskCopy.HC and Compress.HC.
I64 FileErrorCopy(I64 which)
{
  I64 error=0;
  Bool (*copy)(U8 *,U8 *);
  copy=&CopySingleZ;
  try {
    if (which==4)
      DocDel(DocRead("Bad.BIN.Z"));
    else if (which==5)
      DocDel(DocRead("Bad%s/Bad.BIN.Z"));
    else if (which&1)
      CopySingle("Bad.BIN.Z","Out.BIN");
    else
      (*copy)("Bad.BIN.Z","Out.BIN");
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 FileErrorStateProbe()
{
  U8 *saved=DirCur;
  I64 letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  U8 storage[BLK_SIZE],*cwd;
  CArcCompress *arc=storage;
  I64 bits=0,i,error=0;
  U32 map[BLK_SIZE/sizeof(U32)];
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  write=&RedSeaFileWrite;
  bd->max_blk=255;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    if (DirMk("Sub")) {
      bits|=1;
      for (i=0;i<4;i++) {
        MemSet(storage,0,sizeof(storage));
        arc->compressed_size=sizeof(CArcCompress);
        if (i<2)
          arc->compression_type=255;
        else {
          arc->compression_type=CT_NONE;
          arc->expanded_size=mem_mapped_space+1;
        }
        if ((*write)(dv,Fs->cur_dir,"Bad.BIN.Z",storage,
              sizeof(CArcCompress),Now,RS_ATTR_COMPRESSED) &&
            FileErrorCopy(i)=='Compress' && !FileFind("Out.BIN"))
          bits|=2<<i;
      }
      if (FileErrorCopy(4)=='Compress') bits|=256;
      if (FileErrorCopy(5)=='StrPrint') bits|=512;
      bd->flags|=BDF_READ_ONLY;
      try {
        FileWrite("Sub/New.BIN","x",1);
      } catch {
        error=Fs->except_ch;
        Fs->catch_except=TRUE;
      }
      if (error=='BlkDev') bits|=32;
      cwd=DirCur;
      if (Fs->cur_dv==dv && !StrCmp(cwd+2,"/Sub")) bits|=64;
      Free(cwd);
      if (!dv->owning_task && !bd->owning_task) bits|=128;
      // Discard the uncommitted allocation on this disposable RAM drive.
      if (dv->fat_blk_dirty&1 &&
          BlkRead(dv,map,dv->fat1+dv->cur_fat_blk_num,1)) {
        MemCpy(dv->cur_fat_blk,map,BLK_SIZE);
        dv->fat_blk_dirty&=~1;
      }
      bd->flags&=~BDF_READ_ONLY;
    }
    Cd(saved);
    BlkDevDel(bd);
  }
  Free(saved);
  "File error state %X DONE\n",bits;
}

FileErrorStateProbe;
