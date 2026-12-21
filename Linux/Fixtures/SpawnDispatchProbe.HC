// Kernel/MultiProc.HC and Kernel/Job.HC. Hold Seth in a call while the
// caller sets the complete fixed name field for the next queued spawn.
I64 sd_gate;

I64 DispatchGate(U8 *)
{
  while (!Bt(&sd_gate,0)) Yield;
  return Gs->num;
}

U0 DispatchChild(U8 *)
{
  while (TRUE) Yield;
}

U0 SpawnDispatchProbe()
{
  CJob *hold,*job;
  CTask *child,*seth;
  I64 cpu,mask=0,res,shift;
  U8 name[TASK_NAME_LEN],*src,*title;
  for (cpu=1;cpu<4;cpu++) {
    shift=(cpu-1)*4;
    seth=cpu_structs[cpu].seth_task;
    sd_gate=0;
    hold=JobQue(&DispatchGate,,cpu,0);
    MemSet(name,'Z',TASK_NAME_LEN-1);
    name[TASK_NAME_LEN-1]=0;
    if (cpu==1) {
      src=NULL;
      title="Unnamed";
    } else if (cpu==2)
      src=title="AP";
    else {
      src=name;
      title="Queued";
    }
    job=JobQue(&DispatchChild,,cpu,1<<JOBf_ADD_TO_QUE,JOBT_SPAWN_TASK,src);
    if (cpu==3) {
      StrCpy(name,title);
      StrCpy(job->aux_str,title);
    }
    if (job->ctrl==&seth->srv_ctrl && !Bt(&job->flags,JOBf_DISPATCHED) &&
        !Bt(&job->flags,JOBf_DONE)) mask|=1<<shift;
    LBts(&sd_gate,0);
    if (JobResGet(hold)==cpu) mask|=2<<shift;
    while (!Bt(&job->flags,JOBf_DONE)) Yield;
    child=job->spawned_task;
    if (child && child->gs==&cpu_structs[cpu] && child->parent_task==seth &&
        !StrCmp(child->task_title,title) && !StrCmp(child->task_name,title) &&
        (cpu!=3 || !MemCmp(child->task_name,name,TASK_NAME_LEN)))
      mask|=4<<shift;
    if (Bt(&job->flags,JOBf_DISPATCHED) && JobResScan(job,&res) && !res &&
        child && Kill(child)) mask|=8<<shift;
  }
  "Spawn dispatch %X DONE\n",mask;
}

SpawnDispatchProbe;
