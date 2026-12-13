// Exercise imports from Terry A. Davis's Adam/AMathODE.HC in both forms.
U0 ODEImportProbe()
{
  I64 checks=0;
  CMathODE *o=ODENew(2);
  CMass *a=CAlloc(sizeof(CMass)),*m;
  CSpring *s;

  if (o->n==2 && !o->flags && o->max_tolerance==1e-6 && o->win_task==Fs)
    checks|=1;
  if (ODESize(o)==MSize2(o)+MSize2(o->state)+MSize2(o->array_base))
    checks|=2;
  if (!ODEPause(o) && ODEPause(o,FALSE) && !ODEPause(o,FALSE))
    checks|=4;
  a->x=1.5;
  QueIns(a,o->last_mass);
  m=NULL; s=1;
  MassOrSpringFind(o,&m,&s,1.5,0);
  if (m==a && !s && MassFind(o,1.5,0)==a)
    checks|=8;
  QueRem(a);
  Free(a);
  ODEDel(o);
  if (!ODEPause(NULL) && !ODESize(NULL))
    checks|=16;
  o=ODENew(0,,ODEF_HAS_MASSES);
  if (o->max_tolerance==1e-6 && o->flags==ODEF_HAS_MASSES)
    checks|=32;
  ODEDel(o);
  if (LowPass1(0.5,2.0,4.0)==LowPass1(0.5,2.0,4.0,1.0))
    checks|=64;
  "ODE imports %X DONE\n",checks;
}
ODEImportProbe;
