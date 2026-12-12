// Callback sequences from Terry A. Davis's Adam/Gr/GrMath.HC.
I64 cv_data[22][32][8],cv_times[6],cv_seed,cv_stop,cv_count,*cv_inner;
I64 cv_before,cv_during;

I64 CVRand()
{
  cv_seed=cv_seed*6364136223846793005+1442695040888963407;
  return (cv_seed>>48)%79;
}

Bool CVPlot(I64 *a,I64 x,I64 y,I64 z)
{
  a[0]++;
  a[1]=a[1]*31+x;
  a[2]=a[2]*31+y;
  a[3]=a[3]*31+z;
  a[4]=x; a[5]=y; a[6]=z;
  return a[0]!=cv_stop;
}

Bool CVCount(U8 *,I64,I64,I64)
{
  cv_count++;
  return TRUE;
}

Bool CVHeap(I64 *a,I64,I64,I64)
{
  if (!a[0])
    cv_during=Fs->data_heap->used_u8s-cv_before;
  return ++a[0]!=cv_stop;
}

Bool CVNested(I64 *a,I64 x,I64 y,I64 z)
{
  if (!a[0])
    cv_inner[7]=Line(cv_inner,0,0,0,3,1,0,&CVPlot);
  return CVPlot(a,x,y,z);
}

U0 CVCase(I64 i,CD3I32 *c)
{
  I64 j,x=CVRand,y=CVRand,z=CVRand,x2=CVRand,y2=CVRand,z2=CVRand,
    n=i%10+2,step=i%5-2,*a;
  F64 angle=i/11.0,start=(i-11)/17.0,len=i/4.0;
  for (j=0;j<12;j++) {
    c[j].x=CVRand;
    c[j].y=CVRand;
    c[j].z=CVRand;
  }
  if (!i) MemSet(c,0,12*sizeof(CD3I32));
  cv_stop=0;
  a=cv_data[0][i];
  a[7]=Line(a,x,y,z,x2,y2,z2,&CVPlot,step,i%4);
  a=cv_data[1][i];
  a[7]=ClipLine(&x,&y,&x2,&y2,-37,-29,33,27);
  a[0]=x; a[1]=y; a[2]=x2; a[3]=y2;
  a=cv_data[2][i];
  a[7]=Circle(a,x,y,z,i*3-2,&CVPlot,step,start,len);
  a=cv_data[3][i];
  a[7]=Ellipse(a,x,y,z,i*3,37-i,&CVPlot,angle,step,start,len);
  a=cv_data[4][i];
  a[7]=RegPoly(a,x,y,z,41,57,i+1,&CVPlot);
  a=cv_data[5][i];
  a[7]=RegPoly(a,x,y,z,21,19,n,&CVPlot,angle,step,start,len);
  a=cv_data[6][i];
  a[7]=Bezier2(a,c,&CVPlot,i&1);
  a=cv_data[7][i];
  a[7]=Bezier3(a,c,&CVPlot,!(i&1));
  a=cv_data[8][i];
  a[7]=BSpline2(a,c,n,&CVPlot,FALSE);
  a=cv_data[9][i];
  a[7]=BSpline2(a,c,n,&CVPlot,TRUE);
  a=cv_data[10][i];
  a[7]=BSpline3(a,c,n,&CVPlot,FALSE);
  a=cv_data[11][i];
  a[7]=BSpline3(a,c,n,&CVPlot,TRUE);
  cv_stop=1+i;
  a=cv_data[12][i];
  a[7]=Line(a,7,-3,9,45+i,77-i,-33,&CVPlot);
  a=cv_data[13][i];
  a[7]=RegPoly(a,3,9,7,20,30,8,&CVPlot);
  a=cv_data[14][i];
  a[7]=Bezier3(a,c,&CVPlot);
  a=cv_data[15][i];
  a[7]=BSpline3(a,c,5,&CVPlot,TRUE);
  a=cv_data[16][i];
  cv_stop=i&2;
  cv_before=Fs->data_heap->used_u8s;
  a[7]=BSpline2(a,c,4+i%8,&CVHeap,i&1);
  a[1]=cv_during;
  a[2]=Fs->data_heap->used_u8s-cv_before;
  a[3]=a[0];
  cv_before=Fs->data_heap->used_u8s;
  a[0]=0;
  a[6]=BSpline3(a,c,4+i%8,&CVHeap,i&1);
  a[4]=cv_during;
  a[5]=Fs->data_heap->used_u8s-cv_before;
  cv_stop=0;
  a=cv_data[17][i];
  for (j=0;j<4;j++) {
    c[j].x=0x7FFFFFA0+CVRand;
    c[j].y=-0x7FFFFFA0+CVRand;
    c[j].z=CVRand;
  }
  a[7]=Bezier3(a,c,&CVPlot);
  a=cv_data[18][i];
  a[7]=Circle(a,x,y,z,0x20000000000001+i,&CVPlot,1,start,0.0);
  a=cv_data[19][i];
  a[7]=Bezier2(a,c,&CVPlot);
  // The nested line reaches (3,0,0) with its fixed step. Its fifth
  // callback supplies the exact endpoint (3,1,0).
  a=cv_data[20][i];
  cv_inner=cv_data[21][i];
  cv_stop=i;
  a[7]=Line(a,x,y,z,-29,26,91,&CVNested,1,i%4);
}

U0 CVRun()
{
  CD3I32 c[12];
  I64 i,j;
  F64 t;
  cv_seed=124679;
  MemSet(cv_data,0,sizeof(cv_data));
  for (i=0;i<32;i++) CVCase(i,c);
  for (i=0;i<4;i++) {
    c[i].x=CVRand; c[i].y=CVRand; c[i].z=CVRand;
  }
  cv_count=0;
  for (j=0;j<3;j++) {
    t=tS;
    for (i=0;i<128;i++) {
      Line(NULL,0,0,0,251,117,-93,&CVCount);
      Ellipse(NULL,3,9,7,61,93,&CVCount,0.375);
    }
    cv_times[j]=ToI64((tS-t)*1000000);
    t=tS;
    for (i=0;i<32;i++) BSpline3(NULL,c,7,&CVCount,TRUE);
    cv_times[3+j]=ToI64((tS-t)*1000000);
  }
  "CVDATA %X %X %X\n",cv_data,cv_times,&cv_count;
}
