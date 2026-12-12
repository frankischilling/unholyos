// Test output order and aliases in Terry A. Davis's Adam/AMath.HC.
I64 ac_flags,ac_times[5];
F64 ac_values[16][16],ac_plane[64][2];

U0 ACVector(I64 i,F64 a,F64 b)
{
  Complex z[4],v,w;
  F64 *p=ac_values[i];
  CEqu(z,1.125,-3);
  CEqu(z+1,-2.75,0.125);
  CEqu(z+2,0.3333333333333333,0.25);
  CEqu(z+3,-1.5,-2);
  CEqu(&v,a,b);
  CPoly(&v,4,z,&v);
  p[0]=v.x; p[1]=v.y;
  CEqu(&v,a,b);
  CPoly(z+2,4,z,&v);
  p[2]=z[2].x; p[3]=z[2].y;
  CPoly(&w,1,z,&v);
  p[4]=w.x; p[5]=w.y;
  CPoly(&w,0,NULL,NULL);
  p[6]=w.x; p[7]=w.y;
  CDiv(&v,&v,z);
  p[8]=v.x; p[9]=v.y;
  CDiv(z,&v,z);
  p[10]=z[0].x; p[11]=z[0].y;
  CEqu(&v,a,b);
  CDiv(&v,&v,&v);
  p[12]=v.x; p[13]=v.y;
  CCopy(z+1,z);
  CCopy(&z[1].y,&z[1]);
  p[14]=z[1].y; p[15]=z[2].x;
}

U0 ACRegisters()
{
  F64 x,y;
  I64 r;
  SetRAX(37);
  R2P(,,0,0);
  r=GetRAX;
  if (r==37) ac_flags|=1;
  SetRAX(39);
  P2R(,,0,0);
  r=GetRAX;
  if (r==39) ac_flags|=2;
  R2P(&x,&y,3,4);
  r=GetRAX;
  if (r==x(I64) && x==5.0) ac_flags|=4;
  R2P(,&x,3,4);
  r=GetRAX;
  if (r==x(I64) && x==y) ac_flags|=8;
  R2P(&x,&x,3,4);
  r=GetRAX;
  if (r==x(I64) && x==5.0) ac_flags|=16;
  P2R(&x,&y,5,0.75);
  r=GetRAX;
  if (r==y(I64)) ac_flags|=32;
  P2R(&x,,5,0.75);
  r=GetRAX;
  if (r==x(I64)) ac_flags|=64;
  P2R(&x,&x,5,0.75);
  r=GetRAX;
  if (r==x(I64) && x==y) ac_flags|=128;
}

// Evaluate the two polynomials from Demo/Graphics/PoleZeros.HC.
U0 ACPlane()
{
  I64 i,j,k;
  F64 start;
  Complex z[2],p[2],v,num,denom,q;
  CEqu(z,10,0);
  CEqu(z+1,-30,0);
  CEqu(p,-20,-15);
  CEqu(p+1,-20,15);
  for (k=0;k<5;k++) {
    start=tS;
    for (i=0;i<8192;i++) {
      j=i&63;
      CEqu(&v,j-32,(j*7)%31-15);
      CPoly(&num,2,z,&v);
      CPoly(&denom,2,p,&v);
      CDiv(&q,&num,&denom);
      R2P(&ac_plane[j][0],&ac_plane[j][1],q.x,q.y);
    }
    ac_times[k]=ToI64((tS-start)*1000000);
  }
}

U0 ACProbe()
{
  I64 i;
  ac_flags=0;
  ACRegisters;
  for (i=0;i<12;i++) ACVector(i,(i-5)/3.0,(i%5-2)/7.0);
  ACVector(12,0,0);
  ACVector(13,0x8000000000000000(F64),0);
  ACVector(14,0x0010000000000000(F64),-1.25);
  ACVector(15,0x7FF8000000000023(F64),3.5);
  ACPlane;
  "ACREG %X %X %X\n",ac_values,ac_plane,&ac_flags;
}

ACProbe;
