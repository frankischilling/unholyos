// Exercise the CD3 calls in Terry A. Davis's Adam/AMathODE.HC.
F64 of_result[128][10];
I64 of_times[5],of_stack;

U0 OFRun()
{
  I64 i,j,top=Fstsw>>11&7;
  U16 control=Fstcw;
  F64 start;
  CMathODE *o=ODENew(0,,ODEF_HAS_MASSES);
  CMass *m=CAlloc(128*sizeof(CMass));
  CSpring *k=CAlloc(256*sizeof(CSpring));
  o->drag_v=0.03; o->drag_v2=0.007; o->drag_v3=0.001;
  o->acceleration_limit=8.25;
  for (i=0;i<128;i++) {
    QueIns(&m[i],o->last_mass);
    m[i].mass=i%11/7.0;
    m[i].drag_profile_factor=i%5/3.0;
    m[i].x=i%16/3.0; m[i].y=i/16; m[i].z=i%7/11.0;
    m[i].DxDt=(i-32)/17.0; m[i].DyDt=i%6-2;
    m[i].DzDt=(i-100)/29.0;
    if (!(i%17)) m[i].flags=MSF_FIXED;
  }
  for (i=0;i<256;i++) {
    QueIns(&k[i],o->last_spring);
    k[i].end1=&m[i&127];
    if (i<128) k[i].end2=&m[(i+1)&127];
    else k[i].end2=&m[(i+16)&127];
    k[i].rest_len=i%13/7.0; k[i].const=i%19/3.0;
    k[i].flags=(i>>2)&6;
  }
  k[0].flags=SSF_INACTIVE;
  k[0].f=k[0].displacement=7.0;
  k[1].end2=k[1].end1;
  k[2].const=0.0;
  k[3].rest_len=0.0;
  m[6].x=m[5].x; m[6].y=m[5].y; m[6].z=m[5].z;
  ODEState2Internal(o);
  for (i=0;i<5;i++) {
    start=tS;
    for (j=0;j<128;j++)
      ODECallDerivative(o,0.0,o->state_internal,o->DstateDt);
    of_times[i]=ToI64((tS-start)*1000000);
  }
  for (i=0;i<128;i++) {
    MemCpy(of_result[i],m[i].DstateDt,sizeof(COrder2D3));
    of_result[i][6]=k[i].f;
    of_result[i][7]=k[i].displacement;
    of_result[i][8]=k[i+128].f;
    of_result[i][9]=k[i+128].displacement;
  }
  ODEDel(o);
  Free(m); Free(k);
  of_stack=control==Fstcw && top==(Fstsw>>11&7);
  "OFFORCE %X %X %X\n",of_result,of_times,&of_stack;
}
