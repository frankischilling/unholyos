// Exercise Terry A. Davis's Sup1HDAudio/HDCfg.HC without starting the codec.
F64 hd_graph[12][48];
I64 hd_colors,hd_clean;

U0 HDGraphProbe()
{
  I64 i,inhibit=Fs->win_inhibit;
  MyMass *a,*b,*c,*d;
  MySpring *s;
  Fs->win_inhibit|=WIF_SELF_ODE;
  Init;
  a=PlaceMass(1);
  b=PlaceMass(2);
  c=PlaceMass(3);
  d=PlaceMass(4);
  a->x=6;   a->y=9;
  b->x=13;  b->y=13;  b->z=3;
  c->x=257; c->y=198; c->z=-3;
  d->x=590; d->y=459; d->z=3;
  a->DxDt=1.25; b->DyDt=-3.75; c->DzDt=2.2;
  b->mass=2.5;
  d->flags|=MSF_FIXED;
  a->type=AWT_MIXER;
  a->num_connects=2;
  a->connect_lst[0]=2;
  a->connect_lst[1]=3;
  c->type=AWT_SELECTOR;
  c->num_connects=1;
  c->connect_lst[0]=4;
  RedoSprings;
  hd_colors=0;
  s=ode->next_spring;
  while (s!=&ode->next_spring) {
    hd_colors=hd_colors*16+s->color;
    s=s->next;
  }
  ODEState2Internal(ode);
  ode->t=0;
  ode->h_min=ode->h_max=ode->h=0.003;
  for (i=0;i<24;i++) ode->state_scale[i]=1.0;
  for (i=0;i<12;i++) {
    if (i<4)
      ODEOneStep(ode);
    else {
      ODECallDerivative(ode,ode->t,ode->state_internal,ode->DstateDt);
      ODERK5OneStep(ode);
    }
    MemCpy(hd_graph[i],ode->state_internal,24*sizeof(F64));
    MemCpy(&hd_graph[i][24],ode->DstateDt,24*sizeof(F64));
  }
  CleanUp;
  Fs->win_inhibit=inhibit;
  hd_clean=Fs->next_ode==&Fs->next_ode;
  "HDGRAPH %X %X %X\n",hd_graph,&hd_colors,&hd_clean;
}

HDGraphProbe;
