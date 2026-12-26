// The native FOpen rejects deletion masks and lengths that cannot fit
// the directory entry. Compare the whole RAM disk after all requests.
I64 StreamOpenNative(Bool fat)
{
  I64 letter=DrvNextFreeLet('A'),bits=0,size=1024*BLK_SIZE,cnt;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  U8 *saved=DirCur,*ram=CAlloc(size),*before=MAlloc(size);
  U0 (*fmt)(U8,Bool);
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  bd->RAM_dsk=ram;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM || bd->RAM_dsk!=ram) throw('Drv');
  if (fat) (*fmt)(letter,TRUE);
  if (!DirMk("TEST") || !FileWrite("Keep.TXT","abc",3) ||
      !FileWrite("TEST/ONE.BIN","old",3)) throw('File');
  MemCpy(before,ram,size);
  if (!FOpen("TEST/*.BIN","w",1)) bits|=1;
  if (!FOpen("TEST/ON?.BIN","w",1)) bits|=2;
  if (!FOpen("TEST/ONE.BIN;*","w",1)) bits|=4;
  if (!FOpen("TEST;*/ONE.BIN","w",1)) bits|=8;
  if (!FOpen("TEST/!NONE","w",1)) bits|=16;
  if (!FOpen("TEST","w",1)) bits|=32;
  cnt=0x40000000000000;
  if (fat) cnt=0x800000;
  if (!FOpen("TEST/ONE.BIN","w",cnt)) bits|=64;
  if (!MemCmp(before,ram,size) && !dv->owning_task && !bd->owning_task &&
      !StrCmp(Fs->cur_dir,"/") && FileFind("TEST/ONE.BIN") && FileFind("Keep.TXT"))
    bits|=128;
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(before);
  Free(saved);
  return bits;
}

"Open guards %X %X DONE\n",StreamOpenNative(FALSE),StreamOpenNative(TRUE);
