// The Tour6.IN filter sleeps after forwarding Ctrl-F1. A queued key-up
// keeps TaskWait from starting the completion until this filter exits.
I64 ACQueueProbe(Bool release)
{
  I64 sc,i,code=0,limit=cnts.jiffies+2*JIFFY_FREQ;
  U8 result[16];
  InStr("InGetKey(SC_F1|SCF_CTRL);Sleep(500);\"!\";");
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
  while (Fs->next_input_filter_task!=Fs && cnts.jiffies<limit)
    Yield;
  if (Fs->next_input_filter_task==Fs && Fs->last_input_filter_task==Fs &&
      !Bt(&Fs->task_flags,TASKf_FILTER_INPUT)) code|=2;
  i=0;
  while (i<15 && ScanKey(&sc)) result[i++]=sc;
  result[i]=0;
  if (release && !StrCmp(result,"!Ins") ||
      !release && !StrCmp(result,"Ins!")) code|=4;
  return code;
}

U0 ACQueueTest()
{
  Bool old=AutoComplete(OFF);
  CAutoCompleteGlbls saved;
  CHashAC entry;
  I64 bits;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  ac.fillin_matches[0]=&entry;
  ac.num_fillins=1;
  ac.partial_len=6;
  entry.str="BootHDIns";
  bits=ACQueueProbe(FALSE);
  bits|=ACQueueProbe(TRUE)<<3;
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  AutoComplete(old);
  "AC queue %X DONE\n",bits;
}

ACQueueTest;
