// Adam/ABlkDev/ADskA.HC checks the two absolute masks before FilesFind.
// A new destination inside a matched directory is absent from that list.
Bool CTMFile(U8 *dir,U8 *name,U8 *data)
{
  U8 *path=MStrPrint("%s/%s",dir,name),*p=NULL;
  I64 size;
  Bool match=FALSE;
  // FileRead searches the parent directories after a miss.
  if (FileFind(path,,FUF_JUST_FILES)) {
    p=FileRead(path,&size);
    if (p && size==StrLen(data) && !MemCmp(p,data,size)) match=TRUE;
    Free(p);
  }
  Free(path);
  return match;
}

Bool CTMCase(I64 i,Bool fat)
{
  I64 letter=DrvNextFreeLet('A'),c=-1,got=0;
  static U8 count[12]={0,4,5,4,6,5,2,5,0,2,5,4};
  static U8 want[12]={1,0x17,0x1F,0x17,0x1F,0x17,0x1F,0x3F,1,0x23,0x1F,0x17};
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  U8 *saved=DirCur,*ram,*dst;
  U0 (*fmt)(U8,Bool);
  Bool old=Silent;
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) &&
      Fs->cur_dv->bd==bd && bd->type==BDT_RAM) {
    dv=Fs->cur_dv;
    if (fat) (*fmt)(letter,TRUE);
    if ((dv->fs_type==FSt_FAT32 && fat || dv->fs_type==FSt_REDSEA && !fat) &&
        DirMk("Src") && DirMk("Src/Sub")) {
      FileWrite("Src/One.TXT","abc",3);
      FileWrite("Src/Two.TMP","12",2);
      FileWrite("Src/Sub/Three.TXT","defg",4);
      dst="Src/Child";
      try {
        switch (i) {
          case 0: c=CopyTree("Src",dst); break;
          case 1: c=CopyTree("Src/*.TXT",dst,FALSE); break;
          case 2: c=CopyTree("Src/*",dst,FALSE); break;
          case 3: c=CopyTree("Src/*.TXT","Src/New/*.TXT",FALSE);
                  dst="Src/New"; break;
          case 4: c=CopyTree("/","Root"); dst="Root/Src"; break;
          case 5: c=CopyTree("/*.TXT","Root",FALSE); dst="Root/Src"; break;
          case 6: c=CopyTree("Src/*.TXT","Src",FALSE); dst="Src"; break;
          case 7: c=CopyTree("Src/*","Src/Sub",FALSE); dst="Src/Sub"; break;
          case 8: c=CopyTree("Src/../Src/.",dst); break;
          case 9: c=CopyTree("Src/Sub","Src/Sub2"); dst="Src/Sub2"; break;
          case 10: c=CopyTree("Src/*.TXT;*.TMP","Src/Copy",FALSE); dst="Src/Copy"; break;
          case 11: c=CopyTree("Src/*.TXT","Else",FALSE); dst="Else"; break;
        }
      } catch {
        Fs->catch_except=TRUE;
        c=-1;
      }
      if (dv==Fs->cur_dv && !StrCmp(Fs->cur_dir,"/")) got|=1;
      Cd("/");
      if (IsDir(dst)) {
        got|=2;
        if (CTMFile(dst,"One.TXT","abc")) got|=4;
        if (CTMFile(dst,"Two.TMP","12")) got|=8;
        if (CTMFile(dst,"Sub/Three.TXT","defg")) got|=16;
        if (CTMFile(dst,"Three.TXT","defg")) got|=32;
      }
    }
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  Silent(old);
  return c==count[i] && got==want[i];
}

I64 CTMMasks(Bool fat)
{
  I64 bits=0,i;
  for (i=0;i<12;i++)
    if (CTMCase(i,fat))
      bits|=1<<i;
  return bits;
}
"Copy masks %X %X DONE\n",CTMMasks(FALSE),CTMMasks(TRUE);
