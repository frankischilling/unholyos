// Check the eight saved callers after a protected write in ADskA.HC.
// Each request has a private RAM disk and a fresh allocation table.
Bool TreeSites(I64 mode,Bool fat,Bool *frames)
{
  I64 i,n=0,off,*bp=Fs->except_rbp;
  U8 *site[TASK_EXCEPT_CALLERS];
  CHash *sym;
  site[n++]="BlkWrite";
  if (mode==5 || mode==6) {
    site[n++]="DrvFATBlkClean";
    if (fat) site[n++]="FAT32AllocClus"; else site[n++]="RedSeaAllocClus";
    site[n++]="ClusAlloc";
    if (mode==5) {
      if (fat) site[n++]="FAT32FileWrite"; else site[n++]="RedSeaFileWrite";
      site[n++]="FileWrite";
      site[n++]="CopySingleZ";
    } else
      site[n++]="FOpen";
  } else {
    if (fat) site[n++]="FAT32FilesDel"; else site[n++]="RedSeaFilesDel";
    site[n++]="Del";
    site[n++]="FOpen";
  }
  site[n++]="CopySingle";
  if (mode==3 || mode==4 || mode==7) {
    site[n++]="CopyTree2";
    if (mode!=3) site[n++]="CopyTree2";
    site[n++]="CopyTree";
  } else if (mode!=5) {
    site[n++]="Copy";
    if (mode==1 || mode==6) site[n++]="Move";
  }
  if (n<TASK_EXCEPT_CALLERS) site[n++]="TreeFail";
  *frames=TRUE;
  for (i=0;i<n;i++) {
    if (!Fs->except_callers[i]) return FALSE;
    sym=FunSegFind(Fs->except_callers[i],&off);
    if (!sym || off<=0 || !sym->str || StrCmp(sym->str,site[i]))
      return FALSE;
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) {
      *frames=FALSE;
      bp=NULL;
    } else
      bp=*bp;
  }
  return TRUE;
}

I64 TreeFail(CDrv *dv,I64 mode,Bool fat)
{
  I64 tag=0,flags=dv->bd->flags,bits=0;
  Bool frames=FALSE;
  U8 *data,*here=DirCur;
  I64 size;
  DirMk("From");
  DirMk("To");
  DirMk("From/Sub");
  DirMk("To/Sub");
  FileWrite("From/F.BIN","new",3);
  FileWrite("To/F.BIN","old",3);
  FileWrite("From/Sub/A.BIN","new",3);
  FileWrite("To/Sub/A.BIN","old",3);
  dv->bd->flags|=BDF_READ_ONLY;
  try {
    switch (mode) {
      case 0: Copy("From/F.BIN","To/F.BIN"); break;
      case 1: Move("From/F.BIN","To/F.BIN"); break;
      case 2: Copy("From/*.BIN","To"); break;
      case 3: CopyTree("From/Sub","To/Sub"); break;
      case 4: CopyTree("From/*.BIN","To",FALSE); break;
      case 5: Copy("From/F.BIN","To/New.BIN.Z"); break;
      case 6: Move("From/F.BIN","To/New.BIN"); break;
      case 7: CopyTree("From","To"); break;
    }
  } catch {
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
    if (TreeSites(mode,fat,&frames)) bits|=16;
    if (frames) bits|=32;
    if (Fs->cur_dv==dv) {
      if (mode==3 || mode==4 || mode==7) {
        if (!StrCmp(Fs->cur_dir,"/To/Sub")) bits|=64;
      } else if (!StrCmp(Fs->cur_dir,"/To")) bits|=64;
    }
  }
  dv->bd->flags=flags;
  // A failed preallocation leaves an edit in the selected FAT sector.
  if (dv->fat_blk_dirty&1) {
    BlkRead(dv,dv->cur_fat_blk,dv->fat1+dv->cur_fat_blk_num,1);
    dv->fat_blk_dirty&=~1;
  }
  if (tag=='BlkDev') bits|=1;
  if (!dv->owning_task && !dv->bd->owning_task) bits|=2;
  Cd(here);
  Free(here);
  data=FileRead("To/F.BIN",&size);
  if (data && size==3 && !MemCmp(data,"old",3)) bits|=4;
  Free(data);
  if (FileFind("From/F.BIN") && !FileFind("To/New.BIN") && !FileFind("To/New.BIN.Z"))
    bits|=8;
  data=FileRead("To/Sub/A.BIN",&size);
  if (data && size==3 && !MemCmp(data,"old",3)) bits|=128;
  Free(data);
  return bits;
}

I64 TreeCases(Bool fat)
{
  I64 i,j,letter=DrvNextFreeLet('A'),bits=0;
  CBlkDev *bd;
  U0 (*fmt)(U8,Bool);
  U8 *saved=DirCur,*ram;
  fmt=&FAT32Fmt;
  for (i=0;i<8;i++) {
    bd=BlkDevNextFreeSlot(letter,BDT_RAM);
    bd->max_blk=1023;
    bd->RAM_dsk=CAlloc(1024*BLK_SIZE);
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
    ram=bd->RAM_dsk;
    if (fat) (*fmt)(letter,TRUE);
    j=TreeFail(Fs->cur_dv,i,fat);
    bits|=j<<(i*8);
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  return bits;
}

// Keep the root and its first file in sector zero of FAT1. A second
// file spans two sectors, so checking the first file visits another link.
I64 TreeCache(I64 mode)
{
  I64 letter=DrvNextFreeLet('A'),bits=0,blk;
  U8 *saved=DirCur,*ram;
  U32 *table,*edit,sector[128];
  CCacheBlk *hit;
  CCacheBlk *(*find)(CDrv *dv,I64 blk);
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CFile *f;
  CDirEntry d;
  U0 (*fmt)(U8,Bool),(*init)(I64 size);
  Bool temporary=!blkdev.cache_base;
  fmt=&FAT32Fmt;
  init=&DskCacheInit;
  find=&DskCacheFind;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM) throw('Drv');
  (*fmt)(letter,TRUE);
  if (temporary) (*init)(0x4000);
  bd->flags|=BDF_READ_CACHE;
  f=FOpen("SMALL.BIN","w",1);
  if (!f || f->de.clus!=3) throw('File');
  FClose(f);
  f=FOpen("LARGE.BIN","w",132);
  if (!f || f->de.clus!=4) throw('File');
  FClose(f);
  blk=dv->fat1+1;
  table=ram+blk*BLK_SIZE;
  BlkRead(dv,sector,blk,1);
  hit=(*find)(dv,blk);
  if (!hit || table[0]!=129 || MemCmp(table,sector,BLK_SIZE)) throw('File');
  if (!FileFind("SMALL.BIN",&d)) throw('File');
  if (mode==0) {
    // Only the live cache has the unaltered link.
    edit=table;
    *edit=0;
  } else if (mode==1) {
    // Only the RAM disk has it. Ignore the disabled cache.
    edit=&hit->body;
    *edit=0;
    bd->flags&=~BDF_READ_CACHE;
  } else {
    DskCacheInvalidate(dv);
    edit=NULL;
  }
  d.size=333;
  DirNew(dv,"/",&d,FALSE);
  Free(d.full_name);
  if (dv->cur_fat_blk_num==0 && !(dv->fat_blk_dirty&1)) bits|=1;
  if (edit) {
    if (!*edit && (*find)(dv,blk)==hit) bits|=2;
    *edit=129;
  } else if (!(*find)(dv,blk))
    bits|=2;
  if (FileFind("SMALL.BIN",&d)) {
    if (d.size==333 && d.clus==3) bits|=4;
    Free(d.full_name);
  }
  if (FileFind("LARGE.BIN",&d)) {
    if (d.size==132*BLK_SIZE && d.clus==4) bits|=8;
    Free(d.full_name);
  }
  bd->flags|=BDF_READ_CACHE;
  DskCacheInvalidate(dv);
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  if (temporary) (*init)(0);
  return bits;
}

"Tree calls %X %X %X%X%X DONE\n",TreeCases(FALSE),TreeCases(TRUE),
      TreeCache(0),TreeCache(1),TreeCache(2);
