// Terry A. Davis's Kernel/KTask.HC sends explicit CPU requests to Seth, even from
// Seth itself. Stand in for Adam's server loop while it waits in Spawn.
class CLocalSpawn
{
  CTask *sender,*child;
  I64 mask;
  Bool stop;
};

U0 LocalSpawnEntry(U8 *) {}

U0 LocalSpawnServer(CLocalSpawn *s)
{
  CTask *sender=s->sender;
  CJobCtrl *ctrl=&sender->srv_ctrl;
  CJob *job;
  I64 (*run)(I64,CJobCtrl *),flags=GetRFlags,retries=0;
  run=&JobRunOne;
  while (!s->stop) {
    CLI
    if (!LBts(&ctrl->flags,JOBCf_LOCKED)) {
      for (job=ctrl->next_waiting;job!=ctrl;job=job->next)
        if (job->job_code==JOBT_SPAWN_TASK && job->fun_arg==s)
          break;
      // A key release can clear Adam's idle flag after it yields.
      // Give SpawnQue another turn to set it. Report a missing flag
      // after 16 turns and still let the sender collect the result.
      if (job!=ctrl && (Bt(&sender->task_flags,TASKf_IDLE) || ++retries==16)) {
        // Window messages can already be pending. Run only this job.
        QueRem(job);
        QueIns(job,ctrl);
        if (job->addr==&LocalSpawnEntry && job->ctrl==ctrl && !job->flags &&
            job->aux1==sender && job->aux2==0x6800 && !StrCmp(job->aux_str,"Local"))
          s->mask|=1;
        if (Bt(&sender->task_flags,TASKf_IDLE))
          s->mask|=2;
        if ((*run)(flags,ctrl)==1 && !Bt(&ctrl->flags,JOBCf_LOCKED) &&
            Bt(&job->flags,JOBf_DISPATCHED) && Bt(&job->flags,JOBf_DONE) &&
            ctrl->last_done==job)
          s->mask|=4;
        s->child=job->spawned_task;
        SetRFlags(flags);
        return;
      }
      LBtr(&ctrl->flags,JOBCf_LOCKED);
    }
    SetRFlags(flags);
    Yield;
  }
}

U0 SpawnLocalQueue()
{
  CLocalSpawn s;
  CTask *server,*child;
  CJobCtrl *ctrl=&Fs->srv_ctrl;
  CJob *tail=ctrl->last_done,*first=ctrl->next_waiting;
  U0 (*drop)(CTask *);
  I64 flags=GetRFlags,*sp;
  drop=&TaskDel;
  MemSet(&s,0,sizeof(s));
  s.sender=Fs;
  if (Fs==Gs->seth_task && !Bt(&sys_run_level,RLf_ADAM_SERVER))
    s.mask|=8;
  child=Spawn(&LocalSpawnEntry,&s,,-2,Fs,0x5800,0);
  if (child && child->parent_task==Fs && !StrCmp(child->task_title,"Unnamed Task") &&
      ctrl->last_done==tail && (first==ctrl || ctrl->next_waiting==first))
    s.mask|=16;
  if (child) (*drop)(child);
  server=Spawn(&LocalSpawnServer,&s,"Local server",-1,Fs);
  if (server) {
    child=Spawn(&LocalSpawnEntry,&s,"Local",Gs->num,Fs,0x6800,0);
    s.stop=TRUE;
    DeathWait(&server);
    if (child) {
      sp=child->rsp;
      if (child==s.child && child->parent_task==Fs && child->gs==Gs &&
          child->rip==&LocalSpawnEntry && sp[0]==&Exit && sp[1]==&s &&
          !StrCmp(child->task_title,"Local"))
        s.mask|=32;
      (*drop)(child);
    }
    if (!((GetRFlags^flags)&0x200) && !Bt(&Fs->task_flags,TASKf_IDLE) &&
        (first==ctrl || ctrl->next_waiting==first) && ctrl->last_done==tail)
      s.mask|=64;
  }
  try {
    Spawn(&LocalSpawnEntry,,,mp_cnt,Fs,-1,0);
  } catch {
    if (Fs->except_ch=='MultCore') s.mask|=128;
    Fs->catch_except=TRUE;
  }
  "Local spawn %X DONE\n",s.mask;
}

SpawnLocalQueue;
