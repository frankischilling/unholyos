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

U0 DiskUnlockProbe()
{
  I64 bits=0,n,flags;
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
  BlkDevDel(bd);
  "Disk unlock %X %d/%d DONE\n",bits,du_cpu,mp_cnt;
}

DiskUnlockProbe;
