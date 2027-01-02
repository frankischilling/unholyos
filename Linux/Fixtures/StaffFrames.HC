// Exit and AdamLog in Terry A. Davis's Kernel/KTask.HC and Kernel/Job.HC.
CTask *ste_task;
I64 ste_mode,ste_n,ste_pc[64][8],ste_action[64],ste_done;
U8 *ste_ptr[64],*ste_m,*ste_f;
Bool ste_staff;

U0 SteRecord(U8 *p,I64 action)
{
  I64 i,j;
  if (Fs==ste_task && ste_n<64) {
    j=ste_n++;
    ste_ptr[j]=p;
    ste_action[j]=action;
    for (i=0;i<8;i++)
      ste_pc[j][i]=Caller(i+1);
  }
}

U0 SteMalloc(U8 *p) { SteRecord(p,1); }
U0 SteFree(U8 *p) { SteRecord(p,0); }

U0 SteEnd()
{
  sys_staff_mode_flag=ste_staff;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=ste_m;
  ext[EXT_HEAPLOG_FREE]=ste_f;
  ste_done=1+IsSingleUser;
  Exit;
}

U0 SteStart(U8 *arg)
{
  if (arg!=&ste_mode) return;
  ste_task=Fs;
  Fs->task_end_cb=&SteEnd;
  // SingleUser suppresses the job, but AdamLog still formats its text.
  if (ste_mode<2) SingleUser(ON);
  ext[EXT_HEAPLOG_MALLOC]=&SteMalloc;
  ext[EXT_HEAPLOG_FREE]=&SteFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  sys_staff_mode_flag=TRUE;
  if (ste_mode&1)
    Exit;
}

Bool SteIs(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(ste_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

U0 StaffFrames()
{
  I64 bits=0,j,k;
  CTask *w;
  ste_m=ext[EXT_HEAPLOG_MALLOC];
  ste_f=ext[EXT_HEAPLOG_FREE];
  ste_staff=sys_staff_mode_flag;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return;
  for (ste_mode=0;ste_mode<4;ste_mode++) {
    ste_done=ste_n=0;
    w=Spawn(&SteStart,&ste_mode,"Staff exit",-1,Fs);
    if (!w) break;
    if (Fs==adam_task) {
      while (TaskValidate(w)) {
        LBts(&Fs->task_flags,TASKf_IDLE);
        Yield;
        LBtr(&Fs->task_flags,TASKf_IDLE);
        FlushMsgs;
        JobsHndlr(GetRFlags);
      }
    } else
      DeathWait(&w);
    j=ste_n-1;
    if (ste_done!=1 || j<1 || j>=63 || !ste_action[0] || ste_action[j] ||
        ste_ptr[0]!=ste_ptr[j] || !SteIs(0,1,"MAlloc") ||
        !SteIs(0,2,"StrPrintJoin") || !SteIs(0,3,"AdamLog") || !SteIs(0,4,"Exit") ||
        !SteIs(j,1,"Free") || !SteIs(j,2,"AdamLog") || !SteIs(j,3,"Exit"))
      break;
    if ((ste_mode&1) && (!SteIs(0,5,"SteStart") || !SteIs(j,4,"SteStart")))
      break;
    bits|=1<<ste_mode;
    for (k=1;k<j;k++)
      if (SteIs(k,3,"Adam")) break;
    if (ste_mode<2) {
      if (k!=j) break;
    } else {
      if (k+6!=j || !SteIs(k,2,"StrPrintJoin") || !SteIs(k,4,"AdamLog") ||
          !SteIs(k,5,"Exit") || !SteIs(k+1,4,"TaskExe") ||
          !SteIs(k+2,4,"TaskExe") || !SteIs(k+3,3,"JobResScan") ||
          !SteIs(k+4,3,"JobResScan") || !SteIs(k+5,2,"Adam") ||
          ste_ptr[k]!=ste_ptr[k+5] || ste_ptr[k+1]!=ste_ptr[k+4] ||
          ste_ptr[k+2]!=ste_ptr[k+3])
        break;
    }
    bits|=16<<ste_mode;
  }
  "Staff frames %X DONE\n",bits;
}

StaffFrames;
