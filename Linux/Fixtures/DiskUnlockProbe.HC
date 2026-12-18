// Observe Kernel/BlkDev/DskDrv.HC and DskBlkDev.HC between their two yields.
I64 du_state,du_cpu;
CTask *du_owner;

U0 DUWatch(CDrv *dv)
{
  du_state=1;
  while (du_state==1) Yield;
  if (du_state==2) {
    if (dv->owning_task==du_owner && Bt(&dv->locked_flags,DVlf_LOCKED) &&
        !dv->bd->owning_task && !Bt(&dv->bd->locked_flags,BDlf_LOCKED))
      du_state=3;
    else
      du_state=-1;
  }
}

U0 DUContend(CDrv *dv)
{
  du_cpu=Gs->num;
  if (DrvUnlock(dv) || BlkDevUnlock(dv->bd)) {
    du_state=-1;
    return;
  }
  du_state=1;
  if (DrvLock(dv) && dv->owning_task==Fs && dv->bd->owning_task==Fs &&
      DrvUnlock(dv))
    du_state=2;
}

Bool DUTransfer(CDrv *dv)
{
  I64 i,cpu=(Gs->num+1)%mp_cnt;
  CTask *task;
  Bool waiting;
  du_state=0;
  du_cpu=-1;
  if (!DrvLock(dv)) return FALSE;
  task=Spawn(&DUContend,dv,"Drive waiter",cpu,Fs);
  for (i=0;task && !du_state && i<500;i++) Sleep(1);
  waiting=du_state==1 && dv->owning_task==Fs && dv->bd->owning_task==Fs;
  DrvUnlock(dv);
  for (i=0;task && TaskValidate(task) && i<500;i++) Sleep(1);
  return waiting && du_cpu==cpu && du_state==2 && !TaskValidate(task) &&
         !dv->owning_task && !dv->bd->owning_task;
}

I64 DUBlocks(CDrv *dv)
{
  CBlkDev *bd=dv->bd;
  I64 n,res=0;
  U8 buf[BLK_SIZE];
  U0 (*alloc)(CDrv *drive);
  U0 (*clean)(CDrv *drive,I64 copy);
  alloc=&DrvFATBlkAlloc;
  clean=&DrvFATBlkClean;
  MemSet(buf,0x64,BLK_SIZE);
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  if (BlkWrite(dv,buf,127,1) && Fs->swap_cnter==n+2) res|=1;
  n=Fs->swap_cnter;
  if (BlkRead(dv,buf,127,1) && Fs->swap_cnter==n+2) res|=2;
  n=Fs->swap_cnter;
  BlkWriteZero(dv,127,1);
  if (Fs->swap_cnter==n+3) res|=4;
  n=Fs->swap_cnter;
  if (BlkRead(dv,buf,127,0) && BlkWrite(dv,buf,127,-1) &&
      Fs->swap_cnter==n) res|=8;
  DrvLock(dv);
  n=Fs->swap_cnter;
  if (BlkRead(dv,buf,127,1) && !buf[0] && BlkWrite(dv,buf,127,1) &&
      Fs->swap_cnter==n && dv->owning_task==Fs && bd->owning_task==Fs)
    res|=16;
  DrvUnlock(dv);
  BlkDevLock(bd);
  n=Fs->swap_cnter;
  if (BlkRead(dv,buf,127,1) && Fs->swap_cnter==n+2 &&
      !bd->owning_task && !dv->owning_task) res|=32;
  BlkDevUnlock(bd);
  n=Fs->swap_cnter;
  try {
    BlkRead(dv,buf,dv->drv_offset+dv->size,1);
  } catch {
    // AdamLog can also schedule Adam while reporting the exception.
    if (Fs->except_ch=='Drv' && Fs->swap_cnter>=n+2 &&
        !dv->owning_task && !bd->owning_task) res|=64;
    Fs->catch_except=TRUE;
  }
  n=Fs->swap_cnter;
  (*alloc)(dv);
  if (Fs->swap_cnter==n+2) res|=128;
  n=Fs->swap_cnter;
  (*clean)(dv,3);
  if (Fs->swap_cnter==n) res|=256;
  LBts(&dv->fat_blk_dirty,0);
  n=Fs->swap_cnter;
  (*clean)(dv,3);
  if (Fs->swap_cnter==n+2 && !dv->fat_blk_dirty) res|=512;
  n=Fs->swap_cnter;
  if (ClusBlkRead(dv,buf,127,1)==128 && Fs->swap_cnter==n+2) res|=1024;
  n=Fs->swap_cnter;
  if (!ClusBlkWrite(dv,buf,127,1) && Fs->swap_cnter==n+2) res|=2048;
  POPFD
  return res;
}

// Two short allocation tables in unused blocks of the private RAM disk.
I64 DUMirror(CDrv *ram)
{
  CDrv local,*dv=&local;
  I64 n,bits=0,flags=ram->bd->flags;
  U0 (*alloc)(CDrv *drive);
  U0 (*clean)(CDrv *drive,I64 copy);
  U0 (*select)(CDrv *drive,I64 c,I64 copy);
  alloc=&DrvFATBlkAlloc;
  clean=&DrvFATBlkClean;
  select=&DrvFATBlkSet;
  MemCpy(dv,ram,sizeof(CDrv));
  dv->fs_type=FSt_FAT32;
  dv->fat1=140;
  dv->fat2=144;
  dv->spc=1;
  dv->data_area=146;
  dv->cur_fat_blk=NULL;
  dv->bd->flags&=~BDF_READ_CACHE;
  (*alloc)(dv);
  PUSHFD
  CLI
  dv->cur_fat_blk[5]=0x123;
  dv->fat_blk_dirty=1;
  n=Fs->swap_cnter;
  (*clean)(dv,3);
  if (Fs->swap_cnter==n+4 && !dv->fat_blk_dirty &&
      (ram->bd->RAM_dsk+140*BLK_SIZE)(U32 *)[5]==0x123 &&
      (ram->bd->RAM_dsk+144*BLK_SIZE)(U32 *)[5]==0x123)
    bits|=1;
  dv->fat_blk_dirty=1;
  n=Fs->swap_cnter;
  (*select)(dv,128,3);
  if (Fs->swap_cnter==n+6 && dv->cur_fat_blk_num==1) bits|=2;
  n=Fs->swap_cnter;
  (*select)(dv,129,3);
  if (Fs->swap_cnter==n) bits|=4;
  dv->fat_blk_dirty=1;
  n=Fs->swap_cnter;
  (*clean)(dv,0);
  if (Fs->swap_cnter==n+2 && dv->fat_blk_dirty) bits|=8;
  DrvLock(dv);
  n=Fs->swap_cnter;
  (*select)(dv,0,3);
  if (Fs->swap_cnter==n && dv->owning_task==Fs && dv->bd->owning_task==Fs &&
      !dv->fat_blk_dirty && !dv->cur_fat_blk_num && dv->cur_fat_blk[5]==0x123)
    bits|=16;
  DrvUnlock(dv);
  POPFD
  Free(dv->cur_fat_blk);
  ram->bd->flags=flags;
  return bits;
}

// TaskEnd must release the drive without waiting for the cache semaphore.
U0 DUExit(CDrv *dv)
{
  if (!DrvLock(dv)) return;
  du_state=1;
  while (du_state==1) Yield;
}

I64 DUReset(CDrv *dv)
{
  CBlkDev *bd=dv->bd;
  CTask *task;
  CCacheBlk *entry;
  CCacheBlk *(*find)(CDrv *drive,I64 block);
  U0 (*init)(I64 size);
  Bool temporary=!blkdev.cache_base;
  I64 n,bits=0,flags=bd->flags;
  U8 buf[BLK_SIZE];
  find=&DskCacheFind;
  init=&DskCacheInit;
  if (temporary) (*init)(0x4000);
  bd->flags|=BDF_READ_CACHE;
  MemSet(buf,0x52,BLK_SIZE);
  BlkWrite(dv,buf,127,1);
  du_state=0;
  task=Spawn(&DUExit,dv,"Exit with drive",Gs->num,Fs);
  for (n=0;task && !du_state && n<500;n++) Sleep(1);
  if (du_state==1) {
    while (LBts(&sys_semas[SEMA_DSK_CACHE],0)) Yield;
    du_state=2;
    for (n=0;dv->owning_task && n<10000;n++) Yield;
    if (!dv->owning_task && !bd->owning_task && !(bd->flags&BDF_INITIALIZED))
      bits|=1;
    entry=(*find)(dv,127);
    if (entry && entry->body[0]==0x52) bits|=2;
    LBtr(&sys_semas[SEMA_DSK_CACHE],0);
  }
  for (n=0;task && TaskValidate(task) && n<500;n++) Sleep(1);
  bd->RAM_dsk[127*BLK_SIZE]=0x29;
  if (BlkRead(dv,buf,127,1) && buf[0]==0x29 && bd->flags&BDF_INITIALIZED)
    bits|=4;
  DskCacheInvalidate(dv);
  bd->flags=flags;
  if (temporary) (*init)(0);
  return bits;
}

U0 DiskUnlockProbe()
{
  I64 bits=0,n,flags,blocks,mirror,rst;
  CBlkDev *bd;
  CDrv *dv;
  CTask *watch;
  if (Let2Drv('A',FALSE)) return;
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=511;
  BlkDevAdd(bd,,FALSE,TRUE);
  dv=Let2Drv('A');
  flags=bd->flags;
  du_owner=Fs;
  du_state=0;
  if (!DrvLock(dv)) return;
  watch=Spawn(&DUWatch,dv,"Unlock",Gs->num,Fs);
  for (n=0;watch && !du_state && n<500;n++) Sleep(1);
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  du_state=2;
  if (DrvUnlock(dv) && Fs->swap_cnter==n+2 &&
      !dv->owning_task && !bd->owning_task) bits|=1;
  if (du_state==3) bits|=2;
  n=Fs->swap_cnter;
  if (!DrvUnlock(dv) && !BlkDevUnlock(bd) && Fs->swap_cnter==n) bits|=4;
  DrvLock(dv);
  n=Fs->swap_cnter;
  DrvsRelease;
  if (Fs->swap_cnter==n+2 && !dv->owning_task && !bd->owning_task &&
      !(bd->flags&BDF_INITIALIZED)) bits|=8;
  bd->flags=flags;
  BlkDevLock(bd);
  n=Fs->swap_cnter;
  BlkDevsRelease;
  if (Fs->swap_cnter==n+1 && !bd->owning_task &&
      !(bd->flags&BDF_INITIALIZED)) bits|=16;
  bd->flags=flags;
  POPFD
  for (n=0;watch && TaskValidate(watch) && n<500;n++) Sleep(1);
  if (watch && TaskValidate(watch)) return;
  if (DUTransfer(dv)) bits|=32;
  blocks=DUBlocks(dv);
  mirror=DUMirror(dv);
  rst=DUReset(dv);
  BlkDevDel(bd);
  "Disk unlock %X %d/%d blocks %X mirror %X reset %X DONE\n",
      bits,du_cpu,mp_cnt,blocks,mirror,rst;
}

DiskUnlockProbe;
