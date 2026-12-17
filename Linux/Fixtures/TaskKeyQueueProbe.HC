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
  "Key queue %X %d/%d DONE\n",mask,kq_cpu,mp_cnt;
}

TaskKeyQueueProbe;
