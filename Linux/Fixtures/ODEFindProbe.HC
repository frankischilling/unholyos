// Nearest masses and spring midpoints in Terry A. Davis's Adam/AMathODE.HC.
I64 ofd[128][3],ofd_time[5],ofd_sum;

U0 OFDRun()
{
  I64 i,j,k;
  F64 x,y,z,start;
  CMathODE *o=ODENew(0,,ODEF_HAS_MASSES);
  CMass *m=CAlloc(48*sizeof(CMass)),*best;
  CSpring *s=CAlloc(48*sizeof(CSpring)),*near;
  for (i=0;i<4;i++)
    QueIns(&m[i],o->last_mass);
  for (i=0;i<2;i++) {
    QueIns(&s[i],o->last_spring);
    s[i].end1=&m[i*2];
    s[i].end2=&m[i*2+1];
  }
  for (i=0;i<128;i++) {
    x=(i-64)/23.0;
    y=(i%9-4)/17.0;
    z=(27-i)/29.0;
    for (j=0;j<4;j++) {
      m[j].x=x+(i+1)/11.0;
      m[j].y=y-(i+2)/13.0;
      m[j].z=z+7.0/(i+3);
    }
    m[1].x(I64)+=i%5-2;
    m[2].y(I64)+=i%7-3;
    m[3].z(I64)+=i%11-5;
    ofd[i][0]=(MassFind(o,x,y,z)(I64)-m(I64))/sizeof(CMass);
    ofd[i][1]=(SpringFind(o,x,y,z)(I64)-s(I64))/sizeof(CSpring);
    MassOrSpringFind(o,&best,&near,x,y,z);
    if (best)
      ofd[i][2]=(best(I64)-m(I64))/sizeof(CMass);
    else
      ofd[i][2]=4+(near(I64)-s(I64))/sizeof(CSpring);
  }
  for (i=0;i<48;i++) {
    if (i>=4)
      QueIns(&m[i],o->last_mass);
    if (i>=2)
      QueIns(&s[i],o->last_spring);
    m[i].x=i/7.0;
    m[i].y=i%9;
    m[i].z=i%5;
    s[i].end1=&m[i];
    s[i].end2=&m[(i+1)%48];
  }
  ODERenum(o);
  ofd_sum=0;
  for (k=0;k<5;k++) {
    start=tS;
    for (i=0;i<64;i++) {
      MassOrSpringFind(o,&best,&near,i/11.0,i%7,i%3);
      if (best)
        ofd_sum+=best->num;
      else
        ofd_sum+=48+near->num;
    }
    ofd_time[k]=ToI64((tS-start)*1000000);
  }
  ODEDel(o);
  Free(s);
  Free(m);
  "OFDRESULT %X %X %X\n",ofd,ofd_time,&ofd_sum;
}
