// Exercise the drive lock in Terry A. Davis's Kernel/BlkDev/DskStrB.HC.
I64 dir_lock_state,dir_lock_result;
Bool dir_lock_parent;

U0 DirectoryLockChild(U8 *arg)
{
  CDrv *dv=arg;
  dir_lock_state=1;
  if (dir_lock_parent)
    dir_lock_result=Name2ParentDirClus(dv,"/");
  else
    dir_lock_result=Name2DirClus(dv,"/");
  dir_lock_state=2;
}

Bool DirectoryLockWait(CDrv *dv,Bool parent)
{
  CTask *task;
  I64 i;
  Bool waited,released;
  dir_lock_state=dir_lock_result=0;
  dir_lock_parent=parent;
  if (!DrvLock(dv))
    return FALSE;
  task=Spawn(&DirectoryLockChild,dv,"Directory lock",,Fs);
  if (!task) {
    DrvUnlock(dv);
    return FALSE;
  }
  for (i=0;i<500 && !dir_lock_state;i++)
    Sleep(1);
  Sleep(1);
  waited=dir_lock_state==1 && dv->owning_task==Fs && dv->bd->owning_task==Fs;
  released=DrvUnlock(dv);
  for (i=0;i<500 && TaskValidate(task);i++)
    Sleep(1);
  if (TaskValidate(task)) {
    Kill(task);
    return FALSE;
  }
  return waited && released && dir_lock_state==2 && dir_lock_result==dv->root_clus &&
      !dv->owning_task && !dv->bd->owning_task;
}

Bool DirectoryLockRestore(CDrv *dv)
{
  U8 *saved=DirCur;
  CDirContext *context;
  Bool restored=FALSE;
  if (saved && DirMk("B:/DirLockRestore") && DirMk("B:/DirLockRestore/Leaf") &&
      Cd("B:/DirLockRestore/Leaf")) {
    context=DirContextNew("B:/",,,TRUE);
    if (context) {
      Del("B:/DirLockRestore/Leaf",,TRUE,FALSE);
      DirContextDel(context);
      restored=Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/DirLockRestore");
    }
    Cd(saved);
  }
  Free(saved);
  return restored;
}

U0 DirectoryLockProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 res=0;
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=127;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1)
      dv=Let2Drv('B',FALSE);
  }
  if (dv && dv->fs_type==FSt_REDSEA) {
    if (DirectoryLockWait(dv,FALSE)) res|=1;
    if (DirectoryLockWait(dv,TRUE)) res|=2;
    if (DrvLock(dv)) {
      if (Name2DirClus(dv,"/")==dv->root_clus &&
          Name2ParentDirClus(dv,"/")==dv->root_clus &&
          dv->owning_task==Fs && dv->bd->owning_task==Fs) res|=4;
      if (!Name2DirClus(dv,"/MissingDirLookup") &&
          dv->owning_task==Fs && dv->bd->owning_task==Fs) res|=8;
      if (DrvUnlock(dv) && !dv->owning_task && !dv->bd->owning_task) res|=16;
    }
    if (DirectoryLockRestore(dv)) res|=32;
  }
  "Directory lock %X\n",res;
}

DirectoryLockProbe;
