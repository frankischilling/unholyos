I64 mp_probe_child[MP_PROCESSORS_NUM];
CTask *mp_probe_parent;
U8 mp_lock_byte;
I16 mp_lock_word;
I32 mp_lock_value;
I64 mp_lock_mask,mp_lock_n;
I64 mp_probe_null_master;
I64 mp_probe_exit_cpu;
Bool mp_probe_exit_go;
I64 mp_probe_queued_cpu,mp_probe_queued_result;
Bool mp_probe_queued_go;
CTask *mp_probe_queued_parent;
U8 mp_probe_queued_data;
Bool mp_probe_dying_started,mp_probe_dying_go;

I64 MPProbeCall(I64 num)
{
  if (Gs->num==num && &cpu_structs[num]==Gs &&
      Fs==Gs->seth_task && Fs->gs==Gs)
    return 0x5A00+num;
  return -1;
}

U0 MPProbeRun(I64 num)
{
  if (Gs->num==num && Fs->gs==Gs && Fs->parent_task==Gs->seth_task) {
    mp_probe_child[num]=1;
    I64 before=Gs->total_jiffies;
    Sleep(20);
    if (Gs->total_jiffies>before)
      mp_probe_child[num]=2;
  }
}

U0 MPProbeForeignParent(I64 num)
{
  if (Gs->num==num && Fs->gs==cpu_structs && Fs->parent_task==mp_probe_parent)
    mp_probe_child[num]=3;
}

Bool MPProbeWakeMaster()
{
  I64 cpu,i,result;
  CJob *job;
  for (cpu=1;cpu<mp_cnt;cpu++)
    for (i=0;i<32;i++) {
      job=TaskExe(cpu_structs[cpu].seth_task,Fs,
		  "Gs->num+0x5B00;",1<<JOBf_WAKE_MASTER);
      if (!job || !JobResScan(job,&result) || result!=0x5B00+cpu)
	return FALSE;
    }
  return TRUE;
}

U0 MPProbeNullMasterTask(CTask *srv)
{
  mp_probe_null_master=1;
  if (TaskExe(srv,NULL,"0;",1<<JOBf_WAKE_MASTER|1<<JOBf_FREE_ON_COMPLETE))
    mp_probe_null_master=2;
}

Bool MPProbeNullMaster()
{
  mp_probe_null_master=0;
  CTask *task=Spawn(&MPProbeNullMasterTask,Gs->seth_task,"Null master probe",
	  Gs->num,Fs);
  if (!task)
    return FALSE;
  I64 deadline=cnts.jiffies+2000;
  while (TaskValidate(task) && !IsSuspended(task) && cnts.jiffies<deadline)
    Yield;
  Bool suspended=IsSuspended(task) && mp_probe_null_master==1;
  if (suspended) {
    Suspend(task,FALSE);
    deadline=cnts.jiffies+2000;
    while (TaskValidate(task) && cnts.jiffies<deadline)
      Yield;
  }
  if (TaskValidate(task)) {
    Kill(task);
    return FALSE;
  }
  return suspended && mp_probe_null_master==2;
}

U0 MPProbeSingleUserTask(I64 secondary)
{
  if (!secondary) {
    SingleUser(ON);
    return;
  }
  mp_probe_exit_cpu=Gs->num;
  while (!mp_probe_exit_go) {}
}

Bool MPProbeSingleUserExit()
{
  Bool old=SingleUser(OFF),primary=FALSE,secondary=TRUE;
  CTask *task=Spawn(&MPProbeSingleUserTask,, "Single-user boot CPU",0);
  if (task) {
    DeathWait(task);
    primary=!IsSingleUser;
    SingleUser(OFF);
  }
  if (mp_cnt>1) {
    mp_probe_exit_cpu=-1;
    mp_probe_exit_go=FALSE;
    task=Spawn(&MPProbeSingleUserTask,1,"Single-user AP",1);
    I64 deadline=cnts.jiffies+2000;
    while (TaskValidate(task) && mp_probe_exit_cpu<0 && cnts.jiffies<deadline)
      Yield;
    Bool started=mp_probe_exit_cpu==1 && TaskValidate(task);
    SingleUser(started);
    mp_probe_exit_go=TRUE;
    deadline=cnts.jiffies+2000;
    while (TaskValidate(task) && cnts.jiffies<deadline) {}
    secondary=started && !TaskValidate(task) && IsSingleUser;
  }
  SingleUser(old);
  return primary && secondary;
}

Bool MPProbeLockedUpdate()
{
  I64 old,before;
  mp_lock_byte=254;
  mp_lock_word=-2;
  mp_lock_value=0x12345678;
  mp_lock_mask=0;
  mp_lock_n=4;
  lock {
    old=mp_lock_byte++;
    ++mp_lock_byte;
    before=++mp_lock_word;
    mp_lock_word+=3;
    lock {
      mp_lock_value&=0x00FF00FF;
      mp_lock_value|=0x8000;
      mp_lock_value^=0x78;
    }
    Bts(&mp_lock_mask,62);
    mp_lock_n-=1;
  }
  Bool okay=old==254 && !mp_lock_byte && before==-1 && mp_lock_word==2 &&
            mp_lock_value==0x348000 && mp_lock_mask==(1<<62) && mp_lock_n==3;
  if (!okay)
    "MP lock values %X %X %X %X %X %X %X\n",old,mp_lock_byte,before,
          mp_lock_word,mp_lock_value,mp_lock_mask,mp_lock_n;
  return okay;
}

U0 MPProbeQueuedTask(U8 *data)
{
  if (data && *data==0xA5 && Gs->num==mp_probe_queued_cpu &&
      Fs->parent_task==mp_probe_queued_parent)
    mp_probe_queued_result=1;
  else
    mp_probe_queued_result=-1;
  while (!mp_probe_queued_go) Yield;
}

Bool MPProbeQueuedSpawn(I64 cpu,CTask *parent=NULL,Bool use_spawn=FALSE)
{
  CTask *task;
  I64 deadline;
  Bool okay;
  mp_probe_queued_cpu=cpu;
  if (parent)
    mp_probe_queued_parent=parent;
  else
    mp_probe_queued_parent=cpu_structs[cpu].seth_task;
  mp_probe_queued_data=0xA5;
  mp_probe_queued_result=0;
  mp_probe_queued_go=FALSE;
  if (use_spawn)
    task=Spawn(&MPProbeQueuedTask,&mp_probe_queued_data,,cpu);
  else if (parent)
    task=SpawnQue(&MPProbeQueuedTask,&mp_probe_queued_data,"Queued task",cpu,parent,
                  0x4000,1<<JOBf_ADD_TO_QUE);
  else
    task=SpawnQue(&MPProbeQueuedTask,&mp_probe_queued_data,,cpu);
  if (!task) return FALSE;
  deadline=cnts.jiffies+2000;
  while (!mp_probe_queued_result && cnts.jiffies<deadline) Yield;
  okay=mp_probe_queued_result==1;
  if (parent)
    okay=okay && !StrCmp(task->task_name,"Queued task");
  else
    okay=okay && !StrCmp(task->task_name,"Unnamed");
  mp_probe_queued_go=TRUE;
  deadline=cnts.jiffies+2000;
  while (TaskValidate(task) && cnts.jiffies<deadline) Yield;
  if (TaskValidate(task)) {
    Kill(task);
    return FALSE;
  }
  return okay;
}

Bool MPProbeQueuedInvalid()
{
  Bool okay=FALSE;
  try {
    SpawnQue(&MPProbeQueuedTask,,,mp_cnt);
  } catch {
    okay=Fs->except_ch=='MultCore';
    Fs->catch_except=TRUE;
  }
  return okay;
}

U0 MPProbeDyingTask(U8 *)
{
  mp_probe_dying_started=TRUE;
  while (!mp_probe_dying_go) PAUSE;
}

Bool MPProbeDyingQueue()
{
  CCPU *cpu;
  CTask *task;
  I64 deadline;
  Bool held=FALSE,queued=FALSE;
  if (mp_cnt<2) return TRUE;
  cpu=&cpu_structs[1];
  mp_probe_dying_started=mp_probe_dying_go=FALSE;
  task=Spawn(&MPProbeDyingTask,NULL,"Dying queue probe",1);
  if (!task) return FALSE;
  deadline=cnts.jiffies+2000;
  while (!mp_probe_dying_started && cnts.jiffies<deadline) Yield;
  if (!mp_probe_dying_started) {
    mp_probe_dying_go=TRUE;
    return FALSE;
  }
  while (LBts(&cpu->cpu_flags,CPUf_DYING_TASK_QUE)) PAUSE;
  I64 earliest=cnts.jiffies+DYING_JIFFIES;
  mp_probe_dying_go=TRUE;
  deadline=cnts.jiffies+2000;
  // CPU 1 can finish TaskEnd's stores while CPU 0 polls. Yielding here
  // lets another task on CPU 0 run past the deadline we need to sample.
  while ((TaskValidate(task) || task->wake_jiffy<earliest) &&
         cnts.jiffies<deadline) PAUSE;
  I64 wake=task->wake_jiffy,stamp=cnts.jiffies;
  Bool valid=TaskValidate(task),linked=cpu->last_dying==task;
  held=!valid && !linked && wake>=earliest && stamp<wake &&
       wake<=stamp+DYING_JIFFIES;
  LBtr(&cpu->cpu_flags,CPUf_DYING_TASK_QUE);
  deadline=cnts.jiffies+2000;
  while (cpu->last_dying!=task && cnts.jiffies<deadline) PAUSE;
  queued=cpu->last_dying==task;
  if (!held || !queued) {
    "MP dying queue %d %d\n",held,queued;
    "Valid %d linked %d earliest %d wake %d sample %d\n",
          valid,linked,earliest,wake,stamp;
  }
  return held && queued;
}

U0 MultiProcProbe()
{
  I64 i,bits=0,ticks[MP_PROCESSORS_NUM];
  CCPU *c;
  CTask *child;
  CJob *jobs[MP_PROCESSORS_NUM];
  Bool okay=sizeof(CTSS)==8324;
  for (i=0;i<mp_cnt;i++) {
    c=&cpu_structs[i];
    if (c->addr!=c || c->num!=i || !c->tss || c->tss->io_map_offset!=104 ||
        c->tss->tr!=0x80+i*16 || c->tss->io_map[0]!=0xFF ||
        c->seth_task->gs!=c || c->idle_task->gs!=cpu_structs)
      okay=FALSE;
    ticks[i]=c->total_jiffies;
  }
  if (okay)
    bits|=1;
  Sleep(40);
  okay=TRUE;
  for (i=0;i<mp_cnt;i++)
    if (cpu_structs[i].total_jiffies<=ticks[i])
      okay=FALSE;
  if (okay)
    bits|=2;
  for (i=0;i<mp_cnt;i++)
    jobs[i]=JobQue(&MPProbeCall,i,i,0);
  okay=TRUE;
  for (i=0;i<mp_cnt;i++)
    if (!jobs[i] || JobResGet(jobs[i])!=0x5A00+i)
      okay=FALSE;
  if (okay)
    bits|=4;

  i=mp_cnt-1;
  child=Spawn(&MPProbeRun,i,"Multicore probe",i);
  if (child && child->gs==&cpu_structs[i] && child->parent_task==cpu_structs[i].seth_task)
    bits|=8;
  I64 deadline=cnts.jiffies+2000;
  while (TaskValidate(child) && cnts.jiffies<deadline)
    Yield;
  if (child && !TaskValidate(child) && mp_probe_child[i]==2)
    bits|=16;

  try {
    JobQue(&MPProbeCall,0,mp_cnt,0);
  } catch {
    if (Fs->except_ch=='MultCore')
      bits|=32;
    Fs->catch_except=TRUE;
  }
  if (MPProbeLockedUpdate())
    bits|=64;
  mp_probe_parent=Fs;
  child=Spawn(&MPProbeForeignParent,i,"Foreign parent probe",i,Fs);
  deadline=cnts.jiffies+2000;
  while (TaskValidate(child) && cnts.jiffies<deadline)
    Yield;
  if (child && !TaskValidate(child) && mp_probe_child[i]==3)
    bits|=128;
  if (MPProbeWakeMaster())
    bits|=256;
  if (MPProbeNullMaster())
    bits|=512;
  if (MPProbeSingleUserExit())
    bits|=1024;
  if (MPProbeQueuedSpawn(mp_cnt-1) && MPProbeQueuedSpawn(Gs->num,Fs) &&
      MPProbeQueuedInvalid())
    bits|=2048;
  if (MPProbeQueuedSpawn(Gs->num,,TRUE))
    bits|=4096;
  if (MPProbeDyingQueue())
    bits|=8192;
  "MP probe %d %X\n",mp_cnt,bits;
}

MultiProcProbe;
