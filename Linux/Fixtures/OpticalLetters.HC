// Mount one disc under three letters, then read it through all three
// while four image drives are open on the first letter.
U0 OpticalLetters()
{
  CBlkDev *dvd=Let2BlkDev('T'),*bd;
  U8 path[STR_LEN],*image,*copy,*file,*save=DirCur;
  I64 i,letter,size,len,res=0;
  for (letter='U';letter<='V';letter++) {
    bd=BlkDevNextFreeSlot(letter,BDT_ATAPI);
    bd->base0=dvd->base0;
    bd->base1=dvd->base1;
    bd->unit=dvd->unit;
    if (BlkDevAdd(bd,,FALSE,FALSE)==1 && Let2BlkDev(letter)==bd &&
        bd->lock_fwding==dvd && !(bd->flags&BDF_INITIALIZED))
      res|=1<<(letter-'U');
  }
  image=FileRead("T:/Embedded.ISO.C",&size);
  for (i=0;i<4;i++) {
    letter=MountFile("T:/Embedded.ISO.C");
    if (letter=='M'+i && !DrvIsWritable(letter,FALSE)) res|=4<<i;
  }
  for (letter='U';letter<='V';letter++) {
    if (letter=='V') DskChg(letter);
    StrPrint(path,"%C:/Embedded.ISO.C",letter);
    copy=FileRead(path,&len);
    if (image && copy && size>0 && len==size && !MemCmp(image,copy,len))
      res|=64<<(letter-'U');
    Free(copy);
  }
  Cd(save);
  for (letter='P';letter>='M';letter--) {
    StrPrint(path,"%C:/FileBackedRedSeaProbe.HC",letter);
    file=FileRead(path,&len);
    if (file && len>0) res|=256<<(letter-'M');
    Free(file);
    Unmount(letter);
  }
  Free(image);
  Free(save);
  "Optical letters %X DONE\n",res;
}

OpticalLetters;
