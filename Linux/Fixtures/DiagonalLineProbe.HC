U64 DiagonalDigest(CDC *dc)
{
  I64 i;
  U64 h=14695981039346656037;
  for (i=0;i<dc->width_internal*dc->height;i++)
    h=(h^dc->body[i])*1099511628211;
  return h;
}

U0 DiagonalFrame(CDC *dc,I64 w,I64 h,I64 frame)
{
  I64 i,x,y;
  for (i=0;i<64;i++) {
    x=(i*37+frame*13)%w;
    y=(i*23+frame*7)%h;
    dc->color=(i+frame)&15;
    if (i&1)
      GrLine(dc,x,y,w-1-x,h-1-y);
    else
      GrLine(dc,w-1-x,h-1-y,x,y);
  }
}

U0 DiagonalLineProbe()
{
  CDC *dc=DCNew(637,471);
  I32 *depth;
  I64 i,j,checks=0;
  F64 start;
  U64 h;
  DCDepthBufAlloc(dc);
  depth=dc->depth_buf;
  DCFill(dc,BLUE);
  dc->db_z=37;
  dc->color=RED;
  if (GrLine(dc,-9,-5,23,11) && dc->db_z==0 && dc->depth_buf==depth &&
      depth[1]==I32_MAX && dc->body[1]==RED)
    checks|=1;
  dc->db_z=73;
  if (!GrLine(dc,-9,-8,-3,-1) && dc->db_z==73)
    checks|=2;
  // A fractional endpoint is drawn even when the fixed-point walk misses it.
  dc->color=ROP_XOR|GREEN;
  i=GrLine(dc,9,8,12,9) &&
    dc->body[8*dc->width_internal+9]==(BLUE^GREEN) &&
    dc->body[8*dc->width_internal+12]==(BLUE^GREEN) &&
    dc->body[9*dc->width_internal+12]==(BLUE^GREEN);
  if (i && GrLine(dc,9,8,12,9) &&
      dc->body[8*dc->width_internal+9]==BLUE &&
      dc->body[9*dc->width_internal+12]==BLUE)
    checks|=4;
  DCExtentsInit(dc);
  dc->flags|=DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
  dc->color=WHITE;
  if (GrLine(dc,17,15,3,4) && dc->min_x==3 && dc->max_x==17 &&
      dc->min_y==4 && dc->max_y==15 && dc->body[15*dc->width_internal+17]==BLUE)
    checks|=8;
  dc->flags&=~(DCF_RECORD_EXTENTS|DCF_DONT_DRAW);
  dc->color=ROPF_DITHER|(YELLOW<<16)|RED;
  GrLine(dc,0,10,6,16);
  if (dc->body[10*dc->width_internal]==RED &&
      dc->body[16*dc->width_internal+6]==RED)
    checks|=16;
  "Diagonal checks %X DONE\n",checks;

  DCFill(dc,BLACK);
  start=tS;
  for (i=0;i<128;i++)
    DiagonalFrame(dc,637,471,i);
  j=ToI64(1000000*(tS-start));
  h=DiagonalDigest(dc);
  "Diagonal offscreen %016X %d DONE\n",h,j;
  DCDel(dc);

  dc=DCAlias;
  DCFill(dc,BLACK);
  start=tS;
  for (i=0;i<128;i++)
    DiagonalFrame(dc,Fs->pix_width,Fs->pix_height,i);
  j=ToI64(1000000*(tS-start));
  h=DiagonalDigest(dc);
  "Diagonal screen %016X %d DONE\n",h,j;
  DCFill(dc);
  DCDel(dc);
}

U0 DiagonalWindowProbe()
{
  CDC *dc=DCNew(19,17);
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  I64 i,x,y;
  Bool good=TRUE;
  DCFill(dc,BLUE);
  task->next_task=task;
  task->pix_left=3; task->pix_right=16;
  task->pix_top=2; task->pix_bottom=14;
  task->scroll_x=-2; task->scroll_y=1;
  task->win_z_num=0;
  dc->win_task=task;
  dc->flags|=DCF_SCRN_BITMAP;
  dc->color=ROP_MONO|RED;
  dc->db_z=37;
  for (i=0;i<=10;i++)
    good=good && IsPixCovered0(task,3+i,2+i);
  good=good && GrLine(dc,2,-1,12,9) && dc->db_z==37;
  for (i=0;i<dc->width_internal*dc->height;i++)
    good=good && dc->body[i]==BLUE;
  dc->flags|=DCF_ON_TOP;
  good=good && GrLine(dc,2,-1,12,9) && dc->db_z==0;
  for (y=0;y<dc->height;y++)
    for (x=0;x<dc->width_internal;x++) {
      i=dc->body[y*dc->width_internal+x];
      if (3<=x<=13 && y==x-1)
        good=good && i==RED;
      else
        good=good && i==BLUE;
    }
  dc->flags&=~(DCF_SCRN_BITMAP|DCF_ON_TOP);
  dc->win_task=old_task;
  Free(task);
  DCDel(dc);
  "Diagonal window %d DONE\n",good;
}

DiagonalLineProbe;
DiagonalWindowProbe;
