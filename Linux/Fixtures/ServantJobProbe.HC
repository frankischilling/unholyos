// Kernel/Job.HC dispatches a spawn after releasing the waiting queue.
// Use a private queue so the terminal never consumes the test job.
U0 ServantChild(U8 *)
{
  while (TRUE) Yield;
}

U0 ServantJobProbe()
{
  CTask *queue=CAlloc(sizeof(CTask)),*child,*popup;
  CJobCtrl *ctrl=&queue->srv_ctrl;
  CJob *job=CAlloc(sizeof(CJob)),*waiting=&ctrl->next_waiting,
       *done=&ctrl->next_done;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp),*code=adam_task->code_heap,
            *data=adam_task->data_heap;
  I64 flags,mask=0,i;
  Bool single;
  QueInit(waiting);
  QueInit(done);
  job->ctrl=ctrl;
  job->job_code=JOBT_SPAWN_TASK;
  job->addr=&ServantChild;
  job->aux1=Fs;
  job->aux_str=MAlloc(TASK_NAME_LEN);
  MemSet(job->aux_str,0x5A,TASK_NAME_LEN);
  StrCpy(job->aux_str,"Queue");
  job->flags=1<<JOBf_ADD_TO_QUE;
  QueIns(job,waiting);
  TaskWait(adam_task);
  single=SingleUser(TRUE);
  for (i=0;i<5;i++) {
    popup=Fs;
    flags=GetRFlags;
    CLI
    try {
      if (i==4)
        adam_task->data_heap=hc;
      else
        adam_task->code_heap=hc;
      switch (i) {
        case 0: JobsHndlr(flags,queue); break;
        case 1: PopUp("1;",NULL,&popup); break;
        case 2: PopUp("2;",Fs,&popup); break;
        case 3: PopUpPrint("%d;",3); break;
        case 4: Adam("%d;",4); break;
      }
      adam_task->code_heap=code;
      adam_task->data_heap=data;
    } catch {
      adam_task->code_heap=code;
      adam_task->data_heap=data;
      if (Fs->except_ch=='OutMem' && popup==Fs && !hc->used_u8s)
        mask|=1<<i;
      Fs->catch_except=TRUE;
    }
    SetRFlags(flags);
  }
  SingleUser(single);
  if (!ctrl->flags && ctrl->next_waiting==waiting && ctrl->next_done==done &&
      Bt(&job->flags,JOBf_DISPATCHED) && !Bt(&job->flags,JOBf_DONE))
    mask|=32;
  if (ctrl->next_done==job) QueRem(job);
  job->flags=1<<JOBf_ADD_TO_QUE;
  QueIns(job,waiting);
  if (JobsHndlr(GetRFlags,queue)==1 && ctrl->next_done==job &&
      Bt(&job->flags,JOBf_DONE) && Bt(&job->flags,JOBf_DISPATCHED))
    mask|=64;
  child=job->spawned_task;
  if (child) {
    if (!MemCmp(child->task_name,job->aux_str,TASK_NAME_LEN)) mask|=128;
    if (child->parent_task==Fs && !StrCmp(child->task_title,"Queue") &&
        child->title_src==TTS_TASK_NAME) mask|=256;
    Kill(child);
  }
  if (JobResScan(job) && ctrl->next_done==done && ctrl->last_done==done)
    mask|=512;
  HeapCtrlDel(hc);
  Free(bp);
  Free(queue);
  "Servant jobs %X DONE\n",mask;
}

ServantJobProbe;
