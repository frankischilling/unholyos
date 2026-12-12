I64 wp_hash[9],wp_read[13],wp_depth[9];

U0 WPBench(CDC *dc)
{
  I64 i,x,y,k,sum;
  F64 start;
  dc->flags|=DCF_ON_TOP;
  for (k=0;k<3;k++) {
    sum=0;
    start=tS;
    for (i=0;i<65536;i++) {
      x=i&127;
      y=i>>7&63;
      dc->color=i&15;
      sum+=GrPlot(dc,x,y)+GrPeek(dc,x,y);
    }
    wp_read[9+k]=ToI64((tS-start)*1000000);
    // Visible samples have x=4..86 and y=0..51 on each pass.
    if (sum!=290368)
      wp_read[9+k]=-1;
  }
}

U0 WindowPoints()
{
  CDC *dc=DCNew(93,71);
  CTask *task=CAlloc(sizeof(CTask)),*original=dc->win_task;
  I64 i,x,y,z,mode,k,flags,old_flags=dc->flags,hash,sum;
  U16 saved[12*9];
  I32 *db=DCDepthBufAlloc(dc);
  task->pix_left=5;
  task->pix_right=87;
  task->pix_top=8;
  task->pix_bottom=62;
  task->scroll_x=-4;
  task->scroll_y=3;
  task->win_z_num=1;
  dc->win_task=task;
  dc->bkcolor=BLUE;
  for (k=0;k<9;k++) {
    mode=k%3;
    dc->flags=old_flags|DCF_SCRN_BITMAP;
    if (3<=k<6) dc->flags|=DCF_ON_TOP;
    if (k>=6) task->next_task=sys_winmgr_task;
    else task->next_task=task;
    dc->collision_cnt=0;
    dc->db_z=73;
    dc->thick=1;
    if (mode==2) dc->thick=7;
    DCDepthBufRst(dc);
    MemSet(dc->body,BLUE,96*71);
    sum=0;
    flags=GetRFlags;
    CLI
    for (y=0;y<9;y++)
      for (x=0;x<12;x++) {
        saved[y*12+x]=gr.win_z_buf[y*TEXT_COLS+x];
        gr.win_z_buf[y*TEXT_COLS+x]=1+((x^y)&1);
      }
    for (i=0;i<8192;i++) {
      x=i%101-6;
      y=i/101-14;
      z=(i&63)-8;
      dc->color=(i>>2)&15;
      if (i&1) dc->color|=ROP_XOR;
      else if (i&2) dc->color|=ROP_MONO;
      if (i&8) dc->color|=ROPF_DITHER|(YELLOW<<16);
      if (!mode)
        sum+=GrPlot(dc,x,y);
      else if (mode==1)
        sum+=GrPlot3(dc,x,y,z);
      else
        sum+=GrPlot3B(dc,x,y,z);
      sum+=GrPeek(dc,x,y);
      if (!(i%7)) {
        dc->color=ROP_COLLISION;
        GrPlot(dc,x,y);
      }
    }
    sum+=GrPeek(dc,0x100000000,0)+GrPeek(dc,0,0x100000000);
    for (y=0;y<9;y++)
      for (x=0;x<12;x++)
        gr.win_z_buf[y*TEXT_COLS+x]=saved[y*12+x];
    SetRFlags(flags);
    hash=0;
    for (i=0;i<96*71;i++)
      hash=hash*31+dc->body[i];
    wp_hash[k]=hash;
    hash=0;
    for (i=0;i<96*71;i++)
      hash=hash*31+db[i];
    wp_depth[k]=hash;
    wp_read[k]=sum+dc->collision_cnt<<20+dc->db_z<<40;
  }
  WPBench(dc);
  task->scroll_x=-3;
  dc->color=ROPF_DITHER|(YELLOW<<16)|RED;
  GrPlot(dc,5,1);
  wp_read[12]=GrPeek(dc,5,1);
  dc->win_task=original;
  dc->flags=old_flags;
  Free(task);
  DCDel(dc);
  "WINDOWPTS %X %X %X\n",wp_hash,wp_read,wp_depth;
}

WindowPoints;
