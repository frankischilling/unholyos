// BlkDevNextFreeSlot and BlkDevAdd in Terry A. Davis's Kernel/BlkDev.
I64 DriveSlotImages(U8 letter)
{
  U8 path[STR_LEN],m,n;
  CBlkDev *image;
  I64 bits=0;
  StrPrint(path,"%C:/DriveSlot.ISO.C",ToUpper(letter));
  image=BlkDevNextFreeSlot('Q',BDT_ISO_FILE_WRITE);
  image->file_dsk_name=AStrNew(path);
  image->drv_offset=88;
  image->max_blk=255;
  if (BlkDevAdd(image,,TRUE,TRUE)!=1) return 0;
  DskCacheInvalidate(Let2Drv('Q'));
  Unmount('Q');
  m=MountFile(path);
  n=MountFile(path);
  if (m=='M' && Let2Drv(m)->bd->first_drv_let==m) bits|=1024;
  if (n=='N' && Let2Drv(n)->bd->first_drv_let==n &&
        Let2Drv(n)->bd!=Let2Drv(m)->bd) bits|=2048;
  if (n) Unmount(n);
  if (m) Unmount(m);
  Del(path,,,FALSE);
  return bits;
}

U0 DriveSlotProbe()
{
  I64 bits=0,error=0;
  CBlkDev *bd;
  CDrv *dv;
  U8 letter='a';

  bd=BlkDevNextFreeSlot('c',BDT_ATA);
  if (bd->first_drv_let=='c' && bd->type==BDT_ATA &&
        bd->flags==BDF_READ_CACHE && bd->max_blk==0xEFFFFFFF &&
        bd->blk_size==BLK_SIZE && !bd->bd_signature) bits|=1;
  bd=BlkDevNextFreeSlot('t',BDT_ATAPI);
  if (bd->first_drv_let=='t' && bd->blk_size==DVD_BLK_SIZE &&
        bd->flags==(BDF_REMOVABLE|BDF_READ_CACHE|BDF_READ_ONLY)) bits|=2;
  bd=BlkDevNextFreeSlot('m',BDT_ISO_FILE_READ);
  if (bd->first_drv_let=='m' && bd->flags==(BDF_READ_CACHE|BDF_READ_ONLY) &&
        bd->blk_size==BLK_SIZE) bits|=4;
  bd=BlkDevNextFreeSlot(':',Let2BlkDevType(':'));
  if (bd->first_drv_let==':') bits|=8;
  bd=BlkDevNextFreeSlot(0,Let2BlkDevType(0));
  if (!bd->first_drv_let) bits|=16;
  try {
    bd=BlkDevNextFreeSlot('?',BDT_NULL);
    if (bd->first_drv_let=='?' && bd->type==BDT_NULL &&
          !BlkDevChk(bd,FALSE) && bd->flags==BDF_READ_CACHE) bits|=32;
  } catch {
    Fs->catch_except=TRUE;
  }
  try {
    BlkDevNextFreeSlot('a',BDT_ATA);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error=='BlkDev') bits|=64;

  if (Let2Drv(letter,FALSE)) letter='b';
  if (!Let2Drv(letter,FALSE)) {
    bd=BlkDevNextFreeSlot(letter,BDT_RAM);
    if (bd->first_drv_let==letter && !bd->flags) bits|=128;
    bd->max_blk=1023;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) {
      dv=Let2Drv(letter,FALSE);
      if (dv && dv->bd==bd && dv->drv_let==ToUpper(letter) &&
            bd->first_drv_let==letter) bits|=256;
      bits|=DriveSlotImages(letter);
      BlkDevDel(bd);
      if (!Let2Drv(letter,FALSE) && !bd->bd_signature) bits|=512;
    }
  }
  "Drive slot %X DONE\n",bits;
}

DriveSlotProbe;
