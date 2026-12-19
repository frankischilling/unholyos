// Observe TaskEnd before QueIns and the clock reads in TaskKillDying.
// See Terry A. Davis's Kernel/KTask.HC and Kernel/MultiProc.HC.
I64 td_ready,td_go,td_release,td_started;

U0 TDExit(U8 *)
{
  Fs->win_inhibit=0x1357;
  td_ready=1;
  while (!td_go) PAUSE;
}

I64 TDDrain(U8 *)
{
  td_ready=1;
  while (!td_go) PAUSE;
  Gs->kill_jiffy=cnts.jiffies-1;
  td_started=cnts.jiffies;
  TaskKillDying;
  return Gs->kill_jiffy;
}

U0 TaskDyingRun()
{
  CCPU *cpu=&cpu_structs[1];
  CTask *task;
  CJob *job;
  I64 deadline,earliest,next,bits=0;
  td_ready=td_go=0;
  task=Spawn(&TDExit,NULL,"TaskEnd probe",1);
  if (!task) goto done;
  deadline=cnts.jiffies+2000;
  while (!td_ready && cnts.jiffies<deadline) Yield;
  if (!td_ready) {
    td_go=1;
    goto done;
  }
  while (LBts(&cpu->cpu_flags,CPUf_DYING_TASK_QUE)) PAUSE;
  earliest=cnts.jiffies+DYING_JIFFIES;
  td_go=1;
  deadline=cnts.jiffies+2000;
  while ((TaskValidate(task) || task->wake_jiffy<earliest) &&
         cnts.jiffies<deadline) PAUSE;
  if (!task->task_signature && cpu->last_dying!=task &&
        task->wake_jiffy>=earliest) bits|=1;
  if (!task->win_inhibit) bits|=2;
  LBtr(&cpu->cpu_flags,CPUf_DYING_TASK_QUE);
  deadline=cnts.jiffies+2000;
  while (cpu->last_dying!=task && cnts.jiffies<deadline) Yield;
  if (cpu->last_dying==task) bits|=4;

  td_ready=td_started=td_go=0;
  job=JobQue(&TDDrain,NULL,1,0);
  deadline=cnts.jiffies+2000;
  while (!td_ready && cnts.jiffies<deadline) Yield;
  while (LBts(&cpu->cpu_flags,CPUf_DYING_TASK_QUE)) PAUSE;
  td_go=1;
  deadline=cnts.jiffies+2000;
  while (!td_started && cnts.jiffies<deadline) PAUSE;
  while (cnts.jiffies<td_started+25) PAUSE;
  td_release=cnts.jiffies;
  LBtr(&cpu->cpu_flags,CPUf_DYING_TASK_QUE);
  next=JobResGet(job);
  if (td_started && td_release>=td_started+25) bits|=8;
  if (next>=td_release+DYING_JIFFIES && next<=cnts.jiffies+DYING_JIFFIES)
    bits|=16;
done:
  "Dying clock %X DONE\n",bits;
}
