// Exercise the desktop's public functions from Terry A. Davis's Adam/AMath.HC.
F64 am_data[16][32];
I64 am_status[16],am_times[3];
F64 am_sine[128][3];

U0 AMVector(I64 i,F64 a,F64 b)
{
  F64 *p=am_data[i];
  I64 s=0;
  Complex u,v,w,z[3];
  R2P(p,p+1,a,b);
  P2R(p+2,p+3,p[0],p[1]);
  R2P(p+4,,a,b);
  P2R(,p+5,a,b);
  p[6]=Wrap(a);
  p[7]=Wrap(a,b);
  p[8]=ASin(a);
  p[9]=ACos(a);
  p[10]=Sinh(a);
  p[11]=Cosh(a);
  if (CEqu(&u,a,b)==&u) s|=1;
  CEqu(&v,b,a);
  if (CAdd(&w,&u,&v)==&w) s|=2;
  p[12]=w.x; p[13]=w.y;
  if (CSub(&w,&u,&v)==&w) s|=4;
  p[14]=w.x; p[15]=w.y;
  if (CMul(&w,&u,&v)==&w) s|=8;
  p[16]=w.x; p[17]=w.y;
  if (CDiv(&w,&u,&v)==&w) s|=16;
  p[18]=w.x; p[19]=w.y;
  if (CCopy(&w,&u)==&w && CScale(&w,b)==&w) s|=32;
  p[20]=w.x; p[21]=w.y;
  CMul(&w,&w,&v);
  p[22]=w.x; p[23]=w.y;
  CEqu(z,1,2);
  CEqu(z+1,-0.75,3);
  CEqu(z+2,b,a);
  if (CPoly(&w,3,z,&u)==&w) s|=64;
  p[24]=w.x; p[25]=w.y;
  CPoly(&w,-1,z,&u);
  p[26]=w.x; p[27]=w.y;
  R2P(p+28,p+28,a,b);
  P2R(p+29,p+29,a,b);
  CMul(&v,&u,&v);
  p[30]=v.x; p[31]=v.y;
  if (DistSqrI64(0x7FFFFFFFFFFFFFFF,0,-1,3)==9) s|=128;
  am_status[i]=s;
}

U0 AMVectors()
{
  I64 i,k;
  Complex z[3],x,y;
  CSndWaveCtrl *swc=SndWaveCtrlNew(8000,32,1);
  F64 start;
  AMVector(0,0,0);
  AMVector(1,0x8000000000000000(F64),1);
  AMVector(2,-1,2);
  AMVector(3,1,-2);
  AMVector(4,3,4);
  AMVector(5,-3,-4);
  AMVector(6,0.5,-0.875);
  AMVector(7,-0.125,0.625);
  AMVector(8,0x3FEFFFFFFFFFFFFF(F64),0x3FF0000000000001(F64));
  AMVector(9,0x3FF0000000000001(F64),0xBFF0000000000001(F64));
  AMVector(10,0x400921FB54442D18(F64),-1.5);
  AMVector(11,0xC01921FB54442D18(F64),3.5);
  AMVector(12,0x3FD5555555555555(F64),0x3FB999999999999A(F64));
  AMVector(13,0xBFE921FB54442D18(F64),0x40123456789ABCDE(F64));
  AMVector(14,0x0010000000000000(F64),1);
  AMVector(15,0x7FF8000000000023(F64),2.25);
  CEqu(z,1,2);
  CEqu(z+1,-3,4);
  CEqu(z+2,0.5,-0.25);
  CEqu(&x,2,1);
  for (k=0;k<3;k++) {
    start=tS;
    for (i=0;i<16384;i++) CPoly(&y,3,z,&x);
    am_times[k]=ToI64((tS-start)*1000000);
  }
  // Resume a sine at both slopes, including values outside the amplitude.
  for (i=0;i<128;i++) {
    swc->last_y=(i%64-32)/28.0*I32_MAX;
    if (i<64)
      swc->last_dydt=1.0;
    else
      swc->last_dydt=-1.0;
    SndWaveAddBuf(swc,NULL,0,440.0,WF_SINE);
    am_sine[i][0]=swc->phase;
    am_sine[i][1]=swc->last_y;
    am_sine[i][2]=swc->last_dydt;
  }
  SndWaveCtrlDel(swc);
  "AMDATA %X %X %X\n",am_data,am_status,am_times;
}

AMVectors;
