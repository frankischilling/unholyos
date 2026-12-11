U64 FloodSpanHash(CDC *dc)
{
  I64 i;
  U64 h=0xCBF29CE484222325;
  for (i=0;i<dc->width_internal*dc->height;i++)
    h=(h^dc->body[i])*0x100000001B3;
  return h;
}

U0 FloodSpanBench()
{
  CDC *dc=DCNew(637,128);
  I64 mode,i,n,total;
  F64 start,elapsed;
  for (mode=0;mode<4;mode++) {
    elapsed=0; total=0;
    Seed(12345);
    for (i=0;i<40;i++) {
      DCFill(dc,BLACK);
      dc->color=WHITE;
      GrRect(dc,5,5,625,118);
      if (mode==0)
        dc->color=RED;
      else if (mode==1)
        dc->color=ROPF_DITHER|(BLUE<<16)|RED;
      else if (mode==2) {
        dc->color=ROPF_PROBABILITY_DITHER|(GREEN<<16)|RED;
        dc->dither_probability_u16=21845;
      } else {
        dc->color=BLUE;
        GrRect(dc,19,23,42,29);
        dc->color=BLACK;
      }
      start=tS;
      n=GrFloodFill(dc,25,25,mode==3);
      elapsed+=tS-start;
      total+=n;
    }
    "Flood %d %d %016X %X %d us\n",mode,total,FloodSpanHash(dc),
      Fs->rand_seed,ToI64(elapsed*1000000);
  }
  DCDel(dc);
}

U0 FloodWindowProbe()
{
  CDC *dc=DCNew(59,24),*brush=DCNew(2,2);
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  I64 mode,x,y,i,n,seed,flags=GetRFlags,old_flags=dc->flags;
  I64 old_seed=Fs->rand_seed,old_task_flags=Fs->task_flags;
  U16 saved_z[24];
  Bool restored;

  task->pix_left=8; task->pix_right=53;
  task->pix_top=3; task->pix_bottom=20;
  task->scroll_x=-3; task->scroll_y=1;
  task->win_z_num=1;
  dc->win_task=task;
  for (mode=0;mode<5;mode++) {
    CLI
    for (y=0;y<3;y++)
      for (x=0;x<8;x++) {
        i=y*8+x;
        saved_z[i]=gr.win_z_buf[y*TEXT_COLS+x];
        gr.win_z_buf[y*TEXT_COLS+x]=1;
        if (y==1 && (x==3 || x==4))
          gr.win_z_buf[y*TEXT_COLS+x]=2;
      }
    MemSet(dc->body,WHITE,dc->width_internal*dc->height);
    dc->flags=old_flags|DCF_SCRN_BITMAP;
    dc->color=RED;
    dc->color2=PURPLE;
    dc->brush=brush;
    if (mode==1) {
      dc->flags|=DCF_ON_TOP;
      dc->color=ROPF_DITHER|(BLUE<<16)|RED;
    } else if (mode==2) {
      dc->color=ROPF_PROBABILITY_DITHER|(GREEN<<16)|RED;
      dc->dither_probability_u16=21845;
    } else if (mode==3) {
      for (y=6;y<19;y++)
        for (x=16;x<25;x++)
          dc->body[y*dc->width_internal+x]=BLUE;
      dc->color=BLACK;
    }
    Seed(12345);
    i=dc->flags;
    x=7;
    if (mode==1 || mode==4) x=30;
    n=GrFloodFill(dc,x,7,mode==3);
    if (mode==4) n+=GrFloodFill(dc,0,7);
    seed=Fs->rand_seed;
    restored=dc->flags==i && dc->color2==PURPLE && dc->brush==brush;
    for (y=0;y<3;y++)
      for (x=0;x<8;x++)
        gr.win_z_buf[y*TEXT_COLS+x]=saved_z[y*8+x];
    SetRFlags(flags);
    "Window fill %d %d %016X %X %d\n",mode,n,FloodSpanHash(dc),seed,restored;
  }
  Fs->rand_seed=old_seed;
  Fs->task_flags=(Fs->task_flags&~(1<<TASKf_NONTIMER_RAND))|
    (old_task_flags&(1<<TASKf_NONTIMER_RAND));
  dc->win_task=old_task;
  dc->flags=old_flags;
  DCDel(brush);
  DCDel(dc);
  Free(task);
}

U0 FloodSkipProbe()
{
  CDC *dc=DCNew(73,31);
  I64 mode,x,y,n;
  U8 target;
  for (mode=0;mode<2;mode++) {
    target=0x80*mode;
    for (y=0;y<dc->height;y++)
      for (x=0;x<dc->width_internal;x++) {
        if (!y || x==1 || (y%5 && (x/9+y/5)%3))
          dc->body[y*dc->width_internal+x]=target;
        else if (x&1)
          dc->body[y*dc->width_internal+x]=target^0x80;
        else
          dc->body[y*dc->width_internal+x]=target^1;
      }
    dc->color=0x7E;
    n=GrFloodFill(dc,1,0);
    "Flood skip %d %d %016X\n",mode,n,FloodSpanHash(dc);
  }
  DCDel(dc);
}

FloodSpanBench;
FloodWindowProbe;
FloodSkipProbe;
"Flood benchmark DONE\n";
