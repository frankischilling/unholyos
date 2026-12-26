// Terry A. Davis's Kernel/BlkDev/DskCFile.HC and FileSysFAT.HC.
// A failed FAT allocation can leave linked clusters. Use a fresh RAM disk.
Bool StreamMissing(U8 *mode,I64 expected)
{
  CDoc *out=Fs->put_doc,*doc=DocNew;
  U8 *s,*p;
  I64 n=0;
  CFile *f;
  Bool raw=Raw(FALSE);
  Fs->put_doc=doc;
  f=FOpen("Missing/A.BIN",mode,1);
  Fs->put_doc=out;
  Raw(raw);
  s=DocSave(doc);
  p=s;
  while (p && (p=StrMatch("File not found: \"Missing\".",p))) {
    n++;
    p++;
  }
  Free(s);
  DocDel(doc);
  FClose(f);
  return !f && n==expected && !StrCmp(Fs->cur_dir,"/") && !IsSilent;
}

Bool StreamFull(U8 *path,U8 *mode,I64 expected='Drv')
{
  CFile *f=NULL;
  I64 error=0;
  CDrv *dv=Fs->cur_dv;
  Bool okay;
  U8 *cwd="/TEST";
  if (expected=='File') cwd="/";
  try {
    f=FOpen(path,mode,2048);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  FClose(f);
  okay=!f && error==expected && !StrCmp(Fs->cur_dir,cwd) &&
       !IsSilent && Fs->cur_dv==dv && !dv->owning_task && !dv->bd->owning_task;
  Cd("/");
  return okay && !FileFind(path);
}

I64 StreamOpenChecks(CDrv *dv,Bool fat,U8 *ram)
{
  CDirEntry de;
  CFile *f;
  U8 *first="TEST/FIRST.HC";
  U32 *table;
  I64 i,bits=0,short_error='Drv';
  if (fat) short_error='File';
  if (DirMk("TEST")) bits|=1;
  if (StreamMissing("w",2)) bits|=2;
  if (StreamMissing("w+",1)) bits|=4;
  if (StreamMissing("r",0)) bits|=8;
  f=FOpen("TEST/Long.Test.Filename01.bin","w+",1);
  if (f && f->de.clus==4 && !StrCmp(f->de.name,"Long.Test.Filename01.bin"))
    bits|=16;
  FClose(f);
  f=FOpen(first,"w",3);
  if (f && f->max_blk==2 && f->de.size==3*BLK_SIZE && f->de.clus==5 &&
      f->flags==(FF_WRITE|FF_NEEDS_WRITE|(!fat*FF_CONTIGUOUS)))
    bits|=32;
  if (FileFind(first,&de,FUF_JUST_FILES)) {
    if (de.clus==5 && de.size==3*BLK_SIZE && (de.datetime!=0)==fat &&
        de.attr==!fat*RS_ATTR_CONTIGUOUS)
      bits|=64;
    Free(de.full_name);
  }
  FClose(f);
  f=FOpen(first,"w+",2048);
  if (f && f->de.clus==5 && f->de.size==3*BLK_SIZE &&
      f->de.datetime && f->max_blk==2+fat*2045)
    bits|=128;
  FClose(f);
  // IsDotC requires a second dot. FAT rejects FULL.C before Cd.
  if (StreamFull("TEST/FULL.C","wc",short_error) &&
      StreamFull("TEST/FULL.BIN.C","wc") && FileFind(first))
    bits|=256;
  if (StreamFull(first,"w")) bits|=512;
  if (StreamFull("TEST/NEXT.BIN","w+")) bits|=1024;
  if (fat) {
    table=ram+32*BLK_SIZE;
    if (dv->fis->most_recently_alloced==7 && !dv->fat_blk_dirty &&
        !MemCmp(table,ram+41*BLK_SIZE,9*BLK_SIZE) && table[5]==6 &&
        table[6]==7 && !table[7] && table[974]==5 && !table[975]) {
      for (i=8;i<974 && table[i]==i+1;i++);
      if (i==974) bits|=2048;
    }
  } else if (!dv->fat_blk_dirty)
    bits|=2048;
  f=FOpen("TEST/REST.TXT","w",1);
  if (f && f->de.clus==5+fat*2 && f->de.size==BLK_SIZE && !f->max_blk)
    bits|=4096;
  FClose(f);
  return bits;
}

I64 StreamCopyFull(CDrv *dv)
{
  I64 bits=0,i,error;
  U8 *src="Source.BIN",*dst="TEST/Copy.BIN";
  CDirEntry de;
  CFile *f;
  if (!DirMk("TEST")) return 0;
  f=FOpen(src,"w",700);
  if (!f) return 0;
  FClose(f);
  if (!FileWrite(dst,"old",3) || !FileWrite("TEST/Move.BIN","old",3))
    return 0;
  for (i=0;i<2;i++) {
    if (i) dst="TEST/Move.BIN";
    error=0;
    try {
      if (i)
        Move(src,dst);
      else
        CopySingle(src,dst);
    } catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (error=='Drv' && !StrCmp(Fs->cur_dir,"/TEST") &&
        !dv->owning_task && !dv->bd->owning_task)
      bits|=1<<i;
    Cd("/");
    if (!FileFind(dst)) bits|=4<<i;
    if (FileFind(src,&de,FUF_JUST_FILES)) {
      if (de.size==700*BLK_SIZE) bits|=16<<i;
      Free(de.full_name);
    }
  }
  return bits;
}

I64 StreamOpenErrors(Bool fat,Bool copy)
{
  I64 letter=DrvNextFreeLet('A'),bits=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  U8 *saved=DirCur,*ram;
  U0 (*fmt)(U8,Bool);
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    if (dv->bd==bd && bd->type==BDT_RAM && dv->fs_type==FSt_REDSEA) {
      if (fat) (*fmt)(letter,TRUE);
      if (copy)
        bits=StreamCopyFull(dv);
      else
        bits=StreamOpenChecks(dv,fat,ram);
    }
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  return bits;
}

U0 StreamOpenFailureProbe()
{
  Bool silent=Silent(FALSE);
  I64 redsea=StreamOpenErrors(FALSE,FALSE),fat=StreamOpenErrors(TRUE,FALSE);
  I64 copy_redsea=StreamOpenErrors(FALSE,TRUE),copy_fat=StreamOpenErrors(TRUE,TRUE);
  Silent(silent);
  "Open failures %X %X %X %X DONE\n",redsea,fat,copy_redsea,copy_fat;
}
StreamOpenFailureProbe;
