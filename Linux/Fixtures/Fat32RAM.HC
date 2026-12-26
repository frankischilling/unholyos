// Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC and DskFmt.HC.
// Only format the new RAM disk. No hardware partition is needed.
I64 Fat32RAM(I64 offset_blks)
{
  I64 letter=DrvNextFreeLet('A'),bits=0,c,i,n;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CFAT32Boot *br;
  U32 *fat;
  U8 *saved=DirCur,*ram,*buf=CAlloc(4*BLK_SIZE),*read;
  CFile *file;
  U0 (*fmt)(U8,Bool),(*init)(CDrv *);
  fmt=&FAT32Fmt;
  init=&FAT32Init;
  bd->max_blk=1023+offset_blks;
  bd->drv_offset=offset_blks;
  bd->RAM_dsk=CAlloc((1024+offset_blks)*BLK_SIZE);
  bd->RAM_dsk[0]=0xC3;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    ram=bd->RAM_dsk+offset_blks*BLK_SIZE;
    if (dv->bd==bd && bd->type==BDT_RAM && dv->fs_type==FSt_REDSEA) {
      bits|=1;
      ram[54*BLK_SIZE]=0xA5;
      ram[1024*BLK_SIZE-1]=0x5A;
      (*fmt)(letter,TRUE);
      br=ram;
      if (br->signature==0xAA55 && br->bytes_per_sect==BLK_SIZE &&
          br->sects==1024 && br->sects_per_fat==9 && br->copies_of_fat==2 &&
          ram[54*BLK_SIZE]==0xA5 && ram[1024*BLK_SIZE-1]==0x5A)
        bits|=2;
      if (dv->fs_type==FSt_FAT32 && dv->drv_offset==offset_blks &&
          dv->fat1==32+offset_blks && dv->fat2==41+offset_blks &&
          dv->root_clus==2 && dv->data_area==48+offset_blks && dv->spc==1)
        bits|=4;
      if (dv->fs_type==FSt_FAT32) {
        fat=ram+32*BLK_SIZE;
        if (!fat[0] && fat[1]==0xFFFFFFF && fat[2]==0xFFFFFFF && !fat[3] &&
            !MemCmp(fat,ram+41*BLK_SIZE,9*BLK_SIZE))
          bits|=8;
        if (dv->fis && dv->fis->free_clus==0xFFFFFFFF &&
            dv->fis->most_recently_alloced==2 && !MemCmp(dv->fis,ram+BLK_SIZE,BLK_SIZE))
          bits|=16;
        for (i=0;i<4*BLK_SIZE;i++) buf[i]=i*71+(i>>3);
        if (FileWrite("HELLO.TXT",buf,5)==3 && DirMk("DIR") &&
            FileWrite("DIR/MULTI.BIN",buf,721)==5) bits|=32;
        read=FileRead("DIR/MULTI.BIN",&n);
        if (read && n==721 && !MemCmp(read,buf,n) && !read[n]) bits|=64;
        Free(read);
        if (Del("DIR/MULTI.BIN")==1 && !FileFind("DIR/MULTI.BIN") &&
            dv->fis->most_recently_alloced==6) bits|=128;
        file=FOpen("FIXED.BIN.C","wc",4);
        if (file) {
          if (FSize(file)==2048 && file->flags&FF_CONTIGUOUS &&
              FBlkWrite(file,buf,0,4)) bits|=256;
          FClose(file);
        }
        c=ClusAlloc(dv,0,134,TRUE);
        if (c>2 && c<800) {
          if (ClusNumNext(dv,c,133)==c+133 &&
              !MemCmp(fat,ram+41*BLK_SIZE,9*BLK_SIZE)) bits|=512;
          FAT32FreeClus(dv,c);
          if (!fat[c] && !fat[c+133] && !MemCmp(fat,ram+41*BLK_SIZE,9*BLK_SIZE))
            bits|=1024;
        }
        (*init)(dv);
        read=FileRead("FIXED.BIN.C",&n);
        if (read && n==2048 && !MemCmp(read,buf,n)) bits|=2048;
        Free(read);
        (*fmt)(letter,FALSE);
        if (!ram[54*BLK_SIZE] && !ram[1024*BLK_SIZE-1] &&
            !FileFind("HELLO.TXT") && !FileFind("FIXED.BIN.C")) bits|=4096;
        if (!dv->owning_task && !bd->owning_task && !dv->fat_blk_dirty &&
            dv->fis && dv->fis->most_recently_alloced==2) bits|=8192;
        Fmt(letter,TRUE,FALSE,FSt_FAT32);
        if (dv->fs_type==FSt_REDSEA && FileWrite("HELLO.TXT",buf,5)) bits|=16384;
      }
    }
    Cd(saved);
    BlkDevDel(bd);
    ram-=offset_blks*BLK_SIZE;
    if (offset_blks && *ram!=0xC3) bits=0;
    Free(ram);
    if (!Let2Drv(letter,FALSE) && !bd->bd_signature) bits|=32768;
  }
  Free(saved);
  Free(buf);
  return bits;
}

"FAT32 RAM %X %X DONE\n",Fat32RAM(0),Fat32RAM(3);
