// Compare task disposal with Terry A. Davis's Kernel/KTask.HC,
// Kernel/MultiProc.HC and Adam/WinMgr.HC.
I64 tc[32],tc_code[3];

Bool TCEntry(U8 *name,I64 code,I64 argc,U8 *idx,Bool pub)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  return f && f->exe_addr==code && f->arg_cnt==argc &&
        !!(f->type&HTF_PUBLIC)==pub && f->idx && !StrCmp(f->idx,idx);
}

Bool TCCallback(U8 *name,U8 *result)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  CMemberLst *m;
  CHashClass *arg;
  if (!f)
    return FALSE;
  m=f->member_lst_and_root;
  if (!m || StrCmp(m->str,"fp_addr") || !m->fun_ptr ||
        m->fun_ptr->ptr_stars_cnt!=1)
    return FALSE;
  f=m->fun_ptr-1;
  m=f->member_lst_and_root;
  if (!m || !m->member_class || m->member_class->ptr_stars_cnt!=1)
    return FALSE;
  arg=m->member_class-1;
  return f->arg_cnt==1 && !StrCmp(f->return_class->str,result) &&
        !StrCmp(m->str,"data") && !StrCmp(arg->str,"U8");
}

U0 TCEntries()
{
  CHashClass *cls=HashFind("CTaskDying",Fs->hash_table,HTT_CLASS);
  tc[0]=sizeof(CTaskDying)==24 && offset(CTaskDying.wake_jiffy)==16;
  tc[1]=sizeof(CCPU)==256 && offset(CCPU.next_dying)==96 &&
        offset(CCPU.last_dying)==104 && offset(CCPU.kill_jiffy)==112;
  tc[2]=cls && !(cls->type&HTF_PUBLIC);
  tc[3]=DYING_JIFFIES==200 && CPUf_RAN_A_TASK==0 && CPUf_DYING_TASK_QUE==1;
  tc_code[0]=&TaskKillDying;
  tc_code[1]=&Core0StartMP;
  tc_code[2]=&CoreAPSethTask;
  tc[4]=TCEntry("TaskKillDying",tc_code[0],0,"Task",FALSE);
  tc[5]=TCEntry("Core0StartMP",tc_code[1],0,"MultiCore",FALSE);
  tc[6]=TCEntry("CoreAPSethTask",tc_code[2],0,"MultiCore",FALSE);
  tc[7]=TCEntry("SpawnQue",&SpawnQue,7,"MultiCore",FALSE) &&
        TCCallback("SpawnQue","U0");
  tc[8]=TCEntry("MPInt",&MPInt,2,"MultiCore",TRUE);
  tc[9]=TCEntry("MPIntAll",&MPIntAll,1,"MultiCore",TRUE);
  tc[10]=TCEntry("MPNMInt",&MPNMInt,0,"MultiCore",TRUE);
  tc[11]=TCEntry("MPHalt",&MPHalt,0,"MultiCore;Boot",TRUE);
  tc[12]=TCEntry("JobQue",&JobQue,8,"MultiCore;Job/Exe;Task/Job/Exe",TRUE) &&
         TCCallback("JobQue","I64");
}

U0 TCChild(U8 *)
{
  while (TRUE)
    Yield;
}

U0 TCBootCPU()
{
  CTask *task;
  I64 stamp,deadline;
  Bool suspended=Suspend(sys_winmgr_task);
  task=Spawn(&TCChild,,"Test child",,Fs);
  tc[13]=task && Kill(task) && !TaskValidate(task);
  if (task && Gs->last_dying==task) {
    tc[14]=task->wake_jiffy>cnts.jiffies &&
           task->wake_jiffy<=cnts.jiffies+DYING_JIFFIES;
    stamp=Gs->kill_jiffy;
    Sleep(DYING_JIFFIES+30);
    Yield;
    tc[15]=Gs->kill_jiffy==stamp && Gs->last_dying==task;
    PUSHFD
    CLI
    if (Gs->last_dying==task) {
      stamp=cnts.jiffies;
      task->wake_jiffy=stamp;
      Gs->kill_jiffy=stamp-1;
      TaskKillDying;
      tc[16]=Gs->last_dying==task;
      tc[17]=Gs->kill_jiffy==stamp+DYING_JIFFIES;
      if (Gs->last_dying==task) {
        task->wake_jiffy=stamp-1;
        Gs->kill_jiffy=stamp;
        TaskKillDying;
        tc[18]=Gs->last_dying==task && Gs->kill_jiffy==stamp;
        Gs->kill_jiffy=stamp-1;
        TaskKillDying;
        tc[19]=Gs->last_dying!=task && Gs->kill_jiffy==stamp+DYING_JIFFIES;
      }
    }
    tc[20]=!Bt(&Gs->cpu_flags,CPUf_DYING_TASK_QUE) && !(GetRFlags&0x200);
    POPFD
  }
  task=Spawn(&TCChild,,"Second child",,Fs);
  tc[21]=task && Kill(task) && Gs->last_dying==task;
  stamp=Gs->kill_jiffy;
  Suspend(sys_winmgr_task,suspended);
  deadline=cnts.jiffies+2000;
  while (Gs->last_dying==task && cnts.jiffies<deadline)
    Sleep(5);
  tc[22]=Gs->last_dying!=task && Gs->kill_jiffy>stamp;
  tc[23]=!!(GetRFlags&0x200) && TaskValidate(sys_winmgr_task);
}

I64 TCFirstJob(CTask *task)
{
  I64 deadline=cnts.jiffies+DYING_JIFFIES+30,stamp;
  tc[25]=Gs->num==1 && Fs==Gs->seth_task && !Bt(&Fs->task_flags,TASKf_IDLE);
  stamp=Gs->kill_jiffy=cnts.jiffies-1;
  while (cnts.jiffies<deadline)
    Yield;
  tc[26]=Gs->last_dying==task && Fs->srv_ctrl.next_waiting!=&Fs->srv_ctrl;
  tc[27]=Gs->kill_jiffy==stamp && !!(GetRFlags&0x200);
  return 41;
}

I64 TCNextJob(CTask *task)
{
  tc[29]=Gs->num==1 && Fs==Gs->seth_task && Gs->last_dying!=task;
  tc[30]=Gs->kill_jiffy>=cnts.jiffies && !Bt(&Gs->cpu_flags,CPUf_DYING_TASK_QUE);
  return 42;
}

U0 TCSecondCPU()
{
  CCPU *cpu=&cpu_structs[1];
  CTask *task=SpawnQue(&TCChild,,,1);
  CJob *first,*second;
  I64 deadline=cnts.jiffies+2000;
  if (!task || !Kill(task))
    return;
  while (cpu->last_dying!=task && cnts.jiffies<deadline)
    Yield;
  tc[24]=cpu->last_dying==task;
  first=JobQue(&TCFirstJob,task,1,0);
  second=JobQue(&TCNextJob,task,1,0);
  tc[28]=JobResGet(first)==41;
  tc[31]=JobResGet(second)==42;
}

U0 TaskCleanupRun()
{
  MemSet(tc,0,sizeof(tc));
  TCEntries;
  TCBootCPU;
  if (mp_cnt>1)
    TCSecondCPU;
  "TCRESULT %X %X %X\n",tc,tc_code,&mp_cnt;
}
