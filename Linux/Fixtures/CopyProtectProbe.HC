// Protected copy destinations in Terry A. Davis's DskCopy.HC and ADskA.HC.
I64 CopyProtectRun(CDrv *dv)
{
  CBlkDev *bd=dv->bd;
  U8 *saved=DirCur,*dir,*tree,*src,*dst,*empty,*fresh,*data;
  I64 i,err,flags=bd->flags,bits=0,size;
  U32 sector[128];
  dir=MStrPrint("%c:/CTODIR",dv->drv_let);
  tree=MStrPrint("%c:/CFROM",dv->drv_let);
  src=MStrPrint("%s/A.BIN",tree);
  dst=MStrPrint("%s/A.BIN",dir);
  empty=MStrPrint("%c:/CEMPTY.BIN",dv->drv_let);
  fresh=MStrPrint("%s/NEW.BIN",dir);
  if (FileFind(dir) || FileFind(tree) || FileFind(empty)) goto done;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE);
  if (!DirMk(dir) || !DirMk(tree) || !FileWrite(src,"abc",3) ||
      !FileWrite(dst,"old",3)) goto done;
  FileWrite(empty,"",0);
  if (!FileFind(empty)) goto done;
  bd->flags|=BDF_READ_ONLY;
  if (!CopySingle(src,src) && !FileFind(fresh)) bits|=1;
  for (i=0;i<6;i++) {
    err=0;
    try {
      switch (i) {
        case 0: CopySingle(src,dst); break;
        case 1: CopySingle(empty,fresh); break;
        case 2: Copy(src,dir); break;
        case 3: Move(src,dst); break;
        case 4: CopyTree(tree,dir); break;
        case 5: CopySingle(src,fresh); break;
      }
    } catch {
      err=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (err=='BlkDev') bits|=2<<i;
    if (Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/CTODIR") &&
        !dv->owning_task && !bd->owning_task) bits|=128<<i;
    Cd(saved);
  }
  // Discard only the pending allocation from the last protected open.
  if (dv->fat_blk_dirty&1 &&
      BlkRead(dv,sector,dv->fat1+dv->cur_fat_blk_num,1)) {
    if (MemCmp(sector,dv->cur_fat_blk,BLK_SIZE)) bits|=8192;
    MemCpy(dv->cur_fat_blk,sector,BLK_SIZE);
    dv->fat_blk_dirty&=~1;
  }
  bd->flags&=~BDF_READ_ONLY;
  data=FileRead(dst,&size);
  if (data && size==3 && !MemCmp(data,"old",3) && !FileFind(fresh)) bits|=16384;
  Free(data);
  data=FileRead(src,&size);
  if (data && size==3 && !MemCmp(data,"abc",3)) bits|=32768;
  Free(data);
  if (Copy(src,dir)) {
    data=FileRead(dst,&size);
    if (data && size==3 && !MemCmp(data,"abc",3)) bits|=65536;
    Free(data);
  }
  Del(empty,,,FALSE);
  Del(src,,,FALSE);
  Del(dst,,,FALSE);
  Del(dir,,TRUE,FALSE);
  Del(tree,,TRUE,FALSE);
done:
  bd->flags=flags;
  Cd(saved);
  Free(fresh);
  Free(empty);
  Free(dst);
  Free(src);
  Free(tree);
  Free(dir);
  Free(saved);
  return bits;
}

U0 CopyProtectProbe()
{
  CDrv *b=Let2Drv('B',FALSE),*c=Let2Drv('C',FALSE);
  CBlkDev *bd;
  I64 ram=0,fat=0;
  if (!b) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    b=Let2Drv('B',FALSE);
  }
  if (!c) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    c=Let2Drv('C',FALSE);
  }
  if (b && b->bd->type==BDT_RAM && b->fs_type==FSt_REDSEA)
    ram=CopyProtectRun(b);
  if (c && c->bd->type==BDT_ATA && c->fs_type==FSt_FAT32 &&
      c->spc==2 && c->drv_offset==2048 && c->size==132130)
    fat=CopyProtectRun(c);
  "Copy protect %X %X DONE\n",ram,fat;
}
CopyProtectProbe;
