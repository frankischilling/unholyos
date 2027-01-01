// Terry A. Davis's Adam/AMathODE.HC calls each derivative in the current step.
I64 odf_site[6],odf_calls,odf_mode,odf_heap[8][4],odf_cnt;
CTask *odf_self;

Bool ODFSite(I64 pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  if (h && off>0 && !StrCmp(h->str,name)) return TRUE;
  "ODE site %s %p\n",name,pc;
  return FALSE;
}

U0 ODFSlope(CMathODE *,F64,F64 *,F64 *dst)
{
  I64 i;
  if (odf_calls++==(odf_mode==7 || odf_mode==9))
    for (i=0;i<6;i++) odf_site[i]=Caller(i+1);
  dst[0]=1.0;
  if (odf_mode==8 || (odf_mode==9 && odf_calls==2)) throw('ODESlp',TRUE);
  asm {XOR EBX,EBX}
}

U0 ODFWorker(CMathODE *o,F64 t,I64 cpu,F64 *state,F64 *dst)
{
  odf_site[0]=Caller(1);
  odf_site[1]=Caller(2);
  if (o && cpu==Gs->num && t==3.0 && state==o->state && dst==o->DstateDt)
    odf_calls++;
  throw('ODESlp',TRUE);
}

Bool ODFCase(I64 mode)
{
  I64 noreg caught=0;
  I64 flags,worker=1<<Gs->num;
  CMathODE *o=ODENew(1);
  CTask *task=CAlloc(sizeof(CTask)),*save=sys_task_being_scrn_updated;
  F64 old=winmgr.ode_time;
  odf_mode=mode;
  odf_calls=0;
  MemSet(odf_site,0,sizeof(odf_site));
  QueInit(&task->next_ode);
  QueIns(o,task->last_ode);
  o->state[0]=o->state_internal[0]=o->state_scale[0]=1.0;
  o->tmp3[0]=o->DstateDt[0]=1.0;
  o->h=0.01;
  o->t_scale=0.0;
  o->derive=&ODFSlope;
  if (mode==7 || mode==9) {
    o->flags=ODEF_STARTED;
    o->base_t=tS-0.125;
    o->t_scale=o->h=1.0;
  }
  try {
    switch (mode) {
      case 0: ODECallDerivative(o,o->t,o->state_internal,o->DstateDt); break;
      case 1: ODEOneStep(o); break;
      case 2: ODERK4OneStep(o); break;
      case 3: ODECashKarp(o); break;
      case 4: ODERK5OneStep(o); break;
      case 5: case 8: case 9: ODEsUpdate(task); break;
      case 6: case 7: GrUpdateTaskODEs(task); break;
      case 10:
        o->mp_not_done_flags=worker;
        o->mp_t=3.0;
        o->mp_state=o->state;
        o->mp_DstateDt=o->DstateDt;
        o->mp_derive=&ODFWorker;
        ODEMPTask(o);
        break;
      case 11:
        o->flags=ODEF_HAS_MASSES;
        ODEsUpdate(task);
        break;
    }
  } catch {
    caught=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  winmgr.ode_time=old;
  sys_task_being_scrn_updated=save;
  flags=o->flags;
  worker&=o->mp_not_done_flags;
  o->flags&=~ODEF_BUSY;
  QueRem(o);
  ODEDel(o);
  Free(task);
  if (8<=mode<=10) {
    if (caught!='ODESlp') return FALSE;
    if (mode==10)
      return worker && odf_calls==1 && !flags && ODFSite(odf_site[0],"ODEMPTask") &&
             ODFSite(odf_site[1],"ODFCase");
    if (flags!=(ODEF_BUSY|ODEF_STARTED)) return FALSE;
  } else if (caught || flags&ODEF_BUSY) return FALSE;
  if (!ODFSite(odf_site[0],"ODECallDerivative")) return FALSE;
  if (mode==0)
    return odf_calls==1 && ODFSite(odf_site[1],"ODFCase");
  if (mode==1)
    return odf_calls==1 && ODFSite(odf_site[1],"ODEOneStep") && ODFSite(odf_site[2],"ODFCase");
  if (mode==2)
    return odf_calls==4 && ODFSite(odf_site[1],"ODERK4OneStep") && ODFSite(odf_site[2],"ODFCase");
  if (mode==3 || mode==4 || mode==7 || mode==9) {
    if (!ODFSite(odf_site[1],"ODECashKarp")) return FALSE;
    if (mode==3) return odf_calls==5 && ODFSite(odf_site[2],"ODFCase");
    if (!ODFSite(odf_site[2],"ODERK5OneStep")) return FALSE;
    if (mode==4) return odf_calls==5 && ODFSite(odf_site[3],"ODFCase");
    if (!ODFSite(odf_site[3],"ODEsUpdate")) return FALSE;
    if (mode==9) return odf_calls==2 && ODFSite(odf_site[4],"ODFCase");
    return odf_calls>=7 && ODFSite(odf_site[4],"GrUpdateTaskODEs") &&
           ODFSite(odf_site[5],"ODFCase");
  }
  if (mode==6 && !ODFSite(odf_site[2],"GrUpdateTaskODEs")) return FALSE;
  return odf_calls==1 && ODFSite(odf_site[1],"ODEsUpdate") &&
         ODFSite(odf_site[2+(mode==6)],"ODFCase");
}

U0 ODFChange(CMathODE *o,F64 t,F64 *state,F64 *dst)
{
  state[0]=t+2.0;
  dst[0]=3.0;
  o->t=1.0;
  o->h=0.25;
  o->state_internal=o->tmp6;
  o->DstateDt=o->tmp7;
  o->n_internal=2;
  o->tmp6[0]=10.0;
  o->tmp6[1]=15.0;
  o->tmp7[0]=4.0;
  o->tmp7[1]=-8.0;
}

Bool ODFEuler()
{
  CMathODE *o=ODENew(2);
  F64 *state=o->state_internal,*dst=o->DstateDt;
  Bool okay;
  o->n_internal=1;
  o->derive=&ODFChange;
  ODEOneStep(o);
  // Lex.HC rounds the literal 1.25 one bit above the stored sum.
  okay=state[0]==2.0 && dst[0]==3.0 && o->t(I64)==0x3FF4000000000000 &&
       o->h(I64)==0x3FD0000000000001 &&
       o->tmp6[0]==11.0 && o->tmp6[1]==13.0;
  ODEDel(o);
  return okay;
}

F64 *odf_swap;
I64 odf_hash;

U0 ODFStage(CMathODE *o,F64 t,F64 *state,F64 *dst)
{
  I64 i;
  odf_hash=(odf_hash^t(I64))*0x100000001B3;
  for (i=0;i<2;i++) {
    odf_hash=(odf_hash^state[i](I64))*0x100000001B3;
    dst[i]=t-state[i];
  }
  if (!odf_calls++) {
    o->n_internal=1;
    o->array_base=odf_swap;
    ODERstPtrs(o);
    o->h=4.0;
  }
  o->t+=1.0;
}

Bool ODFKarp()
{
  CMathODE *o=ODENew(2);
  F64 *base=o->array_base;
  I64 i;
  odf_calls=odf_hash=0;
  odf_swap=CAlloc(12*2*sizeof(F64));
  o->state_internal[0]=2.0;
  o->state_internal[1]=-4.0;
  o->DstateDt[0]=3.0;
  o->DstateDt[1]=-1.0;
  o->h=0.25;
  o->t=1.0;
  o->derive=&ODFStage;
  ODECashKarp(o);
  o->array_base=base;
  o->n_internal=2;
  ODERstPtrs(o);
  for (i=0;i<2;i++) {
    odf_hash=(odf_hash^o->tmp6[i](I64))*0x100000001B3;
    odf_hash=(odf_hash^o->tmp7[i](I64))*0x100000001B3;
  }
  for (i=0;i<24;i++)
    if (odf_swap[i](I64)) break;
  Free(odf_swap);
  ODEDel(o);
  return i==24 && odf_calls==5 && odf_hash==0x17AC9357A81B516F;
}

U0 ODFLog(U8 *p)
{
  I64 j;
  if (!p || Fs!=odf_self) return;
  if ((j=odf_cnt++)<8) {
    odf_heap[j][0]=Caller(1);
    odf_heap[j][1]=Caller(2);
    odf_heap[j][2]=Caller(3);
    odf_heap[j][3]=Caller(4);
  }
}

Bool ODFHeap()
{
  I64 i;
  CMathODE *o;
  CMass *a=CAlloc(sizeof(CMass));
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  odf_self=Fs;
  odf_cnt=0;
  ext[EXT_HEAPLOG_MALLOC]=ext[EXT_HEAPLOG_FREE]=&ODFLog;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  o=ODENew(1,,ODEF_HAS_MASSES);
  QueIns(a,o->last_mass);
  ODEState2Internal(o);
  QueRem(a);
  ODEDel(o);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  odf_self=NULL;
  Free(a);
  if (odf_cnt!=8) return FALSE;
  for (i=0;i<8;i++) {
    if (i<4) {
      if (!ODFSite(odf_heap[i][0],"MAlloc")) return FALSE;
    } else if (!ODFSite(odf_heap[i][0],"Free")) return FALSE;
    if (i<2 && !ODFSite(odf_heap[i][1],"CAlloc")) return FALSE;
    if (i<3) {
      if (!ODFSite(odf_heap[i][1+(i<2)],"ODENew")) return FALSE;
    } else if (i<5) {
      if (!ODFSite(odf_heap[i][1],"ODEState2Internal")) return FALSE;
    } else if (!ODFSite(odf_heap[i][1],"ODEDel")) return FALSE;
    if (!ODFSite(odf_heap[i][2+(i<2)],"ODFHeap")) return FALSE;
  }
  return TRUE;
}

// Check times and all twelve arrays against Terry A. Davis's Adam/AMathODE.HC.
I64 odg_n,odg_calls,odg_hash;
U0 ODGridSlope(CMathODE *,F64 t,F64 *state,F64 *dst)
{
  I64 i;
  odg_calls++;
  if (odg_calls>160) throw('Over',TRUE);
  odg_hash=(odg_hash^t(U64))*0x100000001B3;
  for (i=0;i<odg_n;i++)
    dst[i]=state[(i+1)%odg_n]-t;
}
Bool ODGrid()
{
  I64 i,j,k,s,tries=0,steps=0,loops=0;
  U64 *array,result=0;
  F64 tol;
  CMathODE *o;
  for (k=0;k<6;k++) {
    odg_n=(1<<k)+k;
    for (j=0;j<5;j++) {
      tol=1.0;
      for (i=0;i<3*j;i++) tol/=10;
      odg_hash=0;
      for (s=0;s<16;s++) {
        o=ODENew(odg_n,tol);
        o->derive=&ODGridSlope;
        o->t=(s-4)/9.0;
        o->h=(s+1)/8.0;
        o->h_min=1e-7;
        o->h_max=3.0;
        if (!s) o->h_min=o->h_max=o->h;
        odg_calls=0;
        MemSet(o->array_base,0,12*odg_n*8);
        for (i=0;i<odg_n;i++) {
          o->state_internal[i]=(i-s)/7.0;
          o->state_scale[i]=0.125+(i+1)/3.0;
        }
        ODECallDerivative(o,o->t,o->state_internal,o->DstateDt);
        ODERK5OneStep(o);
        array=o->array_base;
        for(i=0;i<12*odg_n;i++)
          odg_hash=(odg_hash^array[i])*0x100000001B3;
        odg_hash=(odg_hash^o->h(U64))*0x100000001B3;
        odg_hash=(odg_hash^o->t(U64))*0x100000001B3;
        steps++;
        tries+=odg_calls;
        if (odg_calls>6) loops++;
        ODEDel(o);
      }
      result=(result^odg_hash)*0x100000001B3;
    }
  }
  return steps==480 && tries==5265 && loops==294 && result==0x3BAB4C66CCB0608C;
}

U0 ODEFrames()
{
  I64 i,bits=0;
  U8 *sp=GetRSP;
  PUSHFD
  CLI
  for (i=0;i<12;i++)
    if (ODFCase(i)) bits|=1<<i;
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) && ODFHeap) bits|=4096;
  if (ODFEuler) bits|=16384;
  if (ODFKarp) bits|=32768;
  POPFD
  if (ODGrid) bits|=65536;
  if (sp==GetRSP) bits|=8192;
  "ODE frames %X DONE\n",bits;
}

ODEFrames;
