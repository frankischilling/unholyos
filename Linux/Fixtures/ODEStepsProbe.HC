// Record all twelve arrays from Terry A. Davis's Adam/AMathODE.HC.
#define OS_WIDTH 8
F64 os_data[4][128],*os_record;
I64 os_calls,os_times[3];
F64 os_window[24];
U0 (*os_update)(CTask *task);
U0 (*os_euler)(CMathODE *ode);
U0 (*os_four)(CMathODE *ode);
U0 (*os_five)(CMathODE *ode);

U0 OSSlope(CMathODE *,F64 t,F64 *state,F64 *dst)
{
  I64 i;
  if (os_calls<28) os_record[100+os_calls]=t;
  os_calls++;
  for (i=0;i<OS_WIDTH;i++)
    dst[i]=state[(i+1)&7]-t;
}

U0 OSRun(I64 method)
{
  I64 i;
  CMathODE *o=ODENew(OS_WIDTH,1e-8);
  o->derive=&OSSlope;
  o->t=0.375;
  o->h=0.3;
  os_record=os_data[method];
  os_calls=0;
  MemSet(o->array_base,0,12*OS_WIDTH*8);
  for (i=0;i<OS_WIDTH;i++) {
    o->state_internal[i]=(i-3)/7.0;
    o->state_scale[i]=1.0;
    o->tmp3[i]=(i-2)/3.0;
  }
  if (!method)
    (*os_euler)(o);
  else if (method==1)
    (*os_four)(o);
  else {
    if (method==2) o->h_min=o->h_max=o->h;
    ODECallDerivative(o,o->t,o->state_internal,o->DstateDt);
    (*os_five)(o);
  }
  MemCpy(os_record,o->array_base,12*OS_WIDTH*8);
  os_record[96]=o->t;
  os_record[97]=o->h;
  os_record[98]=os_calls;
  os_record[99]=o->tolerance_internal;
  ODEDel(o);
}

U0 OSWindowSlope(CMathODE *o,F64 t,F64 *state,F64 *dst)
{
  I64 i;
  for (i=0;i<OS_WIDTH;i++)
    dst[i]=state[(i+1)&7]-t;
  if (o->user_data++==1) {
    MemCpy(os_window,o->state_scale,64);
    MemCpy(os_window+8,state,64);
    MemCpy(os_window+16,dst,64);
  }
}

U0 OSWindow()
{
  I64 i;
  CTask *owner=CAlloc(sizeof(CTask));
  CMathODE *o=ODENew(OS_WIDTH,1e-8,ODEF_STARTED);
  QueInit(&owner->next_ode);
  QueIns(o,owner->last_ode);
  MemSet(os_window,0,sizeof(os_window));
  for (i=0;i<OS_WIDTH;i++)
    o->state[i]=(i-3)/7.0;
  o->derive=&OSWindowSlope;
  o->t=0.375;
  o->h=0.3;
  o->base_t=tS-1.0;
  (*os_update)(owner);
  QueRem(o);
  ODEDel(o);
  Free(owner);
}

U0 OSCheck()
{
  I64 i,k;
  F64 start;
  CMathODE *o;
  MemSet(os_data,0,sizeof(os_data));
  for (i=0;i<4;i++) OSRun(i);
  OSWindow;
  o=ODENew(256);
  MemSet(o->array_base,0,12*256*8);
  o->h_min=o->h_max=o->h=0.01;
  for (i=0;i<256;i++) {
    o->DstateDt[i]=i/255.0;
    o->state_scale[i]=1.0;
  }
  for (k=0;k<3;k++) {
    start=tS;
    for (i=0;i<32;i++) (*os_five)(o);
    os_times[k]=ToI64((tS-start)*1000000);
  }
  ODEDel(o);
  "OSDATA %X %X %X\n",os_data,os_times,&os_calls;
}

os_euler=&ODEOneStep;
os_four=&ODERK4OneStep;
os_five=&ODERK5OneStep;
os_update=&ODEsUpdate;
