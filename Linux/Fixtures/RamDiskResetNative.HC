// A reset can replace the entire disk behind one drive letter.
// Check that rejected mounts leave the caller's RAM available for retry.
U0 RamDiskResetNative()
{
  I64 bits=0,letter=DrvNextFreeLet('A'),bytes=128*BLK_SIZE;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  U8 *ram=CAlloc(bytes),*blank=CAlloc(bytes),*copy=MAlloc(bytes),
     *name=MStrPrint("%C:/Reset.DD",letter),*buf=CAlloc(BLK_SIZE);
  CRedSeaBoot *boot=ram;
  Bool (*init)(CBlkDev *);
  init=&BlkDevInit;
  bd->max_blk=127;
  bd->RAM_dsk=ram;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1) throw('Drive');
  dv=Let2Drv(letter);
  if (dv->bd!=bd || bd->type!=BDT_RAM || bd->RAM_dsk!=ram)
    throw('RAM');
  MemCpy(buf,"Keep",5);
  if (FileWrite(name,buf,5,0,RS_ATTR_RESIDENT) &&
      HashFind(name,adam_task->hash_table,HTT_FILE))
    bits|=1;

  if (!BlkDevLock(bd) || !BlkDevUnlock(bd,TRUE)) throw('Lock');
  boot->bitmap_sects=0;
  MemCpy(copy,ram,bytes);
  if (!(*init)(bd) && !(bd->flags&(BDF_INITIALIZED|BDF_INIT_IN_PROGRESS)) &&
      !MemCmp(copy,ram,bytes)) bits|=2;
  boot->bitmap_sects=1;
  if ((*init)(bd) && FileFind(name)) bits|=4;

  if (!BlkDevLock(bd) || !BlkDevUnlock(bd,TRUE)) throw('Lock');
  bd->RAM_dsk=blank;
  bd->flags|=BDF_READ_ONLY;
  MemCpy(copy,blank,bytes);
  if (!(*init)(bd) && !MemCmp(copy,blank,bytes) &&
      !(bd->flags&(BDF_INITIALIZED|BDF_INIT_IN_PROGRESS)))
    bits|=8;
  bd->flags&=~BDF_READ_ONLY;
  if ((*init)(bd) && !HashFind(name,adam_task->hash_table,HTT_FILE) &&
      !FileFind(name)) bits|=16;

  if (!BlkDevLock(bd) || !BlkDevUnlock(bd,TRUE)) throw('Lock');
  bd->RAM_dsk=NULL;
  bd->max_blk=0;
  if (!(*init)(bd) && !bd->RAM_dsk && !bd->max_blk && dv->size==128 &&
      !(bd->flags&(BDF_INITIALIZED|BDF_INIT_IN_PROGRESS)))
    bits|=32;
  bd->RAM_dsk=ram;
  bd->max_blk=127;
  if ((*init)(bd) && FileFind(name)) bits|=64;
  BlkDevDel(bd);

  bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  bd->max_blk=127;
  bd->RAM_dsk=ram;
  boot->sects=129;
  MemCpy(copy,ram,bytes);
  if (!BlkDevAdd(bd,,FALSE,TRUE) && !Let2Drv(letter,FALSE) &&
      !bd->bd_signature && bd->RAM_dsk==ram && !MemCmp(copy,ram,bytes))
    bits|=128;
  if (bd->bd_signature) BlkDevDel(bd);
  bd->RAM_dsk=NULL;
  Free(buf);
  Free(name);
  Free(copy);
  Free(blank);
  Free(ram);
  "RAM reset guards %X DONE\n",bits;
}
RamDiskResetNative;
