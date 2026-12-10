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
  U0 (*draw)(CDC *,I64,I64,I64,U8 *,Bool)=native(U0 (*)(CDC *,I64,I64,I64,U8 *,Bool));
  draw(dc,x,y,0,list,FALSE);
  return !MemCmp(copy,dc->body,bytes) && dc->flags==flags &&
      dc->r==r && dc->r_norm==norm && dc->thick==thick && dc->color==RED;
}

U0 SpriteRasterNativeProbe(CDC *dc,U8 *list)
{
  CHash *entry=HashFind("Sprite3",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 native=&Sprite3,checks=0;
  U8 *copy=MAlloc(dc->width_internal*dc->height);
  if (entry)
    native=HashVal(entry);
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
  Free(copy);
  "RASTER %X %d\n",checks,native!=&Sprite3;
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
  SpriteRasterNativeProbe(dc,list);
  DCDel(dc);
  Free(list);
}

SpriteCurvesProbe;
