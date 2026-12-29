// Native guard for a damaged directory on a disposable RAM drive.
// The original readers do not stop when a child points back to an ancestor.
I64 WalkCycle(CDrv *dv,Bool fat)
{
  U8 *old=MAlloc(BLK_SIZE),*copy=MAlloc(BLK_SIZE);
  I64 i,base,blk,child,bits=0,rsp;
  CDirEntry *de,*tree=NULL;
  CFAT32DirEntry *slot;
  Bool noreg caught=FALSE;
  if (!DirMk("BASE") || !DirMk("BASE/SUB") || !DirMk("BASE/SUB/BACK"))
    throw('Setup');
  base=Name2DirClus(dv,"/BASE");
  child=Name2DirClus(dv,"/BASE/SUB/BACK");
  blk=Clus2Blk(dv,Name2DirClus(dv,"/BASE/SUB"));
  if (!BlkRead(dv,old,blk,1)) throw('Setup');
  MemCpy(copy,old,BLK_SIZE);
  if (fat) {
    slot=copy;
    for (i=0;i<BLK_SIZE/sizeof(CFAT32DirEntry);i++)
      if (slot[i].attr&RS_ATTR_DIR && slot[i].clus_lo==child &&
          !slot[i].clus_hi && !MemCmp(slot[i].name,"BACK ",5)) {
        slot[i].clus_lo=base;
        bits|=1;
        break;
      }
  } else {
    de=copy-offset(CDirEntry.start);
    for (i=0;i<BLK_SIZE/CDIR_SIZE;i++) {
      if (de->clus==child && !StrCmp(de->name,"BACK")) {
        de->clus=base;
        bits|=1;
        break;
      }
      de(U8 *)+=CDIR_SIZE;
    }
  }
  if (bits && BlkWrite(dv,copy,blk,1)) {
    rsp=GetRSP;
    try {
      tree=FilesFind("A:/BASE/*",FUF_RECURSE);
    } catch {
      caught=Fs->except_ch=='Drv';
      Fs->catch_except=TRUE;
    }
    if (caught && !tree && rsp==GetRSP && !StrCmp(Fs->cur_dir,"/BASE/SUB/BACK"))
      bits|=2;
    if (!dv->owning_task && !dv->bd->owning_task &&
        !dv->locked_flags && !dv->bd->locked_flags) bits|=4;
    DirTreeDel(tree);
    if (!BlkWrite(dv,old,blk,1) || !Cd("A:/")) throw('Restore');
    tree=FilesFind("A:/BASE/*",FUF_RECURSE);
    if (tree && !tree->next && tree->sub && !tree->sub->next &&
        tree->sub->parent==tree && tree->sub->clus==child && !tree->sub->sub)
      bits|=8;
    DirTreeDel(tree);
  }
  Free(old);
  Free(copy);
  return bits;
}

U0 DirectoryCycles()
{
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*data=CAlloc(2048*BLK_SIZE);
  U0 (*fmt)(U8,Bool);
  I64 red,fat;
  fmt=&FAT32Fmt;
  if (DrvNextFreeLet('A')!='A') throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  bd->RAM_dsk=data;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A')) throw('RAM');
  dv=Fs->cur_dv;
  red=WalkCycle(dv,FALSE);
  (*fmt)('A',TRUE);
  fat=WalkCycle(dv,TRUE);
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(data);
  "Directory cycles %X %X DONE\n",red,fat;
}

DirectoryCycles;
