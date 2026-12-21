// Directory allocation on a write-protected RAM drive and ATA snapshot.
I64 MakeDirProtectRun(CDrv *dv)
{
  CBlkDev *bd=dv->bd;
  CDirContext *ctx;
  Bool (*mk)(CDrv *,U8 *,U8 *,I64),was_silent;
  I64 i,j,flags=bd->flags,err,bits=0,changed;
  U8 *saved=DirCur,*parent,*child,*path,*tree,*sub;
  U32 sector[128],delta;
  parent=MStrPrint("%c:/MKTEST",dv->drv_let);
  child=MStrPrint("%s/NEW",parent);
  path=MStrPrint("%s/DATA",child);
  tree=MStrPrint("%c:/MKSRC",dv->drv_let);
  sub=MStrPrint("%s/NEW",tree);
  if (dv->fs_type==FSt_FAT32)
    mk=&FAT32MkDir;
  else
    mk=&RedSeaMkDir;
  if (FileFind(parent) || FileFind(tree)) goto done;
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE);
  if (!DirMk(parent) || !DirMk(tree) || !DirMk(sub)) goto done;
  bd->flags|=BDF_READ_ONLY;
  if (!DirMk(parent) && !dv->fat_blk_dirty) bits|=1;
  for (i=0;i<8;i++) {
    err=0;
    was_silent=Silent(TRUE);
    try {
      switch (i) {
        case 0: DirMk(child); break;
        case 1: Cd(child,TRUE); break;
        case 2:
          ctx=DirContextNew(path,FALSE,TRUE);
          DirContextDel(ctx);
          break;
        case 3: FileWrite(path,"abc",3); break;
        case 4: CopyTree(tree,child); break;
        case 5: CopyTree(tree,parent); break;
        case 6:
          Cd(parent);
          (*mk)(dv,Fs->cur_dir,"NEW",0);
          break;
        case 7:
          if (dv->fs_type==FSt_FAT32)
            DirMk(child,63);
          else
            DirMk(child,6);
          break;
      }
    } catch {
      err=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    Silent(was_silent);
    if (err=='BlkDev') bits|=2<<i;
    if (Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/MKTEST") &&
        !dv->owning_task && !bd->owning_task) bits|=512<<i;
    if (dv->fat_blk_dirty&1 &&
        BlkRead(dv,sector,dv->fat1+dv->cur_fat_blk_num,1)) {
      changed=0;
      for (j=0;j<128;j++) {
        if (dv->fs_type==FSt_FAT32)
          changed+=sector[j]!=dv->cur_fat_blk[j];
        else {
          delta=sector[j]^dv->cur_fat_blk[j];
          while (delta) {
            delta&=delta-1;
            changed++;
          }
        }
      }
      if (changed==1+(i==7)) bits|=0x20000<<i;
      MemCpy(dv->cur_fat_blk,sector,BLK_SIZE);
      dv->fat_blk_dirty&=~1;
    }
    Cd(saved);
  }
  bd->flags&=~BDF_READ_ONLY;
  if (!FileFind(child) && IsDir(sub) && DirMk(child) && IsDir(child)) bits|=0x2000000;
  Del(child,,TRUE,FALSE);
  Del(sub,,TRUE,FALSE);
  Del(parent,,TRUE,FALSE);
  Del(tree,,TRUE,FALSE);
done:
  bd->flags=flags;
  Cd(saved);
  Free(sub);
  Free(tree);
  Free(path);
  Free(child);
  Free(parent);
  Free(saved);
  return bits;
}

U0 MakeDirProtectProbe()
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
    ram=MakeDirProtectRun(b);
  if (c && c->bd->type==BDT_ATA && c->fs_type==FSt_FAT32 &&
      c->spc==2 && c->drv_offset==2048 && c->size==132130)
    fat=MakeDirProtectRun(c);
  "MakeDir protect %X %X DONE\n",ram,fat;
}
MakeDirProtectProbe;
