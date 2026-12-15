// Exercise the point paths in Terry A. Davis's Adam/Gr/GrPrimatives.HC.
U64 pp_pixels[15],pp_depth[15],pp_state[15];
I64 pp_calls;

U0 PPTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  pp_calls++;
  *x+=3;
  *y-=2;
  *z+=7;
  dc->color.c0.color^=3;
}

U0 PPBackground()
{
  CDC *dc=DCNew(1,1);
  I64 i,x=0;
  pp_pixels[14]=pp_depth[14]=pp_state[14]=0;
  dc->body[0]=RED;
  dc->color2=RED;
  // The depth store changes bkcolor before the collision test.
  dc->depth_buf=&dc->bkcolor;
  dc->color=ROP_COLLISION;
  for (i=0;i<8;i++) {
    dc->bkcolor=RED;
    dc->db_z=BLUE;
    dc->collision_cnt=0;
    switch (i) {
      case 0: GrPlot0(dc,0,0); break;
      case 1: GrPlot1(dc,0,0); break;
      case 2: GrPlot3(dc,0,0,BLUE); break;
      case 3: GrPlot3B(dc,0,0,BLUE); break;
      case 4: GrRayLen(dc,&x,0,BLUE,dc->depth_buf); break;
      case 5: GrHLine(dc,0,0,0,BLUE,BLUE); break;
      case 6: GrVLine(dc,0,0,0,BLUE,BLUE); break;
      case 7: GrFillCircle(dc,0,0,BLUE,64); break;
    }
    pp_pixels[14]=pp_pixels[14]*31+dc->body[0];
    pp_depth[14]=pp_depth[14]*31+dc->bkcolor;
    pp_state[14]=pp_state[14]*31+dc->collision_cnt;
  }
  dc->depth_buf=NULL;
  DCDel(dc);
}

U0 PPPens()
{
  I64 i,k,x,y,z,n,flags;
  U64 pixels,depth,state;
  CDC *dc=DCNew(83,77),*pen=DCNew(9,5);
  I32 *db=DCDepthBufAlloc(dc);
  flags=dc->flags;
  for (i=0;i<pen->width_internal*pen->height;i++)
    if (i%3)
      pen->body[i]=i&15;
    else
      pen->body[i]=TRANSPARENT;
  for (k=0;k<14;k++) {
    dc->flags=flags;
    DCFill(dc,BLUE);
    DCDepthBufRst(dc);
    if (k>=12) dc->depth_buf=NULL;
    dc->db_z=97;
    dc->collision_cnt=0;
    dc->bkcolor=BLUE;
    dc->brush=NULL;
    dc->thick=1;
    dc->dither_probability_u16=23729;
    dc->cur_x=37;
    dc->cur_y=32;
    dc->nearest_dist=I64_MAX;
    dc->flags|=DCF_LOCATE_NEAREST;
    DCExtentsInit(dc);
    if (k==1) dc->flags|=DCF_DONT_DRAW;
    if (k==2 || k==3) dc->brush=pen;
    if (k>=4 && k<=6) {
      dc->transform=&PPTransform;
      dc->flags|=DCF_TRANSFORMATION|DCF_SYMMETRY;
      DCSymmetrySet(dc,41,0,41,1);
      if (k==6) dc->flags|=DCF_JUST_MIRROR;
    }
    if (k==7 || k==4) dc->thick=4;
    if (k==8 || k==5) dc->thick=7;
    if (k==9) dc->thick=63;
    if (k==10) dc->thick=64;
    if (k==11) dc->thick=65;
    if (k==12) dc->thick=6;
    if (k==13) dc->thick=9;
    pp_calls=state=0;
    Seed(12345);
    n=127;
    if (k>=9 && k<=11) n=11;
    for (i=0;i<n;i++) {
      x=i*29%103-11;
      y=i*17%97-9;
      z=(i&31)-3;
      dc->color=(i&15)|(YELLOW<<16);
      if (i%5==0) dc->color|=ROP_COLLISION;
      else if (i&1) dc->color|=ROP_XOR;
      if (i%3==0) dc->color|=ROPF_PROBABILITY_DITHER;
      else if (i%3==1) dc->color|=ROPF_DITHER;
      if (k==2 || k<2 && i%3==0)
        state=state*31+GrPlot(dc,x,y);
      else if (k==5 || k<2 && i%3==1)
        state=state*31+GrPlot3B(dc,x,y,z);
      else
        state=state*31+GrPlot3(dc,x,y,z);
      state=state*31+dc->color;
      state=state*31+dc->db_z;
      state=state*31+dc->flags;
      state=state*31+dc->collision_cnt;
    }
    pixels=depth=0;
    for (i=0;i<dc->width_internal*dc->height;i++) {
      pixels=pixels*31+dc->body[i];
      depth=depth*31+db[i];
    }
    pp_pixels[k]=pixels;
    pp_depth[k]=depth;
    state=state*31+dc->min_x;
    state=state*31+dc->max_x;
    state=state*31+dc->min_y;
    state=state*31+dc->max_y;
    state=state*31+dc->nearest_dist;
    state=state*31+pp_calls;
    pp_state[k]=state*31+RandU16;
    dc->depth_buf=db;
  }
  PPBackground;
  dc->flags=flags;
  DCDel(pen);
  DCDel(dc);
  "PENRESULT %X %X %X\n",pp_pixels,pp_depth,pp_state;
}

PPPens;
