// Terry A. Davis's DskFile.HC, FileSysRedSea.HC and FileSysFAT.HC.
// Check each failed allocation on its own disposable RAM disk.
I64 WholeFileFull(Bool fat,I64 method)
{
  I64 error=0,letter=DrvNextFreeLet('A'),attr=0,bits=0,n,i;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CHashGeneric *entry;
  U8 *saved=DirCur,*ram,*buf=CAlloc(2048*BLK_SIZE),*name,*p,*cwd="/TEST";
  U32 *table;
  U0 (*fmt)(U8,Bool);
  I64 (*put)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  fmt=&FAT32Fmt;
  if (fat) put=&FAT32FileWrite;
  else put=&RedSeaFileWrite;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM || dv->fs_type!=FSt_REDSEA) throw('Drv');
  if (fat) (*fmt)(letter,TRUE);
  DirMk("TEST");
  if (method==1) cwd="/";
  if (method==2) attr=RS_ATTR_CONTIGUOUS;
  if (method==3) attr=RS_ATTR_RESIDENT;
  name=FileNameAbs("TEST/OLD.BIN");
  // Resident writes pass their allocation to AMAllocIdent.
  MemCpy(buf,"old",4);
  if (FileWrite(name,buf,3,0,attr)==4) bits|=1;
  entry=HashFind(name,adam_task->hash_table,HTT_FILE);
  MemCpy(buf,"next",5);
  try {
    if (method==1)
      (*put)(dv,"/TEST","OLD.BIN",buf,1024*BLK_SIZE,Now,attr);
    else
      FileWrite(name,buf,2048*BLK_SIZE,0,attr);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (error=='Drv' && !StrCmp(Fs->cur_dir,cwd) && Fs->cur_dv==dv) bits|=2;
  if (!dv->owning_task && !bd->owning_task && !dv->fat_blk_dirty) bits|=4;
  if (!FileFind(name)) bits|=8;
  if (HashFind(name,adam_task->hash_table,HTT_FILE)==entry) {
    if (method==3) {
      p=FileRead(name,&n);
      if (entry && p && n==3 && !MemCmp(p,"old",4)) bits|=16;
      Free(p);
    } else if (!entry)
      bits|=16;
  }
  if (fat) {
    table=ram+32*BLK_SIZE;
    if (!MemCmp(table,ram+41*BLK_SIZE,9*BLK_SIZE) && !table[4] && !table[975]) {
      if (method==2) {
        for (i=5;i<=974 && !table[i];i++);
        if (i==975 && dv->fis->most_recently_alloced==3) bits|=32;
      } else {
        for (i=5;i<974 && table[i]==i+1;i++);
        if (i==974 && table[974]==4 && dv->fis->most_recently_alloced==4)
          bits|=32;
      }
    }
  } else if (dv->fs_type==FSt_REDSEA)
    bits|=32;
  if (FileWrite(name,buf,4)==4 && !HashFind(name,adam_task->hash_table,HTT_FILE))
    bits|=64;
  p=FileRead(name,&n);
  if (p && n==4 && !MemCmp(p,"next",5)) bits|=128;
  Free(p);
  Free(name);
  Free(buf);
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  return bits;
}

U0 WholeFileFullProbe()
{
  I64 i,redsea=0,fat=0;
  for (i=0;i<4;i++) {
    redsea=(redsea<<8)|WholeFileFull(FALSE,i);
    fat=(fat<<8)|WholeFileFull(TRUE,i);
  }
  "Whole file full %X %X DONE\n",redsea,fat;
}

WholeFileFullProbe;
