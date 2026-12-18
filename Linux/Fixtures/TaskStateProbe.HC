// Task queue and random state from Terry A. Davis's Sched.HC, KTask.HC and KMathB.HC.
U0 TaskStateRun()
{
  CTask *head=CAlloc(sizeof(CTask)),*task=CAlloc(sizeof(CTask));
  I64 checks=0,save=Fs->rand_seed;
  U8 byte=0x41;
  Bool pending,fixed=Bt(&Fs->task_flags,TASKf_NONTIMER_RAND);
  F64 r;

  head->next_task=head->last_task=head;
  Bts(&task->display_flags,DISPLAYf_SHOW);
  PUSHFD
  CLI
  pending=LBtr(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0);
  TaskQueIns(task,head);
  if (task->next_task==head && task->last_task==head &&
      head->next_task==task && head->last_task==task)
    checks|=1;
  if (!LBtr(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0))
    checks|=2;
  TaskQueRem(task);
  if (head->next_task==head && head->last_task==head)
    checks|=4;
  if (!LBtr(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0))
    checks|=8;
  TaskDerivedValsUpdate(Fs,FALSE);
  if (!LBtr(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0))
    checks|=16;
  TaskDerivedValsUpdate(Fs,TRUE);
  if (LBtr(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0))
    checks|=32;
  if (pending)
    LBts(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0);
  POPFD

  if (Seed(7,task)==7 && task->rand_seed==7 &&
      Bt(&task->task_flags,TASKf_NONTIMER_RAND) && Fs->rand_seed==save)
    checks|=64;
  if (Seed(0,task)==task->rand_seed && !Bt(&task->task_flags,TASKf_NONTIMER_RAND))
    checks|=128;
  if (Seed(3)==3 && RandI16==-298 && RandU16==0xAA08)
    checks|=256;
  if (RandI32==-2115396779 && RandU32==0xE83D7A67)
    checks|=512;
  if (RandI64==0xA4548DA3F754F675 && RandU64==0xAEDEBD333B572C14)
    checks|=1024;
  r=Rand;
  if (r(U64)==0x3FEE113123F8A789 && Fs->rand_seed==0xFC226247F14F1222)
    checks|=2048;
  Fs->rand_seed=save;
  if (!fixed)
    LBtr(&Fs->task_flags,TASKf_NONTIMER_RAND);
  if (!Fs->bpt_lst) {
    BptS(&byte,,FALSE);
    Sleep(2);
    if (byte==0xCC && BptR(&byte) && byte==0x41)
      checks|=4096;
    B2;
  }
  Free(task);
  Free(head);
  "Task state %X DONE\n",checks;
}
