// Follow GrFloodFill and GrRayLen in Terry A. Davis's Adam/Gr sources.
U8 fr_records[65][2328];

U0 FRCase(CDC *dc,CTask *task,CDC *brush,I64 i)
{
  I64 x,y,j,n,mode=i&7,flags,seed,old_flags=dc->flags;
  I64 *out=fr_records[i];
  Bool boundary=ToBool(i&32);
  I32 *db=NULL;
  CTask *owner=dc->win_task;
  MemSet(dc->body,RED,440);
  for (y=1;y<10;y++)
    for (x=1;x<36;x++)
      if ((mode!=5 || y==5) && !(x==8 && y!=6) &&
            !(y==3 && x>21) && !(x==25 && y>6))
        dc->body[y*40+x]=WHITE;
  if (boundary && mode!=5)
    for (x=17;x<24;x++) dc->body[5*40+x]=PURPLE;
  DCDepthBufRst(dc);
  if (i&8) {
    db=dc->depth_buf;
    for (j=0;j<440;j+=37) db[j]=1;
  }
  dc->bkcolor=BLACK;
  dc->color=RED;
  dc->dither_probability_u16=21845;
  if (mode==1) dc->color|=ROP_MONO;
  if (mode==2 && !boundary) dc->color|=ROP_XOR;
  if (mode==3 && !boundary) dc->color|=ROPF_PROBABILITY_DITHER|(BLUE<<16);
  if (mode==4 && !boundary) dc->color|=ROPF_DITHER|(GREEN<<16);
  if (mode==5) dc->color|=ROP_COLLISION;
  if (mode==6) dc->flags|=DCF_DONT_DRAW;
  dc->color2=0x07060504;
  dc->brush=brush;
  dc->collision_cnt=0;
  DCExtentsInit(dc);
  dc->flags|=DCF_LOCATE_NEAREST;
  dc->cur_x=22; dc->cur_y=1; dc->nearest_dist=I64_MAX;
  x=14; y=5;
  if (i&16) {
    dc->flags|=DCF_SCRN_BITMAP|DCF_ON_TOP;
    dc->win_task=task;
    x-=task->pix_left+task->scroll_x;
    y-=task->pix_top+task->scroll_y;
  }
  flags=dc->flags;
  Seed(12345);
  if (i==64) {
    // A depth write changes the first four bytes of the same pixel row.
    MemSet(dc->body,WHITE,40);
    n=GrFloodFill(dc,0,0,FALSE,1,dc->body);
  } else if (mode==7)
    n=GrFloodFill(dc,x,y,boundary,-1,db);
  else
    n=GrFloodFill(dc,x,y,boundary,4,db);
  seed=Fs->rand_seed;
  out[0]=n; out[1]=dc->collision_cnt;
  out[2]=dc->min_x; out[3]=dc->max_x;
  out[4]=dc->min_y; out[5]=dc->max_y;
  out[6]=dc->nearest_dist; out[7]=seed;
  out[8]=dc->color2; out[9]=dc->color;
  out[10]=dc->flags==flags; out[11]=dc->brush==brush;
  MemCpy(fr_records[i]+128,dc->body,440);
  MemCpy(fr_records[i]+568,dc->depth_buf,1760);
  dc->flags=old_flags;
  dc->win_task=owner;
  dc->brush=NULL;
}

U0 FRRun()
{
  I64 i,seed=Fs->rand_seed,flags=Fs->task_flags;
  CDC *dc=DCNew(37,11),*brush=DCNew(2,2);
  CTask *task=CAlloc(sizeof(CTask));
  task->pix_left=3; task->pix_right=34;
  task->pix_top=1; task->pix_bottom=8;
  task->scroll_x=-2; task->scroll_y=1; task->scroll_z=2;
  DCDepthBufAlloc(dc);
  MemSet(fr_records,0,sizeof(fr_records));
  for (i=0;i<65;i++) FRCase(dc,task,brush,i);
  DCDel(dc);
  DCDel(brush);
  Free(task);
  Fs->rand_seed=seed;
  Fs->task_flags=(Fs->task_flags&~(1<<TASKf_NONTIMER_RAND))|
        (flags&(1<<TASKf_NONTIMER_RAND));
  "FRDATA %X %X %X\n",fr_records,&GrFloodFill,&GrFloodFillRay;
}
