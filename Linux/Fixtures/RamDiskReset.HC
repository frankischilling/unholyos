// Terry A. Davis's Kernel/BlkDev/DskBlkDev.HC, BlkDevInit.
// Replace only the buffer of a new RAM disk. Keep both allocations
// until the final detach so a reset can restore the original volume.
I64 RamDiskReset(I64 offset_blks)
{
  I64 letter=DrvNextFreeLet('A'),bits=0,i,size;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CRedSeaBoot *boot;
  CDirEntry *root;
  Bool (*init)(CBlkDev *),present;
  U0 (*fmt)(U8,Bool);
  U8 *saved=DirCur,*ram=CAlloc(256*BLK_SIZE),*other=MAlloc(256*BLK_SIZE),
     *fresh=NULL,*p;
  init=&BlkDevInit;
  fmt=&FAT32Fmt;
  MemSet(other,0x5A,256*BLK_SIZE);
  bd->max_blk=255;
  bd->drv_offset=offset_blks;
  bd->init_root_dir_blks=3;
  bd->RAM_dsk=ram;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter))
    throw('Drive');
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM || bd->RAM_dsk!=ram)
    throw('RAM');
  FileWrite("Keep.DD","Adam",5);
  for (i=0;i<5;i++) {
    switch (i) {
      case 1: bd->RAM_dsk=other; break;
      case 2: bd->RAM_dsk=ram; break;
      case 3:
        (*fmt)(letter,TRUE);
        if (dv->fs_type==FSt_FAT32) bits|=0x400;
        break;
      case 4: bd->RAM_dsk=NULL; break;
    }
    if (!BlkDevLock(bd) || !BlkDevUnlock(bd,TRUE) ||
        bd->flags & (BDF_INITIALIZED|BDF_INIT_IN_PROGRESS))
      break;
    if (!(*init)(bd) || !bd->RAM_dsk) break;
    if (i==4) fresh=bd->RAM_dsk;
    boot=bd->RAM_dsk+offset_blks*BLK_SIZE;
    if (bd->flags&BDF_INITIALIZED && !(bd->flags&BDF_INIT_IN_PROGRESS) &&
        dv->fs_type==FSt_REDSEA && dv->size==bd->max_blk+1-offset_blks &&
        boot->signature==MBR_PT_REDSEA && boot->signature2==0xAA55 &&
        boot->drv_offset==offset_blks && boot->sects==dv->size &&
        dv->root_clus==offset_blks+2 && boot->root_clus==dv->root_clus)
      bits|=1<<i;
    present=FileFind("Keep.DD");
    if (i==0 || i==2) {
      if (present) {
        p=FileRead("Keep.DD",&size);
        if (p && size==5 && !StrCmp(p,"Adam")) bits|=0x20<<i;
        Free(p);
      }
    } else if (!present) bits|=0x20<<i;
    if (i==1) {
      if ((!offset_blks || other[offset_blks*BLK_SIZE-1]==0x5A) &&
          other[(offset_blks+5)*BLK_SIZE]==0x5A &&
          other[256*BLK_SIZE-1]==0x5A)
        bits|=0x800;
      root=other+dv->root_clus*BLK_SIZE-offset(CDirEntry.start);
      if (root->size==3*BLK_SIZE && root->clus==dv->root_clus &&
          !StrCmp(root->name,".") && dv->cur_fat_blk &&
          !MemCmp(dv->cur_fat_blk,other+dv->fat1*BLK_SIZE,BLK_SIZE))
        bits|=0x1000;
      if (FileWrite("Other.DD","Test",5)) bits|=0x2000;
    }
    if (i==2 && !FileFind("Other.DD")) bits|=0x4000;
  }
  if (fresh && fresh!=ram && fresh!=other &&
      bd->max_blk==MSize(fresh)/BLK_SIZE-1)
    bits|=0x8000;
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(fresh);
  Free(ram);
  Free(other);
  return bits;
}

"RAM disk resets %X %X DONE\n",RamDiskReset(0),RamDiskReset(8);
