// Measure the same FAT32 write, read, comparison and delete in both
// VMware guests. Formatting and data generation are outside the timer.
U0 Fat32Time()
{
  I64 size,i,j,t,n,letter=DrvNextFreeLet('A');
  U8 *saved=DirCur,*temp,*buf=CAlloc(128*BLK_SIZE),*ram;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U0 (*fmt)(U8,Bool);
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  ram=bd->RAM_dsk=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter) ||
      Fs->cur_dv->bd!=bd || bd->type!=BDT_RAM)
    throw('Drv');
  (*fmt)(letter,TRUE);
  if (Fs->cur_dv->fs_type!=FSt_FAT32) throw('Drv');
  for (size=4096;size<=65536;size<<=4) {
    for (i=0;i<size;i++) buf[i]=i*73+(i>>7);
    for (i=0;i<9;i++) {
      t=GetTSC;
      for (j=0;j<16;j++) {
        if (!FileWrite("TIME.BIN",buf,size)) throw('File');
        temp=FileRead("TIME.BIN",&n);
        if (!temp || n!=size || MemCmp(temp,buf,size)) throw('File');
        Free(temp);
        if (Del("TIME.BIN",,,FALSE)!=1) throw('File');
      }
      t=GetTSC-t;
      "RAM clocks %d %d %d\n",size,i,t;
    }
  }
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  Free(buf);
  "FAT32 timing DONE\n";
}

Fat32Time;
