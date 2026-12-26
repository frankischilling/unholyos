// Terry A. Davis's Kernel/BlkDev/DskBlkDev.HC, BlkDevInit and BlkDevDel.
U0 RamDiskLifetime()
{
  I64 letter=DrvNextFreeLet('A'),bits=0,max_blk,size;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *saved=DirCur,*buf,*fresh,*data,*name="Retain.BIN";
  bd->max_blk=255;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    buf=bd->RAM_dsk;
    max_blk=bd->max_blk;
    if (FileWrite(name,"Adam",5)) bits|=1;
    Cd(saved);
    BlkDevDel(bd);
    if (!bd->bd_signature && !Let2Drv(letter,FALSE)) bits|=2;
    bd=BlkDevNextFreeSlot(letter,BDT_RAM);
    bd->max_blk=255;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
      fresh=bd->RAM_dsk;
      if (buf!=fresh && !FileFind(name)) bits|=4;
      Cd(saved);
      BlkDevDel(bd);
      bd=BlkDevNextFreeSlot(letter,BDT_RAM);
      bd->RAM_dsk=buf;
      bd->max_blk=max_blk;
      if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
        data=FileRead(name,&size);
        if (data && size==5 && !StrCmp(data,"Adam")) bits|=8;
        Free(data);
        Cd(saved);
        BlkDevDel(bd);
      }
      Free(fresh);
    }
    Free(buf);
  }
  Free(saved);
  "RAM disk lifetime %X DONE\n",bits;
}

RamDiskLifetime;
