CTask *wait_slot;
I64 wait_phase;

U0 WaitPublisher(U8 *)
{
  wait_slot=Fs;
  while (wait_phase<1)
    Yield;
  wait_slot=Fs->parent_task;
  while (wait_phase<2)
    Yield;
  wait_slot=NULL;
  while (wait_phase<3)
    Yield;
}

U0 TaskWaitProbe()
{
  CTask *child,*term;
  I64 num,res=0;
  wait_phase=0;
  wait_slot=NULL;
  DeathWait(&wait_slot,TRUE);
  child=Spawn(&WaitPublisher,,,Gs->num,Fs);
  num=BirthWait(&wait_slot);
  if (num==child->task_num && child==wait_slot) res|=1;
  wait_phase=1;
  if (BirthWait(&wait_slot,num)==Fs->task_num && wait_slot==Fs) res|=2;
  wait_phase=2;
  DeathWait(&wait_slot);
  if (!wait_slot && TaskValidate(child)) res|=4;
  wait_phase=3;
  DeathWait(&child);
  if (!TaskValidate(child)) res|=8;
  term=User;
  if (TaskValidate(term)) {
    DeathWait(&term,TRUE);
    if (!TaskValidate(term)) res|=16;
  }
  "Task waits %X DONE\n",res;
}

TaskWaitProbe;
