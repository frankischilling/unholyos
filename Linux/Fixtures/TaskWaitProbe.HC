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

CTask *wait_frame_target;
Bool wait_frame_release;
I64 wait_frame_task_phase,wait_frame_job_phase,wait_frame_result;

U0 WaitFrameTarget(I64)
{
  while (!wait_frame_release)
    Yield;
  SrvTaskCont;
}

U0 WaitFrameTask(I64)
{
  wait_frame_task_phase=1;
  TaskWait(wait_frame_target);
  wait_frame_task_phase=2;
}

U0 WaitFrameJob(I64)
{
  CJob *job=TaskExe(wait_frame_target,Fs,"6*7;",0);
  wait_frame_job_phase=1;
  if (job)
    wait_frame_result=JobResGet(job);
  wait_frame_job_phase=2;
}

Bool WaitFrameSaved(CTask *task,U8 *ret)
{
  return TaskValidate(task) && task->rip==ret && ChkOnStk(task->rbp,task) &&
      ChkCodePtr(TaskCaller(task,1,TRUE));
}

I64 WaitFrameCheck()
{
  CTask *task,*job;
  U8 *ret=HashVal(HashFind("_RET",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  I64 res=0,limit=cnts.jiffies+2*JIFFY_FREQ;
  wait_frame_release=FALSE;
  wait_frame_task_phase=wait_frame_job_phase=wait_frame_result=0;
  wait_frame_target=Spawn(&WaitFrameTarget,0,"Frame target",Gs->num,Fs);
  if (!wait_frame_target)
    return 0;
  task=Spawn(&WaitFrameTask,0,"Frame task waiter",Gs->num,Fs);
  job=Spawn(&WaitFrameJob,0,"Frame job waiter",Gs->num,Fs);
  if (!task || !job) {
    if (task)
      Kill(task);
    if (job)
      Kill(job);
    Kill(wait_frame_target);
    return 0;
  }
  while ((!wait_frame_task_phase || !wait_frame_job_phase ||
      task->rip!=ret || job->rip!=ret) && cnts.jiffies<limit)
    Yield;
  if (wait_frame_task_phase==1 && WaitFrameSaved(task,ret))
    res|=0x20;
  if (wait_frame_job_phase==1 && WaitFrameSaved(job,ret))
    res|=0x40;
  wait_frame_release=TRUE;
  limit=cnts.jiffies+2*JIFFY_FREQ;
  while ((wait_frame_task_phase!=2 || wait_frame_job_phase!=2) &&
      cnts.jiffies<limit)
    Yield;
  if (wait_frame_task_phase==2 && wait_frame_job_phase==2 &&
      wait_frame_result==42)
    res|=0x80;
  if (TaskValidate(task))
    Kill(task);
  if (TaskValidate(job))
    Kill(job);
  if (TaskValidate(wait_frame_target))
    Kill(wait_frame_target);
  return res;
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
  "Task waits %X DONE\n",res|WaitFrameCheck;
}

TaskWaitProbe;
