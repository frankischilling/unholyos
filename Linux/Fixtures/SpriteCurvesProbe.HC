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
  DCDel(dc);
  Free(list);
}

SpriteCurvesProbe;
