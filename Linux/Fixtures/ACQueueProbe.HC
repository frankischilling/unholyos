// The Tour6.IN filter sleeps after forwarding Ctrl-F1. A queued key-up
// keeps TaskWait from starting the completion until this filter exits.
Bool ac_queue_ack;

I64 ACQueueProbe(Bool release,U8 *result)
{
  I64 sc,i=0,code=0,limit=cnts.jiffies+3*JIFFY_FREQ;
  ac_queue_ack=FALSE;
  if (release)
    InStr("InGetKey(SC_F1|SCF_CTRL);Sleep(500);\"!\";");
  else
    InStr("InGetKey(SC_F1|SCF_CTRL);"
          "while (!ac_queue_ack && cnts.jiffies<%d) Sleep(10);\"!\";",
          limit-JIFFY_FREQ);
  while (!Bt(&Fs->task_flags,TASKf_FILTER_INPUT) && cnts.jiffies<limit)
    Yield;
  if (!Bt(&Fs->task_flags,TASKf_FILTER_INPUT))
    return 0;
  if (release)
    TaskMsg(Fs,NULL,-MSG_KEY_DOWN,0,SC_F1|SCF_CTRL,0);
  else
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,0,SC_F1|SCF_CTRL,0);
  while (!ScanKey(,&sc) && cnts.jiffies<limit)
    Yield;
  if (sc==(SC_F1|SCF_CTRL)) code|=1;
  ACFillIn(1);
  if (!release) {
    while (i<3 && cnts.jiffies<limit) {
      if (ScanKey(&sc)) result[i++]=sc;
      else Yield;
    }
    ac_queue_ack=TRUE;
  }
  while (Fs->next_input_filter_task!=Fs && cnts.jiffies<limit)
    Yield;
  if (Fs->next_input_filter_task==Fs && Fs->last_input_filter_task==Fs &&
      !Bt(&Fs->task_flags,TASKf_FILTER_INPUT)) code|=2;
  while (i<15 && ScanKey(&sc)) result[i++]=sc;
  result[i]=0;
  if (release && !StrCmp(result,"!Ins") ||
      !release && !StrCmp(result,"Ins!")) code|=4;
  return code;
}

// Keep real terminal events out of the synthetic Ctrl-F1 queue.
class CACQueueResult
{
  I64 bits;
  U8 down[16],pair[16];
};

U0 ACQueueRun(CACQueueResult *r)
{
  r->bits=ACQueueProbe(FALSE,r->down);
  r->bits|=ACQueueProbe(TRUE,r->pair)<<3;
}

U0 ACQueueTest()
{
  Bool old=AutoComplete(OFF);
  CAutoCompleteGlbls saved;
  CHashAC entry;
  CACQueueResult r;
  CTask *task;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  ac.fillin_matches[0]=&entry;
  ac.num_fillins=1;
  ac.partial_len=6;
  entry.str="BootHDIns";
  MemSet(&r,0,sizeof(CACQueueResult));
  task=Spawn(&ACQueueRun,&r,"AC queue",,Fs);
  DeathWait(&task);
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  AutoComplete(old);
  if (r.bits!=0x3F)
    "AC keys down '%s' pair '%s'\n",r.down,r.pair;
  "AC queue %X DONE\n",r.bits;
}

ACQueueTest;
