// GrLine, GrLine3 and GrPlot0 in Terry A. Davis's Adam/Gr sources.
// Exercise clipped and stepped walks with and without a depth buffer.
I64 LineStates()
{
  // The original guest supplied the return and depth state, random seed,
  // raster, depth buffer, then the extents, nearest distance and collisions.
  static I64 want[60]={
    0x7894B4D48C4F0000,0xF3137634E6A951A2,0x194F9DE6E4A36F41,
    0xB5E70394718ACC5E,0xFD08D5551CC1D66F,
    0x7894B4D48C4F0000,0x955F5B8DBFD2E840,0x2272DD7C4632AB71,
    0xB5E70394718ACC5E,0xEF76CAA03725506F,
    0x7894B4D48C4F0000,0x955F5B8DBFD2E840,0x3B1C3BBDBED14000,
    0xB5E70394718ACC5E,0x964A322CA804F4BC,
    0xBEEDD179D83E0000,0xFC21BCE66FA0C6FB,0x8E993029F4D9229,
    0x1D3B267B89D0A500,0xFD08D5551CC1D66F,
    0xBEEDD179D83E0000,0x955F5B8DBFD2E840,0x70FBDFAE2323A320,
    0x1D3B267B89D0A500,0xEF76CAA03725506F,
    0xBEEDD179D83E0000,0x955F5B8DBFD2E840,0x3B1C3BBDBED14000,
    0x1D3B267B89D0A500,0xC87D238F0254550C,
    0x3DC0C6D6826B1CBB,0xCFEA7619D34D3150,0xB97B8604E478D100,
    0x38B940AF2EF37423,0x561CCA13C2F02481,
    0x3DC0C6D6826B1CBB,0x955F5B8DBFD2E840,0x25815AF2689A4306,
    0x38B940AF2EF37423,0x488ABF5EDD539E81,
    0x3DC0C6D6826B1CBB,0x955F5B8DBFD2E840,0x3B1C3BBDBED14000,
    0x38B940AF2EF37423,0x631A9985CDEC2031,
    0xCA33313CAF7D333E,0x47FC4E4B2B8B2F7C,0x45FEA4C9EC8F0C6,
    0x1D3B267B89D0A500,0xB97158BC62F4D418,
    0xCA33313CAF7D333E,0x955F5B8DBFD2E840,0xAA463069CF24144E,
    0x1D3B267B89D0A500,0xABDF4E077D584E18,
    0xCA33313CAF7D333E,0x955F5B8DBFD2E840,0x3B1C3BBDBED14000,
    0x1D3B267B89D0A500,0x28510BEB134B13A7};
  I64 mask=0;
  static I64 step[8]={0,1,2,3,5,-2,0x100000000,0x100000001};
  CDC *dc=DCNew(37,33);
  CTask *task=CAlloc(sizeof(CTask)),*old=dc->win_task;
  I64 f=Fs->task_flags,seed=Fs->rand_seed,i,j,k,m,n=dc->width_internal*dc->height;
  I64 h,d,s,c,e,a,b,t,start,flags,idx;
  U16 saved[25];
  I32 *db,*zbuf;
  // Keep the two writable rasters together on pages used only by this test.
  U8 *body=dc->body,*pixels=MAllocAligned((n*(1+sizeof(I32))+4095)&~4095,4096);
  DCDepthBufAlloc(dc);
  zbuf=dc->depth_buf;
  dc->body=pixels;
  db=dc->depth_buf=pixels+n;
  task->pix_left=3;
  task->pix_top=2;
  task->pix_right=34;
  task->pix_bottom=30;
  task->scroll_x=-2;
  task->scroll_y=1;
  task->win_z_num=3;
  dc->win_task=task;
  dc->bkcolor=BLACK;
  for (m=0;m<12;m++) {
    h=d=s=c=e=0;
    for (j=0;j<128;j++) {
      dc->flags=0;
      DCFill(dc,BLUE);
      dc->depth_buf=db;
      DCDepthBufRst(dc);
      for (i=0;i<n;i+=11) db[i]=(i%13)-1;
      if ((m/3)&1) dc->depth_buf=NULL;
      dc->color=ROPF_PROBABILITY_DITHER|(RED<<16)|GREEN;
      if (m%3==1) dc->color=ROPF_DITHER|(CYAN<<16)|ROP_XOR|YELLOW;
      if (m%3==2) dc->color=ROP_COLLISION;
      dc->dither_probability_u16=22810;
      dc->collision_cnt=0;
      dc->db_z=83;
      dc->min_x=dc->min_y=dc->nearest_dist=I64_MAX;
      dc->max_x=dc->max_y=I64_MIN;
      dc->cur_x=19;
      dc->cur_y=-1;
      if (j&16) dc->flags|=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST;
      if (j&32) dc->flags|=DCF_DONT_DRAW;
      if (m>=6) dc->flags|=DCF_SCRN_BITMAP;
      if (j&64) dc->flags|=DCF_ON_TOP;
      Seed(1741+j);
      t=step[j&7];
      start=(j>>3)&1;
      if (j%13==0) start=-1;
      a=j%57-10;
      b=36-j%49;
      flags=GetRFlags;
      CLI
      if (m>=6)
        for (i=0;i<25;i++) {
          idx=i/5*TEXT_COLS+i%5;
          saved[i]=gr.win_z_buf[idx];
          gr.win_z_buf[idx]=3+((i^j)&1);
        }
      k=GrLine(dc,42,a,-9,b,t,start);
      k=k*31+GrLine3(dc,b,41,5,a,-12,-11,t,start);
      k=k*31+GrLine3(dc,9,a,-2,6,b,61,t,start);
      k=k*31+GrLine3(dc,15,7,2,15,7,2,t,start);
      k=k*31+GrLine(dc,a,5,b,9);
      if (m>=6)
        for (i=0;i<25;i++) gr.win_z_buf[i/5*TEXT_COLS+i%5]=saved[i];
      SetRFlags(flags);
      c=c*31+k*65536+(dc->depth_buf==db)*256+dc->db_z;
      s=s*31+Fs->rand_seed;
      e=e*31+dc->collision_cnt+dc->nearest_dist+dc->color;
      e=e*31+dc->min_x*27+dc->max_x*53+dc->min_y*77+dc->max_y;
      for (i=0;i<n;i++) {
        h=h*31+dc->body[i];
        d=d*31+db[i];
      }
    }
    i=5*m;
    if (c==want[i]) Bts(&mask,i);
    if (s==want[i+1]) Bts(&mask,i+1);
    if (h==want[i+2]) Bts(&mask,i+2);
    if (d==want[i+3]) Bts(&mask,i+3);
    if (e==want[i+4]) Bts(&mask,i+4);
  }
  Fs->rand_seed=seed;
  LBEqu(&Fs->task_flags,TASKf_NONTIMER_RAND,Bt(&f,TASKf_NONTIMER_RAND));
  dc->body=body;
  dc->depth_buf=zbuf;
  Free(pixels);
  dc->flags=0;
  dc->win_task=old;
  DCDel(dc);
  Free(task);
  return mask;
}
"Line state %X DONE\n",LineStates;
