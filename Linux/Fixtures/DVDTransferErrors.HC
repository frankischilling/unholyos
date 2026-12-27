// Terry A. Davis's DskCDDVD.HC opens the file between Let2Drv and
// the ATAPI type check. All output goes to disposable RAM disks.
I64 DVDTransferError(U8 letter,U8 *path,Bool write)
{
  I64 err=0;
  try {
    if (write)
      DVDImageWrite(letter,path);
    else
      DVDImageRead(letter,path);
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return err;
}

I64 DVDTransferLocks(CDrv *dv)
{
  I64 bits=0,k,(*drop)(CDrv *,U8 *,U8 *,I64,Bool,Bool);
  U8 *name=MStrPrint("%c:/DVDLock.TXT",dv->drv_let);
  Bool unlock_break;
  CFile *f;
  if (dv->fs_type==FSt_FAT32)
    drop=&FAT32FilesDel;
  else
    drop=&RedSeaFilesDel;
  if (dv->bd->type!=BDT_RAM || FileFind(name)) goto done;
  if (!DrvLock(dv)) goto done;
  unlock_break=BreakLock;
  k=Fs->swap_cnter;
  if (!(*drop)(dv,"/","DVDLock.TXT",0,FALSE,FALSE) &&
      !dv->owning_task && !dv->bd->owning_task && Fs->swap_cnter>=k+2) bits|=1;
  if (!BreakLock) bits|=2;
  if (unlock_break) BreakUnlock;
  DrvUnlock(dv);

  DrvLock(dv);
  f=FOpen(name,"w");
  if (f && !dv->owning_task && !dv->bd->owning_task) bits|=4;
  DrvUnlock(dv);
  FClose(f);
  DrvLock(dv);
  f=FOpen(name,"w+");
  if (f && dv->owning_task==Fs && dv->bd->owning_task==Fs) bits|=8;
  DrvUnlock(dv);
  FClose(f);
  DrvLock(dv);
  if (Del(name,,,FALSE)==1 && !dv->owning_task && !dv->bd->owning_task) bits|=16;
  DrvUnlock(dv);
  if (!FileFind(name)) bits|=32;
done:
  Free(name);
  return bits;
}

I64 DVDTransferErrors()
{
  I64 flags=0,old_size;
  U8 *stk=GetRSP,*path="B:/DVDCheck",*file="B:/DVDCheck.ISO";
  CFile *f;
  CDrv *dv=Let2Drv('T',FALSE),*ram=Let2Drv('B',FALSE);
  CBlkDev *bd;
  if (!ram) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=1023;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) ram=Let2Drv('B',FALSE);
  }
  if (!dv || dv->bd->type!=BDT_ATAPI || !ram || ram->bd->type!=BDT_RAM ||
      Let2Drv('Z',FALSE) || FileFind(file) || FileFind("B:/DVDNoFile.ISO"))
    return 0;
  if (!FileWrite(file,"Prev",4)) return 0;
  if (DVDTransferError('Z',path,FALSE)=='Drv' && FileFind(file)) flags|=1;
  if (DVDTransferError('B',path,FALSE)=='BlkDev' && !FileFind(file)) flags|=2;
  if (DVDTransferError('B',"Z:/X",FALSE)=='Drv') flags|=4;
  if (DVDTransferError('T',"Z:/X",FALSE)=='Drv') flags|=8;
  if (!FileWrite(file,"Prev",4)) return flags;
  if (DVDTransferError('Z',path,TRUE)=='Drv') flags|=16;
  if (DVDTransferError('B',path,TRUE)=='BlkDev') flags|=32;
  if (!DVDTransferError('B',"B:/DVDNoFile",TRUE)) flags|=64;
  if (DVDTransferError('B',"Z:/X",TRUE)=='Drv') flags|=128;
  f=FOpen(file,"r");
  if (FSize(f)==4) flags|=256;
  FClose(f);
  old_size=dv->size;
  dv->size=0;
  if (!DVDTransferError('T',path,FALSE)) flags|=512;
  dv->size=old_size;
  f=FOpen(file,"r");
  if (f && !FSize(f)) flags|=1024;
  FClose(f);
  Del(file);
  flags|=DVDTransferLocks(ram)<<12;
  if (GetRSP==stk) flags|=2048;
  return flags;
}

// Copy 17 optical sectors in five requests onto a fresh FAT32 RAM disk.
I64 DVDTransferCopy()
{
  I64 letter=DrvNextFreeLet('A'),flags=0,k,n,reads;
  CDrv *dv=Let2Drv('T');
  CBlkDev *dvd=dv->bd,*bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  I64 size=dv->size,limit=dvd->max_reads;
  U8 *buf=MAlloc(17*DVD_BLK_SIZE),*data,*dir=DirCur;
  U0 (*fmt)(U8,Bool);
  Bool (*raw)(CBlkDev *,F64,U8 *,I64,I64,Bool);
  fmt=&FAT32Fmt;
  raw=&ATAPIReadBlks2;
  bd->max_blk=1023;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    if (Fs->cur_dv->bd==bd && bd->type==BDT_RAM) {
      (*fmt)(letter,TRUE);
      if (Fs->cur_dv->fs_type==FSt_FAT32 && dvd->type==BDT_ATAPI &&
          (*raw)(dvd,tS+7.0,buf,0,17,TRUE)) {
        flags|=1;
        dv->size=65;
        dvd->max_reads=16;
        DrvLock(Fs->cur_dv);
        reads=blkdev.read_cnt;
        PUSHFD
        CLI
        k=Fs->swap_cnter;
        if (!DVDTransferError('T',"DiscCopy",FALSE)) flags|=2;
        k=Fs->swap_cnter-k;
        POPFD
        reads=blkdev.read_cnt-reads;
        if (!Fs->cur_dv->owning_task && !bd->owning_task) flags|=64;
        DrvUnlock(Fs->cur_dv);
        dv->size=size;
        dvd->max_reads=limit;
        if (k>=5 && reads==68) flags|=4;
        if (BlkDevLock(dvd) && BlkDevUnlock(dvd)) flags|=8;
        data=FileRead("DiscCopy.ISO",&n);
        if (data && n==17*DVD_BLK_SIZE) {
          flags|=16;
          if (!MemCmp(data,buf,n) && !MemCmp(data+16*DVD_BLK_SIZE+1,"CD001",5))
            flags|=32;
        }
        Free(data);
        flags|=DVDTransferLocks(Fs->cur_dv)<<7;
      }
    }
    Cd(dir);
    BlkDevDel(bd);
  }
  Free(dir);
  Free(buf);
  return flags;
}

"DVD transfers %X %X DONE\n",DVDTransferErrors,DVDTransferCopy;
