// Exercise the state transitions in Terry A. Davis's Adam/AMathODE.HC.
F64 ost_data[32][160];
I64 ost_times[5];

U0 OSTCase(I64 i)
{
  I64 j,n=i%4;
  F64 *out=ost_data[i],*s,*d;
  CMathODE *o=ODENew(n,,ODEF_HAS_MASSES);
  CMass *a=CAlloc(sizeof(CMass)),*b=CAlloc(sizeof(CMass)),*m;
  CSpring *k=CAlloc(sizeof(CSpring)),*spring;
  out[0]=o->h; out[1]=o->h_min; out[2]=o->h_max;
  out[3]=o->tolerance_internal; out[4]=o->t_scale;
  out[5]=ODEPause(o);
  out[6]=ODEPause(o);
  out[7]=ODEPause(o,FALSE);
  out[8]=ODESize(o)==MSize2(o)+MSize2(o->state)+MSize2(o->array_base);
  out[9]=LowPass1(0.125,i+0.5,i-3.0,0.03125);
  QueIns(a,o->last_mass);
  QueIns(b,o->last_mass);
  k->end1=a; k->end2=b;
  QueIns(k,o->last_spring);
  for (j=0;j<n;j++) o->state[j]=j+1.0;
  a->x=-3; a->y=i-16; a->z=2;
  b->x=5; b->y=i-16; b->z=2;
  a->DxDt=1; a->DyDt=-2; b->DzDt=4;
  a->drag_profile_factor=0.5; b->drag_profile_factor=1.0;
  a->mass=2; b->mass=4;
  a->flags=i&3; b->flags=i>>2&3;
  k->flags=i%8;
  k->const=2.0;
  if (i&8) k->rest_len=10; else k->rest_len=4;
  o->drag_v=0.5;
  if (i&1) o->drag_v2=0.125;
  if (i&2) o->drag_v3=0.0625;
  if (i&4) o->acceleration_limit=1.25;
  ODERenum(o);
  out[10]=a->num; out[11]=b->num;
  out[12]=k->end1_num; out[13]=k->end2_num;
  out[14]=MassFindNum(o,1)==b;
  out[15]=MassFind(o,1,0,2)==a;
  out[16]=SpringFind(o,1,0,2)==k;
  MassOrSpringFind(o,&m,&spring,1,0,2);
  out[17]=!m && spring==k;
  MassOrSpringFind(o,&m,&spring,-1,0,2);
  out[18]=m==a && !spring;
  ODEState2Internal(o);
  out[19]=o->n_internal;
  out[20]=o->tmp7-o->array_base;
  s=o->state_internal; d=o->DstateDt;
  out[21]=a->state==s+n;
  out[22]=b->state==s+n+6;
  out[23]=b->state==b->DstateDt;
  MemCpy(out+24,s,o->n_internal*8);
  MemSet(d,0,o->n_internal*8);
  ODESetMassesPtrs(o,s,d);
  ODECalcSprings(o);
  out[40]=k->f; out[41]=k->displacement;
  MemCpy(out+42,d,o->n_internal*8);
  ODECalcDrag(o);
  MemCpy(out+58,d,o->n_internal*8);
  ODEApplyAccelerationLimit(o);
  MemCpy(out+74,d,o->n_internal*8);
  if (i&16) d=s;
  ODECallDerivative(o,0.0,s,d);
  MemCpy(out+90,d,o->n_internal*8);
  s[n]+=1.0;
  ODEInternal2State(o);
  MemCpy(out+106,&a->saved_state,sizeof(COrder2D3));
  MemCpy(out+112,&b->saved_state,sizeof(COrder2D3));
  ODERstInactive(o);
  out[118]=a->flags; out[119]=b->flags; out[120]=k->flags;
  QueRem(k);
  QueRem(a); QueRem(b);
  Free(k); Free(a); Free(b);
  ODEState2Internal(o);
  out[121]=o->n_internal;
  out[122]=o->tmp7-o->array_base;
  for (j=0;j<n;j++) out[123+j]=o->state_internal[j];
  ODEDel(o);
}

U0 OSTRun()
{
  I64 i,j;
  F64 start;
  MemSet(ost_data,0,sizeof(ost_data));
  for (i=0;i<32;i++) OSTCase(i);
  for (i=0;i<5;i++) {
    start=tS;
    for (j=0;j<32;j++) OSTCase(j);
    ost_times[i]=ToI64((tS-start)*1000000);
  }
  "OSTATE %X %X %X\n",ost_data,ost_times,&ODENew;
}

F64 ost_ring[64][6];

U0 OSTRing()
{
  I64 i,j;
  F64 start;
  CMathODE *o=ODENew(0,,ODEF_HAS_MASSES);
  CMass *m=CAlloc(64*sizeof(CMass));
  CSpring *k=CAlloc(64*sizeof(CSpring));
  o->drag_v=0.05;
  o->drag_v2=0.08;
  o->drag_v3=0.003;
  o->acceleration_limit=5.1;
  for (i=0;i<64;i++) {
    QueIns(&m[i],o->last_mass);
    m[i].mass=1.0+i/17.0;
    m[i].drag_profile_factor=0.25+i/33.0;
    m[i].x=i/3.0; m[i].y=i%9; m[i].z=i%5;
    m[i].DxDt=(i-12)/7.0;
    m[i].DyDt=(23-i)/3.0;
    m[i].DzDt=i%3;
    QueIns(&k[i],o->last_spring);
    k[i].end1=&m[i]; k[i].end2=&m[(i+1)&63];
    k[i].rest_len=0.3+i/11.0;
    k[i].const=0.7+i/13.0;
  }
  m[0].flags=MSF_FIXED;
  ODEState2Internal(o);
  for (i=0;i<5;i++) {
    start=tS;
    for (j=0;j<32;j++)
      ODECallDerivative(o,0.0,o->state_internal,o->DstateDt);
    ost_times[i]=ToI64((tS-start)*1000000);
  }
  MemCpy(ost_ring,o->DstateDt,sizeof(ost_ring));
  ODEDel(o);
  Free(m); Free(k);
  "OSRING %X %X %X\n",ost_ring,ost_times,&ODECalcSprings;
}

U0 OSTDerivative(CMathODE *,F64 t,I64 cpu,F64 *state,F64 *dst)
{
  dst[cpu]=state[cpu]+t;
}

U0 OSTWorkers()
{
  I64 i;
  CMathODE *o=ODENew(mp_cnt);
  CTask **workers;
  Bool okay=TRUE;
  o->mp_derive=&OSTDerivative;
  for (i=0;i<mp_cnt;i++) o->state[i]=i+1.0;
  ODEMPWake(o);
  workers=o->slave_tasks;
  ODECallMPDerivative(o,2.0,o->state,o->DstateDt);
  ODEMPSleep(o);
  for (i=0;i<mp_cnt;i++)
    if (o->DstateDt[i]!=i+3.0) okay=FALSE;
  ODEMPWake(o);
  // Queue one last callback on CPU zero before asking the workers to sleep.
  o->mp_t=4.0;
  o->mp_not_done_flags=1;
  ODEMPSleep(o);
  okay=okay && o->slave_tasks==workers && !o->mp_not_done_flags &&
       o->DstateDt[0]==5.0;
  ODEDel(o);
  "ODE workers %d DONE\n",okay;
}
