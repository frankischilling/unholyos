// Exercise the drawing routines and private callbacks in Terry A. Davis's
// Adam/Gr/GrPrimatives.HC.
I64 shape_data[34][32][10],shape_times[12],shape_calls,shape_order,shape_edit;
CTask *shape_window;
Bool (*shape_clip)(CDC *,I64 *,I64 *,I64 *,I64 *,I64,I64);
I64 (*shape_cap)(CDC *,I64,I64,I64,I64,I64);
I64 (*shape_fat)(CDC *,I64,I64,I64,I64,I64,I64,I64,I64);
Bool (*shape_plot)(CDC *,I64,I64);
Bool (*shape_line_plot)(CDC *,I64,I64,I64);
Bool (*shape_line_plot0)(CDC *,I64,I64,I64);
I64 (*shape_ray)(CDC *,I64,I64,I64,I32 *);

U8 *ShapeAddress(U8 *name)
{
  CHashFun *fn=HashFind(name,adam_task->hash_table,HTT_FUN);
  if (fn) return fn->exe_addr;
  return NULL;
}

U0 ShapeTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  shape_order=shape_order*31+*x*17+*y*7+*z+dc->flags;
  shape_calls++;
  *x+=*y/3+2;
  *y-=*z/4;
  *z+=5;
  if (shape_edit && shape_calls==1)
    dc->flags^=shape_edit;
}

U0 ShapeReset(CDC *dc)
{
  dc->flags=0;
  DCRst(dc);
  DCFill(dc,WHITE);
  DCDepthBufRst(dc);
  dc->nearest_dist=I64_MAX;
  dc->cur_x=9; dc->cur_y=13;
  dc->color=GREEN;
  dc->db_z=35;
  shape_calls=shape_order=shape_edit=0;
}

U0 ShapeCase(CDC *dc,CD3I32 *p,I64 i,I64 j)
{
  I64 *a=shape_data[j][i],k,n=0,h=0,d=0,r[16],*old_r=dc->r,
      x=7+i%9,y=4+i%8,z=5+i%13,x2=24-i,y2=14-i%21,
      xr=3+i%15,yr=2+i%10,step=1+i%4,cnt=4+i%4;
  F64 angle=(i-14)*0.231,start=(i-7)*0.17,len=1.3+i*0.149;
  ShapeReset(dc);
  Seed(i+9234);
  for (k=0;k<7;k++) {
    p[k].x=(i+9*k)%29-3; p[k].y=(i*3+17*k)%25-4;
    p[k].z=(k*5+i)%13+1;
    if (j>=32) p[k].z=i-5;
  }
  DCSymmetrySet(dc,10,0,10,1);
  if (j<=18 || j==22 || j==31) {
    if (i&1) dc->flags|=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST;
    if (i&2) dc->flags|=DCF_TRANSFORMATION;
    if (i&4) dc->flags|=DCF_SYMMETRY;
    if (i&8) dc->flags|=DCF_JUST_MIRROR;
    if (i&16) dc->thick=1+i%6;
    switch (i%5) {
      case 0: dc->color=ROP_XOR+BLUE; break;
      case 1: dc->color=ROPF_DITHER+(YELLOW<<16)+RED; break;
      case 2:
        dc->color=ROPF_PROBABILITY_DITHER+(CYAN<<16)+RED;
        dc->dither_probability_u16=3113*i;
        break;
      case 3: dc->color=ROP_COLLISION; break;
    }
    if (i%3==1) step=-step;
    dc->transform=&ShapeTransform;
  }
  if (14<=j<=16) {
    Mat4x4IdentEqu(r);
    r[0]=0x100000000+(i-16)*0x04000000;
    r[5]=0x0C0000000+i*0x03000000;
    Mat4x4RotZ(r,angle);
    DCMat4x4Set(dc,r);
    dc->transform=&DCTransform;
    dc->flags|=DCF_TRANSFORMATION;
    dc->x=4; dc->y=3; dc->z=2;
  }
  if (17<=j<=19) {
    dc->flags|=DCF_TRANSFORMATION;
    if (i&1) dc->flags|=DCF_SYMMETRY;
    if (i&2) dc->flags|=DCF_JUST_MIRROR;
    shape_edit=DCF_SYMMETRY;
    if (i&16) shape_edit=DCF_JUST_MIRROR;
    dc->transform=&ShapeTransform;
  }
  if (19<=j<=21 || j==30) {
    dc->color=RED;
    for (k=0;k<dc->height;k++) dc->body[k*dc->width_internal+10]=RED;
    x=2+i%5;
    if (j==20) {
      dc->flags|=DCF_SYMMETRY;
      if (i&2) dc->flags|=DCF_JUST_MIRROR;
      if (i&4) dc->flags|=DCF_TRANSFORMATION;
      if (i&8) dc->flags|=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST;
    }
  }
  if (j==31 || (23<=j<=24 && i&1)) {
    dc->flags|=DCF_SCRN_BITMAP|DCF_ON_TOP;
    dc->win_task=shape_window;
  }
  switch (j) {
    case 0: n=GrCircle(dc,x,y,xr,step,start,len); break;
    case 1: n=GrEllipse(dc,x,y,xr,yr,angle,step,start,len); break;
    case 2: n=GrRegPoly(dc,x,y,xr,yr,3+i%8,angle,step,start,len); break;
    case 3: n=Gr2Bezier(dc,p); break;
    case 4: n=Gr3Bezier(dc,p); break;
    case 5: n=Gr2BSpline(dc,p,cnt,i&1); break;
    case 6: n=Gr3BSpline(dc,p,cnt,i&1); break;
    case 7:
    case 14: n=GrCircle3(dc,x,y,z,xr,step,start,len); break;
    case 8:
    case 15: n=GrEllipse3(dc,x,y,z,xr,yr,angle,step,start,len); break;
    case 9:
    case 16: n=GrRegPoly3(dc,x,y,z,xr,yr,3+i%6,angle,step,start,len); break;
    case 10: n=Gr2Bezier3(dc,p); break;
    case 11:
    case 17: n=Gr3Bezier3(dc,p); break;
    case 12:
    case 18: n=Gr2BSpline3(dc,p,cnt,i&1); break;
    case 13:
    case 31: n=Gr3BSpline3(dc,p,cnt,i&1); break;
    case 19:
    case 20: n=GrFloodFill3(dc,x,y,z,i&1); break;
    case 21: n=GrFloodFill(dc,x,y,i&1,z); break;
    case 22: n=GrLine(dc,x,y,x2,y2,AbsI64(step),i%3); break;
    case 23: n=GrClamp(dc,&x,&y,&x2,&y2,i-13,7-i); break;
    case 24: n=(*shape_clip)(dc,&x,&y,&x2,&y2,i-13,7-i); break;
    case 25: n=(*shape_cap)(dc,x,y,z,i+1,i%8); break;
    case 26: n=(*shape_fat)(dc,x,y,z,x2,y2,i,1+i%7,i%4); break;
    case 27: n=(*shape_plot)(dc,x2,y2); break;
    case 28: n=(*shape_line_plot)(dc,x2,y2,z); break;
    case 29: n=(*shape_line_plot0)(dc,x,y,z); break;
    case 30:
      dc->color2=WHITE;
      n=(*shape_ray)(dc,x,y,z,dc->depth_buf);
      break;
    case 32: n=Gr2Bezier3(dc,p); break;
    case 33: n=Gr3BSpline3(dc,p,cnt,i&1); break;
  }
  for (k=0;k<dc->width_internal*dc->height;k++) {
    h=h*31+dc->body[k];
    if (dc->depth_buf) d=d*31+dc->depth_buf[k];
  }
  a[0]=n; a[1]=h; a[2]=d;
  a[3]=Fs->rand_seed;
  a[4]=dc->db_z;
  a[5]=dc->collision_cnt;
  a[6]=dc->nearest_dist;
  a[7]=dc->flags+dc->color<<32;
  a[8]=shape_order; a[9]=shape_calls;
  if (j==23 || j==24) {
    a[3]=x; a[4]=y; a[5]=x2; a[6]=y2;
  }
  dc->win_task=Fs;
  dc->r=old_r;
}

U0 ShapeRun()
{
  CDC *dc=DCNew(23,19),*flat=DCNew(23,19);
  CD3I32 p[7];
  I64 i,j;
  F64 start;
  shape_clip=ShapeAddress("DCClipLine");
  shape_cap=ShapeAddress("GrFillSemiCircle");
  shape_fat=ShapeAddress("GrLineFat3");
  shape_plot=ShapeAddress("GrPlot1");
  shape_line_plot=ShapeAddress("GrLinePlot");
  shape_line_plot0=ShapeAddress("GrLinePlot0");
  shape_ray=ShapeAddress("GrFloodFillRay");
  shape_window=CAlloc(sizeof(CTask));
  shape_window->pix_left=3; shape_window->pix_top=2;
  shape_window->pix_right=19; shape_window->pix_bottom=16;
  shape_window->scroll_x=-3; shape_window->scroll_y=4;
  shape_window->next_task=sys_winmgr_task;
  DCDepthBufAlloc(dc);
  for (j=0;j<34;j++)
    for (i=0;i<32;i++)
      if (j==20 || j==30 || j>=32 || i&8) ShapeCase(dc,p,i,j);
      else ShapeCase(flat,p,i,j);
  DCDel(dc); DCDel(flat);
  Free(shape_window);
  dc=DCNew(160,96);
  for (i=0;i<7;i++) {
    p[i].x=i*21; p[i].y=i*53%88;
  }
  for (j=0;j<3;j++) {
    ShapeReset(dc);
    dc->flags|=DCF_TRANSFORMATION;
    start=tS;
    for (i=0;i<256;i++) GrEllipse3(dc,80,48,3,67,32,0.375);
    shape_times[j]=ToI64((tS-start)*1000000);
    for (i=0;i<7;i++) p[i].z=i;
    start=tS;
    for (i=0;i<64;i++) Gr3BSpline3(dc,p,7,TRUE);
    shape_times[j+3]=ToI64((tS-start)*1000000);
    for (i=0;i<7;i++) p[i].z=17;
    start=tS;
    for (i=0;i<64;i++) Gr3BSpline3(dc,p,7,TRUE);
    shape_times[j+9]=ToI64((tS-start)*1000000);
    ShapeReset(dc);
    start=tS;
    for (i=0;i<128;i++) {
      dc->color=1+i%2;
      GrFloodFill3(dc,3,3,0);
    }
    shape_times[j+6]=ToI64((tS-start)*1000000);
  }
  DCDel(dc);
  "SHAPEDATA %X %X %X\n",shape_data,shape_times,&Gr2BSpline3;
}
