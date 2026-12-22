// Circle and Ellipse callbacks in Terry A. Davis's Adam/Gr/GrMath.HC.
I64 arc_stop,arc_nested;

Bool ArcStop(I64 *a,I64 x,I64 y,I64 z)
{
  a[0]++;
  a[1]+=x;
  a[2]+=y;
  a[3]+=z;
  return a[0]!=arc_stop;
}

Bool ArcOuter(I64 *a,I64 x,I64 y,I64 z)
{
  I64 b[4];
  MemSet(b,0,sizeof(b));
  if (!Circle(b,4,-2,6,7,&ArcStop,-1) && b[0]==arc_stop && b[3]==6*arc_stop)
    arc_nested++;
  return ArcStop(a,x,y,z);
}

U0 ArcCallbackProbe()
{
  I64 a[4],checks=0,step=0x8000000000000000;
  arc_stop=3;
  MemSet(a,0,sizeof(a));
  if (!Circle(a,1,2,3,5,&ArcStop,step) &&
      a[0]==3 && a[1]==18 && a[2]==6 && a[3]==9)
    checks|=1;
  MemSet(a,0,sizeof(a));
  arc_stop=1;
  if (!Ellipse(a,1,2,3,5,9,&ArcStop,0,step) &&
      a[0]==1 && a[1]==6 && a[2]==2 && a[3]==3)
    checks|=2;
  MemSet(a,0,sizeof(a));
  if (Circle(a,1,2,3,5,&ArcStop,step,0,-1.0) &&
      Ellipse(a,1,2,3,5,9,&ArcStop,0,step,0,-1.0) && !a[0])
    checks|=4;
  arc_stop=7;
  arc_nested=0;
  if (!Ellipse(a,1,2,3,5,9,&ArcOuter,0.375,-2) &&
      a[0]==7 && a[3]==21 && arc_nested==7)
    checks|=8;
  "Arc checks %X DONE\n",checks;
}

ArcCallbackProbe;
