// Terry A. Davis's GrDC.HC, ScrnCast.HC and FileBMP.HC all read via FileRead.
I64 MediaReadError(I64 which,U8 *name)
{
  I64 error=0;
  try {
    switch (which) {
      case 0: DCDel(BMPRead(name)); break;
      case 1: DocBMP(,name); break;
      case 2: DCDel(GRRead(name)); break;
      case 3: DocGR(,name); break;
      case 4: GRScrnCaptureRead(name); break;
      case 5: GR2BMPLst(name,"+d","Frame%d.BMP"); break;
      case 6: GR2MV("Frame%d.MV",name,"+d"); break;
    }
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 MediaReadErrors()
{
  U8 *saved=DirCur,*bad="Bad.GR.Z",storage[BLK_SIZE];
  CArcCompress *arc=storage;
  I64 letter=DrvNextFreeLet('A'),bits=0,i;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  write=&RedSeaFileWrite;
  bd->max_blk=255;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    MemSet(storage,0,sizeof(storage));
    arc->compressed_size=sizeof(CArcCompress);
    arc->compression_type=255;
    if ((*write)(dv,Fs->cur_dir,bad,storage,sizeof(CArcCompress),Now,
          RS_ATTR_COMPRESSED)) {
      for (i=0;i<7;i++) {
        progress1=progress1_max=0;
        if (MediaReadError(i,bad)=='Compress') bits|=1<<i;
        if (i>=5 && !progress1 && progress1_max==1) bits|=4<<i;
      }
      progress1=progress1_max=0;
      if (FileFind(bad) && !FileFind("Frame0.BMP") && !FileFind("Frame0.MV"))
        bits|=512;
      if (!dv->owning_task && !bd->owning_task) bits|=1024;
      for (i=0;i<5;i++)
        if (MediaReadError(i,"Bad%s/Bad.GR.Z")=='StrPrint') bits|=2048<<i;
    }
    Cd(saved);
    BlkDevDel(bd);
  }
  Free(saved);
  "Media read errors %X DONE\n",bits;
}

MediaReadErrors;
