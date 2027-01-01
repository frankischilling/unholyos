#include "::/Demo/Templates/ODE1.HC"

U0 ODEProbeDerive(CMathODE *ode,F64 t,F64 *state,F64 *DstateDt)
{
  ode->user_data++;
  if (ode->n)
    DstateDt[0]=2.0;
}

I64 ode_worker_site[64];

U0 ODEProbeMPDerive(CMathODE *ode,F64 t,I64 cpu,F64 *state,F64 *DstateDt)
{
  ode_worker_site[cpu]=Caller(1);
  LBts(&ode->user_data,cpu);
  DstateDt[cpu]=cpu+1.0;
}

I64 ODEProbeScalar()
{
  I64 bits=0;
  CMathODE *o=ODENew(1);
  if (o->n==1 && o->n_internal==1 && o->h==1e-6 &&
      o->t_scale==1.0 && o->mem_task==Fs && o->win_task==Fs &&
      o->tmp7-o->array_base==11 && ODESize(o)>sizeof(CMathODE))
    bits|=1;
  if (!ODEPause(o) && ODEPause(o) && ODEPause(o,FALSE) && !(o->flags&ODEF_PAUSED))
    bits|=2;
  o->state[0]=3.0;
  o->derive=&ODEProbeDerive;
  o->base_t=tS-0.125;
  o->flags|=ODEF_STARTED;
  o->h=1.0;
  QueIns(o,Fs->last_ode);
  ODEsUpdate(Fs);
  if (o->user_data>=7 && o->t>0.0 &&
      Abs(o->state[0]-3.0-2.0*o->t)<1e-10 && !(o->flags&ODEF_BUSY))
    bits|=4;
  QueRem(o);
  ODEDel(o);
  return bits;
}

I64 ODEProbeSteps()
{
  CMathODE *o=ODENew(1);
  I64 bits=0;
  o->derive=&ODEProbeDerive;
  o->state_internal[0]=3.0;
  o->h=0.5;
  ODECallDerivative(o,0.0,o->state_internal,o->DstateDt);
  ODEOneStep(o);
  if (o->user_data==2 && o->DstateDt[0]==2.0 && o->t==0.5 &&
      o->state_internal[0]==4.0)
    bits|=0x400;

  o->state_internal[0]=3.0;
  o->t=0.0;
  o->tmp3[0]=8.0;
  ODERK4OneStep(o);
  if (o->user_data==6 && o->tmp3[0]==8.0 && o->DstateDt[0]==2.0 &&
      o->t==0.5 && Abs(o->state_internal[0]-4.5)<1e-12)
    bits|=0x800;

  o->state_internal[0]=3.0;
  o->state_scale[0]=3.0;
  o->t=0.0;
  ODERK5OneStep(o);
  if (o->user_data==11 && o->t==0.5 &&
      Abs(o->state_internal[0]-4.0)<1e-12)
    bits|=0x1000;

  ODEDel(o);
  return bits;
}

I64 ODEProbeMasses()
{
  I64 bits=0;
  CMathODE *o=ODENew(0,,ODEF_HAS_MASSES);
  CMass *a=CAlloc(sizeof(CMass)),*b=CAlloc(sizeof(CMass)),*near;
  CSpring *spring=CAlloc(sizeof(CSpring)),*near_spring;
  a->flags=MSF_FIXED|MSF_INACTIVE;
  b->x=4.0;
  b->mass=2.0;
  QueIns(a,o->last_mass);
  QueIns(b,o->last_mass);
  spring->end1=a;
  spring->end2=b;
  spring->const=4.0;
  spring->rest_len=2.0;
  spring->flags=SSF_INACTIVE;
  QueIns(spring,o->last_spring);
  ODERenum(o);
  ODERstInactive(o);
  MassOrSpringFind(o,&near,&near_spring,2.0,0.0);
  if (a->flags==MSF_FIXED && !spring->flags &&
      spring->end1_num==0 && spring->end2_num==1 &&
      MassFindNum(o,1)==b && MassFind(o,3.9,0.0)==b &&
      SpringFind(o,2.0,0.0)==spring && !near && near_spring==spring)
    bits|=8;
  o->t_scale=0.0;
  o->acceleration_limit=3.0;
  o->derive=&ODEProbeDerive;
  QueIns(o,Fs->last_ode);
  ODEsUpdate(Fs);
  if (o->n_internal==12 && a->state->x==0.0 && b->state->x==4.0 &&
      a->DstateDt->DxDt==0.0 && b->DstateDt->DxDt==-3.0 &&
      spring->f==8.0 && spring->displacement==2.0)
    bits|=16;
  spring->flags=SSF_NO_TENSION;
  ODEsUpdate(Fs);
  if (spring->f==0.0 && b->DstateDt->DxDt==0.0)
    bits|=32;
  QueRem(o);
  ODEDel(o);
  Free(a);
  Free(b);
  Free(spring);
  return bits;
}

I64 ODEProbeWorkers()
{
  I64 bits=64,i,off;
  CHash *h;
  CMathODE *o=ODENew(mp_cnt);
  o->t_scale=0.0;
  o->mp_derive=&ODEProbeMPDerive;
  o->flags|=0x8000000000000000;
  QueIns(o,Fs->last_ode);
  ODEsUpdate(Fs);
  if (!o->slave_tasks || o->mp_not_done_flags || !Bt(&o->flags,63))
    bits=0;
  for (i=0;i<mp_cnt;i++) {
    h=FunSegFind(ode_worker_site[i],&off);
    if (!h || off<=0 || StrCmp(h->str,"ODEMPTask") ||
        !Bt(&o->user_data,i) || o->DstateDt[i]!=i+1.0)
      bits=0;
  }
  QueRem(o);
  ODEDel(o);
  return bits;
}

Bool ODEProbeWindow()
{
  I64 i,flags=Fs->win_inhibit;
  CMathODE *o=ODENew(1);
  Bool okay;
  o->derive=&ODEProbeDerive;
  QueIns(o,Fs->last_ode);
  Fs->win_inhibit&=~WIF_SELF_ODE;
  for (i=0;i<100 && o->t<=0.0;i++)
    Sleep(20);
  ODEPause(o);
  okay=(o->flags&ODEF_STARTED) && o->t>0.0 && o->user_data>1 &&
       Abs(o->state[0]-2.0*o->t)<1e-10;
  Fs->win_inhibit=flags;
  QueRem(o);
  ODEDel(o);
  return okay;
}

Bool ODEProbeTemplate()
{
  CMathODE *last=Fs->last_ode;
  Bool okay;
  Init;
  okay=Fs->last_ode==ode && ode->last==last &&
       ode->flags&ODEF_HAS_MASSES && ode->derive==&MyDerivative &&
       ode->drag_v2==0.002 && ode->drag_v3==0.00001 &&
       ode->acceleration_limit==5e3;
  ODEsUpdate(Fs);
  okay=okay && ode->flags&ODEF_STARTED;
  CleanUp;
  return okay && Fs->last_ode==last;
}

U0 ODEProbe()
{
  I64 flags=Fs->win_inhibit,bits=0;
  I64 stopped;
  F64 fps=winmgr.fps;
  stopped=Suspend(sys_winmgr_task);
  winmgr.fps=20.0;
  Fs->win_inhibit&=~WIF_SELF_ODE;
  bits=ODEProbeScalar|ODEProbeMasses|ODEProbeWorkers|ODEProbeSteps;
  if (ODEProbeTemplate)
    bits|=512;
  if (sizeof(COrder2D3)==48 && sizeof(CMass)==104 && sizeof(CSpring)==80 &&
      sizeof(CMathODE)==368 && offset(CMass.saved_state)==56 &&
      offset(CSpring.const)==64 && offset(CMathODE.derive)==304 &&
      Abs(LowPass1(1.0,1.0,0.0)-0.3678794411714423)<1e-12)
    bits|=128;
  Fs->win_inhibit=flags;
  winmgr.fps=fps;
  Suspend(sys_winmgr_task,stopped);
  if (ODEProbeWindow)
    bits|=256;
  "ODE checks %X\n",bits;
}

ODEProbe;
