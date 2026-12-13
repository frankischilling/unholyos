// Terry A. Davis's Adam/Gr/GrScrn.HC and Adam/AMathODE.HC.
I64 ow[16],ow_calls;
CTask *ow_task;

Bool OWEntry(U8 *name,I64 code,I64 argc,Bool is_public)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  return f && f->exe_addr==code && f->arg_cnt==argc &&
        !!(f->type&HTF_PUBLIC)==is_public && f->idx && !StrCmp(f->idx,"Math/ODE");
}

U0 OWSlope(CMathODE *o,F64 t,F64 *state,F64 *dst)
{
  ow_calls++;
  ow[10]=sys_task_being_scrn_updated==ow_task;
  ow[11]=!!(o->flags&ODEF_BUSY) && !!(o->flags&ODEF_STARTED);
  ow[12]=t==0.0 && state==o->state_internal && dst==o->DstateDt;
  dst[0]=state[0]+2.0;
}

U0 OWRun()
{
  CMathODE *o=ODENew(1);
  Bool stopped;
  CTask *saved;
  F64 old_time;
  MemSet(ow,0,sizeof(ow));
  ow_calls=0;
  ow[0]=OWEntry("LowPass1",&LowPass1,4,FALSE);
  ow[1]=OWEntry("ODENew",&ODENew,3,TRUE);
  ow[2]=OWEntry("ODEsUpdate",&ODEsUpdate,1,FALSE);
  ow[3]=OWEntry("ODECallDerivative",&ODECallDerivative,4,FALSE);
  ow[4]=OWEntry("ODEPause",&ODEPause,2,TRUE);
  ow_task=CAlloc(sizeof(CTask));
  QueInit(&ow_task->next_ode);
  stopped=Suspend(sys_winmgr_task);
  saved=sys_task_being_scrn_updated;
  old_time=winmgr.ode_time;
  ow_task->win_inhibit=WIF_SELF_ODE;
  ow_task->last_ode_time=3.0;
  sys_task_being_scrn_updated=Fs;
  GrUpdateTaskODEs(ow_task);
  ow[5]=!sys_task_being_scrn_updated;
  ow[6]=ow_task->last_ode_time==0.0 && winmgr.ode_time==old_time;
  QueIns(o,ow_task->last_ode);
  o->state[0]=5.0;
  o->derive=&OWSlope;
  o->t_scale=0.0;
  ow_task->last_ode_time=0.25;
  GrUpdateTaskODEs(ow_task);
  ow[7]=!ow_calls && !o->flags && ow_task->last_ode_time==0.25 &&
        winmgr.ode_time==old_time && !sys_task_being_scrn_updated;
  ow_task->win_inhibit=0;
  ODEPause(o);
  GrUpdateTaskODEs(ow_task);
  ow[8]=!ow_calls && !!(o->flags&ODEF_STARTED) && !!(o->flags&ODEF_PAUSED) &&
        !(o->flags&ODEF_BUSY) && !sys_task_being_scrn_updated;
  ow[9]=ODEPause(o,FALSE);
  GrUpdateTaskODEs(ow_task);
  ow[13]=ow_calls==1 && o->DstateDt[0]==7.0 && o->t==0.0;
  ow[14]=!(o->flags&ODEF_BUSY) && !sys_task_being_scrn_updated;
  QueRem(o);
  ow_task->last_ode_time=1.0;
  GrUpdateTaskODEs(ow_task);
  ow[15]=ow_task->last_ode_time==0.0 && !sys_task_being_scrn_updated;
  winmgr.ode_time=old_time;
  sys_task_being_scrn_updated=saved;
  Suspend(sys_winmgr_task,stopped);
  ODEDel(o);
  Free(ow_task);
  "OWRESULT %X %X %X\n",ow,&ODEsUpdate,&GrUpdateTaskODEs;
}
