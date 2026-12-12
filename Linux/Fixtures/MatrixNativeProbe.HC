// Fixed-point operations in Terry A. Davis's Adam/Gr/GrMath.HC.
I64 mx_data[16][32][16],mx_status[32],mx_times[6],mx_seed,mx_calls;
I64 *(*mx_mul)(I64 *dst,I64 *m1,I64 *m2);
I64 *(*mx_scale)(I64 *m,F64 s);

I64 MXNext()
{
  mx_seed=mx_seed*6364136223846793005+1442695040888963407;
  return mx_seed;
}

U0 MXCase(I64 i)
{
  I64 j,m[16],n[16],p[17],*q,*r,status=0;
  F64 angle=(i-16)/9.0,s=(i-15)/21.0;
  for (j=0;j<16;j++) {
    m[j]=MXNext>>30;
    n[j]=MXNext>>32;
  }
  if ((*mx_mul)(p,m,n)==p) status|=1;
  MemCpy(mx_data[0][i],p,128);
  q=Mat4x4MulMat4x4New(m,n);
  if (!MemCmp(p,q,128)) status|=2;
  Free(q);
  if (Mat4x4Equ(p,m)==p) status|=4;
  (*mx_mul)(p,p,n);
  MemCpy(mx_data[1][i],p,128);
  Mat4x4Equ(p,n);
  (*mx_mul)(p,m,p);
  MemCpy(mx_data[2][i],p,128);
  Mat4x4Equ(p,m);
  (*mx_mul)(p+1,p,n);
  MemCpy(mx_data[8][i],p+1,128);
  Mat4x4Equ(p+1,n);
  (*mx_mul)(p,m,p+1);
  MemCpy(mx_data[9][i],p,128);
  for (j=0;j<16;j++)
    m[j]=MXNext>>6;
  (*mx_mul)(p,m,n);
  MemCpy(mx_data[3][i],p,128);
  if ((*mx_scale)(m,s)==m) status|=8;
  MemCpy(mx_data[4][i],m,128);
  Mat4x4IdentEqu(m);
  if (Mat4x4TranslationEqu(m,i*53177,-i,7)==m) status|=16;
  if (Mat4x4RotX(m,angle)==m && Mat4x4RotY(m,-angle)==m &&
      Mat4x4RotZ(m,s)==m) status|=32;
  MemCpy(mx_data[5][i],m,128);
  if (Mat4x4TranslationAdd(m,-i*53177,31-i,-9)==m) status|=64;
  q=Mat4x4New(m);
  if (q!=m && !MemCmp(m,q,128)) status|=128;
  (*mx_scale)(q,s);
  MemCpy(mx_data[6][i],q,128);
  r=Mat4x4MulMat4x4New(m,q);
  MemCpy(mx_data[7][i],r,128);
  Free(r);
  Free(q);
  mx_status[i]=status;
}

U0 MXTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  mx_calls++;
  DCTransform(dc,x,y,z);
  *x+=91;
  *y-=7;
  *z+=13;
}

U0 MXReflect(CDC *dc,I64 *a,I64 i)
{
  I64 x=i*53233,y=7-i,z=-127;
  a[0]=dc->sym.sx;
  a[1]=dc->sym.sy;
  a[2]=dc->sym.sz;
  a[3]=dc->sym.snx;
  a[4]=dc->sym.sny;
  a[5]=dc->sym.snz;
  DCReflect(dc,&x,&y,&z);
  a[6]=x;
  a[7]=y;
  a[8]=z;
  a[9]=mx_calls;
  dc->thick=i-4;
  DCThickScale(dc);
  a[10]=dc->thick;
}

U0 MXPlane(I64 i,CDC *dc)
{
  CD3I32 p,q;
  I64 x=i*7+3,y=9-i,z=i-4,*a=mx_data[10][i];
  F64 d;
  mx_calls=0;
  dc->flags&=~DCF_TRANSFORMATION;
  a[11]=DCSymmetrySet(dc,x,y,x+3,y+i);
  a[12]=DCSymmetrySet(dc,x,y,x,y);
  MXReflect(dc,a,i);
  DCSymmetrySet(dc,0,0,0xBF000000+i,-i);
  a[13]=dc->sym.snx;
  a[14]=dc->sym.sny;
  a[15]=dc->sym.snz;
  DCSymmetrySet(dc,x,y,x+3,y+i);
  a=mx_data[11][i];
  a[11]=DCSymmetry3Set(dc,x,y,z,x+1,y-1,z+2,x+2,y-2,z+4);
  MXReflect(dc,a,i);
  DCSymmetry3Set(dc,0,i+1,0,0,0,0,0,0,1);
  a[13]=dc->sym.snx;
  a[14]=dc->sym.sny;
  a[15]=dc->sym.snz;
  a=mx_data[12][i];
  Mat4x4Equ(dc->r,mx_data[5][i]);
  dc->r_norm=(i-2)*0x36666666;
  dc->flags|=DCF_TRANSFORMATION;
  dc->transform=&MXTransform;
  a[11]=DCSymmetry3Set(dc,x,y,z,x+11,y-3,z-2,x-i,y+3,z+1);
  a[12]=DCSymmetry3Set(dc,x,y,z,x+1,y,z,x,y,z);
  MXReflect(dc,a,i);
  a=mx_data[13][i];
  p.x=MXNext; p.y=MXNext; p.z=MXNext;
  q.x=MXNext; q.y=MXNext; q.z=MXNext;
  a[0]=D3I32DistSqr(&p,&q);
  d=D3I32Dist(&p,&q);
  a[1]=d(I64);
  a[2]=D3I32NormSqr(&p);
  d=D3I32Norm(&p);
  a[3]=d(I64);
  p.x=x; p.y=y; p.z=z;
  q.x=z; q.y=x; q.z=y;
  a[4]=D3I32DistSqr(&p,&q);
  d=D3I32Dist(&p,&q);
  a[5]=d(I64);
  a[6]=D3I32NormSqr(&p);
  d=D3I32Norm(&p);
  a[7]=d(I64);
  // The squared norm is one less than (2^29+1)^2.
  MemSet(dc->r,0,128);
  dc->r[0]=(0x2000000000000000+37837)/37838;
  dc->r[5]=(0x800000000000+37836)/37837;
  DCMat4x4Set(dc,dc->r);
  a[8]=Mat4x4NormSqr65536(dc->r);
  a[9]=dc->r_norm;
  Mat4x4Equ(dc->r,mx_data[5][i]);
  a=mx_data[14][i];
  I64 *r=Mat4x4IdentNew;
  Mat4x4MulXYZ(r,&x,&y,&z);
  a[0]=x; a[1]=y; a[2]=z;
  a[3]=Mat4x4NormSqr65536(r);
  Free(r);
  Mat4x4MulXYZ(dc->r,&x,&y,&z);
  a[4]=x; a[5]=y; a[6]=z;
  DCMat4x4Set(dc,dc->r);
  a[7]=Mat4x4NormSqr65536(dc->r);
  a[8]=dc->r_norm;
  Mat4x4Equ(dc->r,mx_data[3][i]);
  DCMat4x4Set(dc,dc->r);
  a[9]=Mat4x4NormSqr65536(dc->r);
  a[10]=dc->r_norm;
  Mat4x4RotY(dc->r,(i-8)/31.0);
  Mat4x4RotZ(dc->r,(i-1)/11.0);
  Mat4x4RotX(dc->r,(i+3)/7.0);
  Mat4x4Equ(mx_data[15][i],dc->r);
  a[11]=DCSymmetry3Set(dc,x,y,z,1,2,3,7,8,9);
  a[12]=dc->sym.snx;
  a[13]=dc->sym.sny;
  a[14]=dc->sym.snz;
  a[15]=mx_calls;
}

U0 MXRun()
{
  I64 i,k,m[16],n[16],p[16];
  F64 start;
  CDC *dc=DCNew(8,8);
  mx_seed=81231;
  MemSet(mx_data,0,sizeof(mx_data));
  for (i=0;i<32;i++) MXCase(i);
  for (i=0;i<32;i++) MXPlane(i,dc);
  DCDel(dc);
  Mat4x4Equ(m,mx_data[5][5]);
  Mat4x4Equ(n,mx_data[5][19]);
  for (k=0;k<3;k++) {
    start=tS;
    for (i=0;i<1024;i++) (*mx_mul)(p,m,n);
    mx_times[k]=ToI64((tS-start)*1000000);
    start=tS;
    for (i=0;i<256;i++) {
      Mat4x4IdentEqu(p);
      Mat4x4RotX(p,0.125);
      Mat4x4RotY(p,0.375);
      Mat4x4RotZ(p,-0.625);
      (*mx_scale)(p,1.25);
    }
    mx_times[k+3]=ToI64((tS-start)*1000000);
  }
  "MXDATA %X %X %X\n",mx_data,mx_status,mx_times;
}

mx_mul=&Mat4x4MulMat4x4Equ;
mx_scale=&Mat4x4Scale;
