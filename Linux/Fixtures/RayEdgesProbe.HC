// Direct calls to the horizontal rays in Terry A. Davis's Adam/Gr/GrBitMap.HC.
U8 *re_rows;

U0 RayEdges()
{
  CDC *dc=DCNew(23,3);
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  I64 i,j,x,y,left,right,origin,seed,target,other,flags=dc->flags,*out;
  Bool screen,invert;
  re_rows=CAlloc(4096*96);
  task->pix_left=8;
  task->pix_right=22;
  task->pix_top=1;
  task->pix_bottom=2;
  task->scroll_x=-3;
  for (i=0;i<4096;i++) {
    out=re_rows+i*96;
    screen=ToBool(i&2048);
    invert=ToBool(i&1024);
    dc->flags=flags&~(DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS|DCF_FILL_NOT_COLOR);
    dc->win_task=old_task;
    origin=0;
    x=i>>6&15;
    y=1;
    if (screen) {
      dc->flags|=DCF_SCRN_BITMAP|DCF_ON_TOP;
      dc->win_task=task;
      origin=8;
      x+=3;
      y=0;
    }
    if (invert)
      dc->flags|=DCF_FILL_NOT_COLOR;
    left=origin+(i&7);
    right=origin+8+(i>>3&7);
    target=(i&1)*127+(i>>3&1)*128;
    other=target^(1<<(i>>6&7));
    dc->color2=target;
    dc->color=5;
    MemSet(dc->body,0x69,72);
    for (j=0;j<24;j++)
      if ((left<=j<=right)!=invert)
        dc->body[24+j]=target;
      else
        dc->body[24+j]=other;
    seed=x;
    out[0]=GrRayLenMinus(dc,x,y);
    out[1]=GrRayLen(dc,&seed,y,0,NULL);
    out[2]=seed;
    MemCpy(out+3,dc->body,72);
  }
  dc->flags=flags;
  dc->win_task=old_task;
  Free(task);
  DCDel(dc);
  "RAYEDGE %X %X %X\n",re_rows,&GrRayLenMinus,&GrRayLen;
}
