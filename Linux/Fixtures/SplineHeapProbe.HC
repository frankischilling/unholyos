// Terry A. Davis's Adam/Gr/GrMath.HC and GrPrimatives.HC.
CHeapCtrl *sp_empty;
I64 sp_transforms,sp_inner,sp_outer;
CD3I32 *sp_end;

U0 SPTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  if (dc && x && y && z)
    sp_transforms++;
  Fs->data_heap=sp_empty;
}

Bool SPCount(U8 *,I64,I64,I64)
{
  return ++sp_inner<3;
}

Bool SPPlot(I64 *a,I64 x,I64 y,I64 z)
{
  CD3I32 p[3];
  if (!sp_outer++) {
    MemSet(p,0,sizeof(p));
    p[1].x=6;
    p[2].y=12;
    if (Bezier2(NULL,p,&SPCount) || sp_inner!=3) return FALSE;
    sp_end->x=17;
    sp_end->y=-36;
    sp_end->z=7;
  }
  a[0]=x;
  a[1]=y;
  a[2]=z;
  return x!=17;
}

Bool SPRound(I64 *a,I64 x,I64 y,I64 z)
{
  if (x!=y || x!=z) return FALSE;
  if (a[0]<3)
    a[1+a[0]]=x;
  return ++a[0]<4;
}

U0 SplineHeapProbe()
{
  CDC *dc=DCNew(16,16);
  CHeapCtrl *save=Fs->data_heap,*temp=HeapCtrlInit(,Fs,save->bp);
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CD3I32 p[4];
  I64 i,bits=0,flags=dc->flags,a[4],base,add;
  F64 x,d;
  U16 cw=Fstcw,after;
  Bool res,single=SingleUser(TRUE),raw=Raw(TRUE);
  sp_empty=HeapCtrlInit(,Fs,bp);
  MemSet(p,0,sizeof(p));
  DCFill(dc,WHITE);
  dc->color=RED;
  dc->transform=&SPTransform;
  for (i=0;i<13;i++) {
    dc->flags=flags;
    if (2<=i<=3 || i==6 || 8<=i<=11) dc->flags|=DCF_TRANSFORMATION;
    if (4<=i<=5 || 7<=i<=9) dc->flags|=DCF_SYMMETRY;
    sp_transforms=0;
    try {
      if (8<=i<=11) Fs->data_heap=temp;
      else Fs->data_heap=sp_empty;
      switch (i) {
        case 0: BSpline2(NULL,p,4,&SPCount); break;
        case 1: BSpline3(NULL,p,4,&SPCount,TRUE); break;
        case 2: Gr2Bezier3(dc,p); break;
        case 3: Gr3Bezier3(dc,p); break;
        case 4: Gr2BSpline3(dc,p,4); break;
        case 5: Gr3BSpline3(dc,p,4); break;
        case 6: Gr2BSpline3(dc,NULL,0); break;
        case 7: Gr3BSpline3(dc,NULL,0); break;
        case 8: Gr2Bezier3(dc,p); break;
        case 9: Gr3Bezier3(dc,p); break;
        case 10: Gr2BSpline3(dc,p,4); break;
        case 11: Gr3BSpline3(dc,p,4,TRUE); break;
        case 12: GrFloodFill(dc,0,0,TRUE); break;
      }
      Fs->data_heap=save;
    } catch {
      Fs->data_heap=save;
      if (Fs->except_ch=='OutMem' && !sp_empty->used_u8s &&
          sp_transforms==3*(i==8)+4*(9<=i<=11) &&
          (!(8<=i<=11) || !(dc->flags&DCF_TRANSFORMATION)) &&
          (i!=12 || dc->flags&DCF_FILL_NOT_COLOR && dc->color2==RED))
        bits|=1<<i;
      Fs->catch_except=TRUE;
    }
  }
  dc->flags=flags;
  if (!BSpline2(NULL,NULL,2,&SPCount) && !BSpline3(NULL,NULL,0,&SPCount) &&
      GrPeek(dc,0,0)==WHITE)
    bits|=0x2000;
  HeapCtrlDel(temp);
  HeapCtrlDel(sp_empty);
  Free(bp);
  Raw(raw);
  SingleUser(single);
  DCDel(dc);
  // The coefficients stay fixed, but the endpoint is read after plotting.
  for (i=2;i<=3;i++) {
    MemSet(p,0,sizeof(p));
    p[1].y=11;
    p[i].x=9;
    sp_end=&p[i];
    sp_inner=sp_outer=0;
    if (i==2) res=Bezier2(a,p,&SPPlot);
    else res=Bezier3(a,p,&SPPlot,FALSE);
    if (!res && sp_outer>3 && sp_inner==3 && a[0]==17 && a[1]==-36 && a[2]==7)
      bits|=1<<(12+i);
  }
  // Check the initial conversion separately from the t=0 sample.
  for (i=0;i<4;i++) p[i].x=p[i].y=p[i].z=16777217;
  for (i=2;i<=3;i++) {
    MemSet(a,0,sizeof(a));
    Fldcw(cw&~0xF00);
    x=p[0].x;
    d=p[1].x-x;
    base=x;
    add=x+d*0.0;
    if (i==2) res=Bezier2(a,p,&SPRound,TRUE);
    else res=Bezier3(a,p,&SPRound,TRUE);
    after=Fstcw;
    Fldcw(cw);
    if (res && after==(cw&~0xF00) && a[1]==base && add==16777216 &&
        a[0]==2+(base!=add) && a[a[0]-1]==add && a[a[0]]==16777217)
      bits|=1<<(14+i);
  }
  "Spline heap %X DONE\n",bits;
}

SplineHeapProbe;
