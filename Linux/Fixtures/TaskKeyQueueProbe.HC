// Exercise Terry A. Davis's Kernel/Job.HC and Kernel/SerialDev/Message.HC.
I64 kq_cpu,kq_seen,kq_down,kq_up;

U0 KeyQueueReader(U8 *)
{
  I64 i,ch,sc;
  kq_cpu=Gs->num;
  for (i=1;i<=384;i++) {
    ch=GetKey(&sc);
    if (ch==(i%26+'a') && sc==i) kq_down++;
    if (GetMsg(&ch,&sc,1<<MSG_KEY_UP)==MSG_KEY_UP &&
        ch==(i%26+'a') && sc==i) kq_up++;
    kq_seen=i;
  }
}

I64 kq_start,kq_run,kq_jobs;

I64 KeyQueueCall(U8 *)
{
  kq_run=Gs->num;
  return 42;
}

U0 KeyQueueOwner(CTask *parent)
{
  while (!kq_start) Yield;
  // Give ScanMsg time to reach the command at the head of the queue.
  Busy(20000);
  kq_jobs=JobsHndlr(GetRFlags,parent);
}

Bool KeyQueuePopup()
{
  CTask *p=CAlloc(sizeof(CTask)),*t=CAlloc(sizeof(CTask)),*owner;
  CJob *head=&p->srv_ctrl.next_waiting,*call=CAlloc(sizeof(CJob)),*msg;
  U0 (*init)(CJobCtrl *);
  I64 cpu=(Gs->num+1)%mp_cnt,flags,a=-1,b=-1,res,code;
  Bool ok=FALSE;
  init=&JobCtrlInit;
  p->addr=p;
  t->addr=t;
  t->task_signature=p->task_signature=TASK_SIGNATURE_VAL;
  p->gs=t->gs=Gs;
  (*init)(&p->srv_ctrl);
  (*init)(&t->srv_ctrl);
  call->ctrl=&p->srv_ctrl;
  call->job_code=JOBT_CALL;
  call->addr=&KeyQueueCall;
  QueIns(call,head);
  msg=TaskMsg(p,NULL,MSG_KEY_DOWN,'z',44,1<<JOBf_DONT_FILTER);
  t->parent_task=p;
  p->popup_task=t;
  kq_run=kq_jobs=kq_start=0;
  owner=NULL;
  if (msg) owner=Spawn(&KeyQueueOwner,p,"Key owner",cpu,Fs);
  if (owner) {
    flags=GetRFlags;
    CLI
    kq_start=1;
    code=ScanMsg(&a,&b,1<<MSG_KEY_DOWN,t);
    ok=!(GetRFlags&0x200) && code==MSG_KEY_DOWN && a=='z' && b==44;
    SetRFlags(flags);
    while (TaskValidate(owner)) Yield;
    ok=JobResScan(call,&res) && res==42 && ok && kq_jobs==1 &&
       kq_run==cpu && head->next==head && head->last==head;
  }
  while (head->next!=head) {
    msg=head->next;
    QueRem(msg);
    JobDel(msg);
  }
  Free(t);
  Free(p);
  return ok;
}

U0 TaskKeyQueueProbe()
{
  I64 i,mask=0,cpu=(Gs->num+1)%mp_cnt,limit=cnts.jiffies+10*JIFFY_FREQ;
  CTask *task;
  kq_cpu=-1;
  kq_seen=kq_down=kq_up=0;
  task=Spawn(&KeyQueueReader,NULL,"Key waiter",cpu,Fs);
  if (!task) goto done;
  // Wake a parked reader, then deliver a burst while it drains the queue.
  for (i=1;i<=384;i++) {
    if (i<=128) {
      while (TaskValidate(task) && cnts.jiffies<limit &&
             (kq_seen!=i-1 || !Bt(&task->task_flags,TASKf_AWAITING_MSG)))
        Yield;
      if (cnts.jiffies>=limit || !TaskValidate(task)) break;
    }
    PostMsg(task,MSG_KEY_DOWN_UP,i%26+'a',i);
  }
  if (i==385) mask|=1;
  while (TaskValidate(task) && cnts.jiffies<limit) Yield;
  if (TaskValidate(task)) Kill(task);
  else mask|=2;
  if (kq_seen==384 && kq_cpu==cpu) mask|=4;
  if (kq_down==384) mask|=8;
  if (kq_up==384) mask|=16;
done:
  if (mp_cnt>1 && KeyQueuePopup) mask|=32;
  "Key queue %X %d/%d DONE\n",mask,kq_cpu,mp_cnt;
}

TaskKeyQueueProbe;
