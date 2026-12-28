U8 *curve_buf;
I64 curve_n;

I64 CurveProbePack(U8 *list,I64 frame)
{
  I32 p[4],k,sides=5;
  F64 angle=0.35;
  I64 bytes;
  if (frame<5) {
    if (frame<2) {
      list[0]=SPT_ROTATED_RECT;
      p[0]=16;
      p[1]=21;
      p[2]=40;
      p[3]=38;
    } else {
      p[0]=31;
      p[1]=27;
      p[2]=17;
      p[3]=11;
      if (frame==2)
        list[0]=SPT_CIRCLE;
      else if (frame==3)
        list[0]=SPT_ELLIPSE;
      else
        list[0]=SPT_POLYGON;
    }
    bytes=sprite_elem_base_sizes[list[0]];
    if (frame==2)
      MemCpy(list+1,p,3*sizeof(I32));
    else {
      MemCpy(list+1,p,4*sizeof(I32));
      MemCpy(list+1+4*sizeof(I32),&angle,sizeof(F64));
      if (frame==4)
        MemCpy(list+bytes-sizeof(I32),&sides,sizeof(I32));
    }
  } else {
    list[0]=SPT_BSPLINE2+frame-5;
    k=5;
    MemCpy(list+1,&k,sizeof(I32));
    bytes=sprite_elem_base_sizes[list[0]];
    for (k=0;k<5;k++) {
      p[0]=9+10*k;
      p[1]=17+24*(k&1);
      p[2]=2*k;
      MemCpy(list+bytes,p,3*sizeof(I32));
      bytes+=3*sizeof(I32);
    }
  }
  list[bytes]=SPT_END;
  return bytes+1;
}

Bool SpriteRasterCompare(CDC *dc,U8 *list,U8 *copy,I64 native,I64 x,I64 y,
                         Bool transform)
{
  I64 flags=dc->flags&~DCF_TRANSFORMATION,bytes=dc->width_internal*dc->height;
  if (transform)
    flags|=DCF_TRANSFORMATION;
  dc->flags=flags;
  I64 *r=dc->r,norm=dc->r_norm,thick=dc->thick;
  dc->color=RED;
  DCFill(dc,WHITE);
  Sprite3(dc,x,y,0,list);
  MemCpy(copy,dc->body,bytes);
  dc->flags=flags;
  DCFill(dc,WHITE);
  U0 (*draw)(CDC *dc,I64 x,I64 y,I64 z,U8 *list,Bool one);
  draw=native;
  draw(dc,x,y,0,list,FALSE);
  return !MemCmp(copy,dc->body,bytes) && dc->flags==flags &&
      dc->r==r && dc->r_norm==norm && dc->thick==thick && dc->color==RED;
}

U0 SpriteRasterNativeProbe(CDC *dc,U8 *list)
{
  I64 entry=KernelImageEntry("Sprite3");
  I64 native=&Sprite3,checks=0;
  U8 *copy=MAlloc(dc->width_internal*dc->height);
  if (entry)
    native=entry;
  CurveProbePack(list,0);
  if (SpriteRasterCompare(dc,list,copy,native,3,2,FALSE))
    checks|=1;
  if (SpriteRasterCompare(dc,list,copy,native,3,2,TRUE))
    checks|=2;
  CurveProbePack(list,5);
  if (SpriteRasterCompare(dc,list,copy,native,0,0,FALSE))
    checks|=4;
  if (SpriteRasterCompare(dc,list,copy,native,3,2,TRUE))
    checks|=8;
  I32 poly[9];
  poly[0]=4;
  poly[1]=-3; poly[2]=4;
  poly[3]=25; poly[4]=22;
  poly[5]=42; poly[6]=9;
  poly[7]=61; poly[8]=31;
  list[0]=SPT_POLYLINE;
  MemCpy(list+1,poly,sizeof(poly));
  list[1+sizeof(poly)]=SPT_END;
  if (SpriteRasterCompare(dc,list,copy,native,9,7,FALSE))
    checks|=16;
  CSpritePtStr *ps=list;
  ps->type=SPT_TEXT;
  ps->x1=4;
  ps->y1=8;
  StrCpy(ps->st,"%d$SX,2$Z\nA\tB");
  ps->st[StrLen(ps->st)+1]=SPT_END;
  if (SpriteRasterCompare(dc,list,copy,native,3,2,FALSE))
    checks|=32;
  if (SpriteRasterCompare(dc,list,copy,native,3,2,TRUE))
    checks|=64;
  CurveProbePack(list,6);
  if (SpriteRasterCompare(dc,list,copy,native,-16,-18,FALSE))
    checks|=128;
  CurveProbePack(list,7);
  if (SpriteRasterCompare(dc,list,copy,native,3,2,TRUE))
    checks|=256;
  CurveProbePack(list,8);
  if (SpriteRasterCompare(dc,list,copy,native,35,21,FALSE))
    checks|=512;
  if (SpriteRasterCompare(dc,list,copy,native,-11,-17,TRUE))
    checks|=1024;
  Free(copy);
  "RASTER %X %d\n",checks,native!=&Sprite3;
}

class CCurveTrace
{
  U64 hash;
  I64 count,stop,cw;
  Bool cw_ok;
};

Bool CurveTracePlot(U8 *aux,I64 x,I64 y,I64 z)
{
  CCurveTrace *a=aux;
  a->hash=(a->hash^x)*0x100000001B3;
  a->hash=(a->hash^y)*0x100000001B3;
  a->hash=(a->hash^z)*0x100000001B3;
  a->cw_ok=a->cw_ok && Fstcw==a->cw;
  return ++a->count!=a->stop;
}

I64 CurveTraceBody(U8 *name,I64 published)
{
  I64 entry=KernelImageEntry(name),source;
  CHashFun *fun;
  if (!entry) return published;
  fun=HashSingleTableFind(name,adam_task->hash_table,HTT_FUN);
  if (entry!=published || !fun || !fun->dbg_info ||
      !(source=fun->dbg_info->body[0]) || source==published)
    throw('BadEntry');
  return source;
}

U0 CurveTraceProbe()
{
  CD3I32 c[12];
  CCurveTrace a,b;
  I64 i,frame,checks=0,cnt;
  Bool source_res,native_res;
  Bool (*bez)(U8 *aux,CD3I32 *ctrl,I64 fp,Bool first);
  Bool (*spline)(U8 *aux,CD3I32 *ctrl,I64 cnt,I64 fp,Bool closed);
  for (i=0;i<12;i++) {
    c[i].x=9*i-17;
    c[i].y=7-22*(i&1);
    c[i].z=3*i-8;
  }
  for (frame=0;frame<11;frame++) {
    if (frame==10)
      for (i=0;i<12;i++) c[i].z=0;
    a.hash=0xCBF29CE484222325;
    a.count=0;
    a.stop=0;
    if (frame==2 || frame==7) a.stop=7;
    a.cw=Fstcw;
    a.cw_ok=TRUE;
    MemCpy(&b,&a,sizeof(a));
    cnt=5;
    if (frame>=8) cnt=12;
    if (frame==0) {
      bez=CurveTraceBody("Bezier2",&Bezier2);
      native_res=Bezier2(&a,c,&CurveTracePlot);
      source_res=bez(&b,c,&CurveTracePlot,TRUE);
    } else if (frame<3) {
      bez=CurveTraceBody("Bezier3",&Bezier3);
      native_res=Bezier3(&a,c,&CurveTracePlot,frame==2);
      source_res=bez(&b,c,&CurveTracePlot,frame==2);
    } else if (frame==3 || frame==4 || frame==8) {
      spline=CurveTraceBody("BSpline2",&BSpline2);
      native_res=BSpline2(&a,c,cnt,&CurveTracePlot,frame==4);
      source_res=spline(&b,c,cnt,&CurveTracePlot,frame==4);
    } else {
      spline=CurveTraceBody("BSpline3",&BSpline3);
      native_res=BSpline3(&a,c,cnt,&CurveTracePlot,frame==6 || frame==9);
      source_res=spline(&b,c,cnt,&CurveTracePlot,frame==6 || frame==9);
    }
    if (source_res==native_res && a.count==b.count && a.hash==b.hash &&
        a.cw_ok && b.cw_ok && Fstcw==a.cw)
      checks|=1<<frame;
  }
  "CURVECB %X\n",checks;
}

U0 SpriteCurvesProbe()
{
  CDC *dc=DCNew(80,64);
  U8 *list=CAlloc(96);
  I64 i,frame,bytes,n,pixels=dc->width_internal*dc->height,checks=0;
  I64 *old_r=dc->r;
  DCMat4x4Set(dc,old_r);
  I64 old_norm=dc->r_norm,flags=dc->flags;
  curve_n=9;
  curve_buf=MAlloc(curve_n*pixels);
  for (frame=0;frame<curve_n;frame++) {
    dc->flags=flags;
    if (frame==1) {
      dc->x=5;
      dc->y=2;
      dc->flags|=DCF_TRANSFORMATION;
    }
    I64 expected_flags=dc->flags;
    DCFill(dc,WHITE);
    dc->color=RED;
    bytes=CurveProbePack(list,frame);
    Sprite3(dc,3,2,0,list);
    n=0;
    for (i=0;i<pixels;i++)
      if (dc->body[i]!=WHITE)
        n++;
    if (SpriteSize(list)==bytes && dc->r==old_r && dc->r_norm==old_norm &&
        dc->flags==expected_flags && dc->color==RED && n>0)
      checks|=1<<frame;
    MemCpy(curve_buf+frame*pixels,dc->body,pixels);
  }
  " CURVES %X %d %d\n",checks,frame,pixels;
  CurveTraceProbe;
  SpriteRasterNativeProbe(dc,list);
  DCDel(dc);
  Free(list);
}

SpriteCurvesProbe;
