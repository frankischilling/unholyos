// Bool arguments in Terry A. Davis's GrMath.HC and GrPrimatives.HC.
I64 curve_vals[10]={0,1,2,3,128,255,256,257,-1,-256};

Bool CurveFlagPlot(I64 *hash,I64 x,I64 y,I64 z)
{
  *hash=((*hash*31+x)*31+y)*31+z;
  return TRUE;
}

I64 CurveFlagDraw(CDC *dc,CD3I32 *p,I64 kind,I64 flag)
{
  I64 i,hash=1,res;
  DCFill(dc,WHITE);
  dc->color=RED;
  switch (kind) {
    case 0: res=Bezier2(&hash,p,&CurveFlagPlot,flag); break;
    case 1: res=Bezier3(&hash,p,&CurveFlagPlot,flag); break;
    case 2: res=BSpline2(&hash,p,4,&CurveFlagPlot,flag); break;
    case 3: res=BSpline3(&hash,p,4,&CurveFlagPlot,flag); break;
    case 4: res=Gr2BSpline(dc,p,4,flag); break;
    case 5: res=Gr3BSpline(dc,p,4,flag); break;
    case 6: res=Gr2BSpline3(dc,p,4,flag); break;
    case 7: res=Gr3BSpline3(dc,p,4,flag); break;
  }
  if (kind>=4)
    for (i=0;i<dc->width_internal*dc->height;i++)
      hash=hash*31+dc->body[i];
  return hash*31+res;
}

Bool CurveLinePlot(I64 *a,I64 x,I64 y,I64 z)
{
  a[0]++;
  a[1]=x; a[2]=y; a[3]=z;
  return a[0]!=a[4];
}

I64 CurveLineCases(CDC *dc)
{
  I64 a[5],m=0x8000000000000000,res=0;
  MemSet(a,0,sizeof(a));
  if (Line(a,0,0,0,m,3,1,&CurveLinePlot) &&
      a[0]==5 && a[1]==m && a[2]==3 && a[3]==1)
    res|=1;
  a[0]=0;
  if (Line(a,0,0,0,1,m,-4,&CurveLinePlot,2) &&
      a[0]==3 && a[1]==1 && !a[2] && a[3]==-4)
    res|=2;
  a[0]=0;
  if (Line(a,0,0,0,-3,1,m,&CurveLinePlot,0,1) &&
      a[0]==3 && a[1]==-3 && !a[2] && !a[3])
    res|=4;
  a[0]=0; a[4]=3;
  if (!Line(a,0,0,0,11,-2,1,&CurveLinePlot,3,1) &&
      a[0]==3 && a[1]==7 && a[2]==-2 && !a[3])
    res|=8;
  a[0]=0; a[4]=0;
  if (Line(a,0,0,0,3,1,0,&CurveLinePlot,0) &&
      a[0]==4 && a[1]==3 && !a[2] && !a[3])
    res|=16;
  a[0]=0;
  if (Line(a,0,0,0,0x100000000,0,0,&CurveLinePlot,0x100000000) &&
      a[0]==1 && !a[1])
    res|=32;
  DCFill(dc,WHITE);
  dc->color=RED;
  dc->thick=1;
  if (GrLine3(dc,3,4,0,7,4,m,1,1) && GrPeek(dc,4,4)==RED &&
      GrPeek(dc,7,4)==RED && GrPeek(dc,3,4)==WHITE)
    res|=64;
  dc->thick=3;
  if (GrLine3(dc,5,9,0,5,16,m) && GrPeek(dc,4,12)==RED &&
      GrPeek(dc,6,12)==RED && GrPeek(dc,7,12)==WHITE)
    res|=128;
  return res;
}

U0 CurveFlagsProbe()
{
  CDC *dc=DCNew(32,32);
  CD3I32 p[4];
  I64 i,j,off,on,v,masks[8],bad=0;
  p[0].x=2;  p[0].y=3;  p[0].z=1;
  p[1].x=27; p[1].y=6;  p[1].z=5;
  p[2].x=21; p[2].y=29; p[2].z=3;
  p[3].x=3;  p[3].y=23; p[3].z=7;
  for (i=0;i<8;i++) {
    off=CurveFlagDraw(dc,p,i,0);
    on=CurveFlagDraw(dc,p,i,1);
    masks[i]=0;
    for (j=0;j<10;j++) {
      v=CurveFlagDraw(dc,p,i,curve_vals[j]);
      if (v==on)
        masks[i]|=1<<j;
      if (on==off || v!=on && v!=off)
        bad|=1<<i;
    }
  }
  v=CurveLineCases(dc);
  DCDel(dc);
  "Curve flags %X %X %X %X %X %X %X %X %X %X DONE\n",
    masks[0],masks[1],masks[2],masks[3],masks[4],masks[5],masks[6],masks[7],bad,v;
}
CurveFlagsProbe;
