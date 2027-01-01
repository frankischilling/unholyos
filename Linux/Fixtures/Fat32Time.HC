// Isolate the timestamp read from the two FClose calls in each pair.
U0 FileClockTime()
{
  I64 i,j,t;
  for (i=0;i<9;i++) {
    t=GetTSC;
    for (j=0;j<32;j++)
      Now;
    t=GetTSC-t;
    "File clocks %d %d\n",i,t;
  }
}

// Replace an existing eight-block file and reopen it for update. The
// second open must keep the chain despite the larger requested length.
U0 StreamOpenTime(U8 *fs)
{
  I64 i,j,t,c;
  CFile *f=FOpen("STREAM.BIN","w",8);
  if (!f) throw('File');
  FClose(f);
  for (i=0;i<9;i++) {
    t=GetTSC;
    for (j=0;j<32;j++) {
      f=FOpen("STREAM.BIN","w",8);
      if (!f || f->de.size!=8*BLK_SIZE) throw('File');
      c=f->de.clus;
      FClose(f);
      f=FOpen("STREAM.BIN","w+",16);
      if (!f || f->de.size!=8*BLK_SIZE || f->de.clus!=c) throw('File');
      FClose(f);
    }
    t=GetTSC-t;
    "Open clocks %s %d %d\n",fs,i,t;
  }
  if (Del("STREAM.BIN",,,FALSE)!=1) throw('File');
}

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
  if (Fs->cur_dv->fs_type!=FSt_REDSEA) throw('Drv');
  FileClockTime;
  StreamOpenTime("RedSea");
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
  StreamOpenTime("FAT32");
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  Free(buf);
  "FAT32 timing DONE\n";
}

Fat32Time;
