Bool LineTimePlot(I64 *a,I64 x,I64 y,I64 z)
{
  a[0]++;
  a[1]+=x+y+z;
  return TRUE;
}

U0 LineTime()
{
  I64 i,j,t,a[2];
  for (j=0;j<7;j++) {
    a[0]=a[1]=0;
    t=GetTSC;
    for (i=0;i<1024;i++) {
      Line(a,0,0,0,251,117,-93,&LineTimePlot,0);
      Line(a,0,0,0,-93,251,117,&LineTimePlot,2);
      Line(a,0,0,0,117,-93,251,&LineTimePlot,3,1);
    }
    t=GetTSC-t;
    "Line ticks %d points %d sum %X\n",t,a[0],a[1];
  }
}
LineTime;
