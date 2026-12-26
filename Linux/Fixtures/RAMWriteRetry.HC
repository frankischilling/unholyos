// Terry A. Davis's RedSeaAllocClus and FAT32AllocClus both edit a
// cached sector before BlkWrite can reject it. Check the next allocation
// both with and without a separate DrvFATBlkClean.
I64 RAMRetry(CDrv *dv,Bool fat,I64 test,U8 *buf)
{
  U0 (*fmt)(U8,Bool),(*clean)(CDrv *,I64);
  I64 (*put)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  CBlkDev *bd=dv->bd;
  I64 letter=dv->drv_let,flags=bd->flags,error=0,n,cluster,expect=3;
  U8 *name="WRITE.BIN",*read,*sector;
  CFile *file;
  Bool replace=test==3 || test==5,okay;
  fmt=&FAT32Fmt;
  clean=&DrvFATBlkClean;
  if (fat) put=&FAT32FileWrite;
  else put=&RedSeaFileWrite;
  if (fat) (*fmt)(letter,TRUE);
  else Fmt(letter,TRUE,FALSE,FSt_REDSEA);
  if (test==2 || test==6 || test==9) name="WRITE.BIN.C";
  if (test==3) FileWrite(name,buf,64);
  if (test==5) FileWrite(name,buf,0);
  sector=MAlloc(BLK_SIZE);
  BlkRead(dv,sector,dv->fat1,1);
  bd->flags=flags|BDF_READ_ONLY;
  try {
    switch (test) {
      case 4: case 6: file=FOpen(name,"w",3); break;
      case 7: ClusAlloc(dv,0,3); break;
      case 8: (*put)(dv,"/",name,buf,1100,Now,0); break;
      case 9: file=FOpen(name,"wc",3); break;
      default: FileWrite(name,buf,1100);
    }
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
  okay=error=='BlkDev' && !dv->owning_task && !bd->owning_task &&
        !MemCmp(sector,bd->RAM_dsk+dv->fat1*BLK_SIZE,BLK_SIZE);
  if (replace) {
    if (dv->fat_blk_dirty || !FileFind(name)) okay=FALSE;
    if (fat && test==3) expect=4;
  } else {
    if (!dv->fat_blk_dirty || FileFind(name)) okay=FALSE;
    if (fat) {
      if (dv->cur_fat_blk[3]!=4 || dv->cur_fat_blk[4]!=5 ||
          dv->cur_fat_blk[5]!=0xFFFFFFF || dv->fis->most_recently_alloced!=2 ||
          MemCmp(sector,bd->RAM_dsk+dv->fat2*BLK_SIZE,BLK_SIZE))
        okay=FALSE;
      expect=6;
    } else if (dv->cur_fat_blk[0]!=0x1F)
      okay=FALSE;
  }
  Free(sector);
  if (test!=1 && test<6 && dv->fat_blk_dirty) (*clean)(dv,3);
  if (test==2) bd->flags=flags|BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE;
  cluster=FileWrite(name,buf,1100);
  if (test==2 && DrvIsWritable(letter)) okay=FALSE;
  bd->flags=flags;
  read=FileRead(name,&n);
  if (cluster!=expect || dv->fat_blk_dirty || !read || n!=1100 || MemCmp(read,buf,n))
    okay=FALSE;
  Free(read);
  return okay;
}

I64 RAMOverride(CDrv *dv,U8 *buf)
{
  CBlkDev *bd=dv->bd;
  CFile *file;
  I64 flags=bd->flags,bits=0,n;
  U8 *read;
  bd->flags=flags|BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE;
  file=FOpen("STREAM.BIN","w",3);
  if (file) {
    if (FBlkWrite(file,buf,0,3)) bits|=1;
    FClose(file);
  }
  bd->flags=flags;
  read=FileRead("STREAM.BIN",&n);
  if (read && n==1536 && !MemCmp(buf,read,n)) bits|=2;
  Free(read);
  return bits;
}

// DskFmt.HC changes the current drive before calling RedSeaFmt.
// Both low-level formatters set fs_type before writing the first sector.
I64 RAMFormat(CDrv *dv,U8 *saved)
{
  I64 i,letter=dv->drv_let,bits=0,flags=dv->bd->flags,error,type,first,second,data;
  CBlkDev *bd=dv->bd;
  U8 *name=MStrPrint("%c:/HOLD.BIN",letter),*before=MAlloc(512*BLK_SIZE);
  U0 (*fat)(U8,Bool),(*red)(U8,Bool);
  fat=&FAT32Fmt;
  red=&RedSeaFmt;
  for (i=0;i<12;i++) {
    Cd(saved);
    if (i&1) (*fat)(letter,TRUE);
    else (*red)(letter,TRUE);
    if (!FileWrite(name,"abc",3)) break;
    first=dv->fat1;
    second=dv->fat2;
    data=dv->data_area;
    MemCpy(before,bd->RAM_dsk,512*BLK_SIZE);
    type=FSt_REDSEA;
    bd->flags=flags|BDF_READ_ONLY;
    if (i>=6) bd->flags|=BDF_READ_ONLY_OVERRIDE;
    error=0;
    try {
      switch (i%6) {
        case 0: case 1: type=FSt_FAT32; (*fat)(letter,TRUE); break;
        case 2: case 3: (*red)(letter,TRUE); break;
        case 4: case 5: Fmt(letter,TRUE,FALSE,FSt_FAT32); break;
      }
    } catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    bd->flags=flags;
    if (dv->fs_type==type && !dv->owning_task && !bd->owning_task &&
        (Fs->cur_dv==dv)==(i%6>=4)) {
      if (i<6) {
        if (error=='BlkDev' && dv->fat1==first && dv->fat2==second &&
            dv->data_area==data && !MemCmp(before,bd->RAM_dsk,512*BLK_SIZE))
          bits|=1<<i;
      } else if (!error && !FileFind(name))
        bits|=1<<i;
    }
  }
  Free(before);
  Free(name);
  return bits;
}

U0 RAMWriteRetry()
{
  I64 i,letter=DrvNextFreeLet('A'),red=0,fat=0,format=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  U8 *saved=DirCur,*buf=CAlloc(1536),*ram;
  bd->max_blk=511;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    ram=bd->RAM_dsk;
    dv=Fs->cur_dv;
    if (dv->bd==bd && bd->type==BDT_RAM) {
      for (i=0;i<1536;i++) buf[i]=i*17+(i>>4);
      for (i=0;i<10;i++) red|=RAMRetry(dv,FALSE,i,buf)<<i;
      red|=RAMOverride(dv,buf)<<10;
      for (i=0;i<10;i++) fat|=RAMRetry(dv,TRUE,i,buf)<<i;
      fat|=RAMOverride(dv,buf)<<10;
      format=RAMFormat(dv,saved);
    }
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(buf);
  Free(saved);
  "RAM write retries %X %X %X DONE\n",red,fat,format;
}
RAMWriteRetry;
