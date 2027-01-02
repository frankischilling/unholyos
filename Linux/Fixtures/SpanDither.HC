// Terry A. Davis's GrHLine and GrVLine in Adam/Gr/GrBitMap.HC choose
// the checkerboard color at the clipped screen position. A rejected
// pixel keeps its old depth and color without shifting the pattern.
I64 SpanDither()
{
  CDC *dc=DCNew(37,33);
  CTask *task=CAlloc(sizeof(CTask)),*old=dc->win_task;
  I64 mask=0,f=Fs->task_flags,seed=Fs->rand_seed,save_flags=dc->flags;
  I64 i,j,m,n,a,b,k,x,y,u,v,za,zb,z,depth,ink,res,want,flags,color;
  Bool ok,vert,draw;
  U16 saved[25];

  DCDepthBufAlloc(dc);
  n=dc->width_internal*dc->height;
  task->pix_left=3;
  task->pix_top=2;
  task->pix_right=34;
  task->pix_bottom=30;
  task->scroll_x=-2;
  task->scroll_y=1;
  task->scroll_z=5;
  task->win_z_num=1;
  dc->win_task=task;
  for (m=0;m<16;m++) {
    ok=TRUE;
    vert=Bt(&m,2);
    task->next_task=NULL;
    if ((m&3)==2) task->next_task=sys_winmgr_task;
    dc->flags=0;
    if (m&3) dc->flags=DCF_SCRN_BITMAP;
    if ((m&3)==3) dc->flags|=DCF_ON_TOP;
    color=ROPF_DITHER|((ROP_XOR|0xAB)<<16)|0x35;
    if (m&8) color|=ROP_MONO;
    for (j=0;j<32;j++) {
      MemSet(dc->body,0x74,n);
      for (i=0;i<n;i++) dc->depth_buf[i]=(i*17+j)%28-2;
      dc->color=color;
      dc->collision_cnt=17;
      a=(j&15)-7;
      b=a+36;
      k=5+j*5%20;
      za=-8;
      zb=28;
      if (j&16) SwapI64(&za,&zb);
      Seed(0x1A2413);
      flags=GetRFlags;
      CLI
      for (y=0;y<5;y++)
        for (x=0;x<5;x++) {
          i=y*TEXT_COLS+x;
          saved[y*5+x]=gr.win_z_buf[i];
          gr.win_z_buf[i]=1+((x^y^j)&1);
        }
      if (vert) {
        if (j&1) res=GrVLine(dc,k,a,b,za,zb);
        else res=GrVLine(dc,k,b,a,zb,za);
      } else {
        if (j&1) res=GrHLine(dc,a,b,k,za,zb);
        else res=GrHLine(dc,b,a,k,zb,za);
      }
      for (y=0;y<5;y++)
        for (x=0;x<5;x++)
          gr.win_z_buf[y*TEXT_COLS+x]=saved[y*5+x];
      SetRFlags(flags);
      if (Fs->rand_seed!=0x1A2413 || dc->color!=color ||
          dc->collision_cnt!=17) ok=FALSE;
      want=0;
      for (i=0;i<n;i++) {
        x=i%dc->width_internal;
        y=i/dc->width_internal;
        u=x;
        v=y;
        draw=x<37;
        if (m&3) {
          draw=3<=x<=34 && 2<=y<=30;
          if ((m&3)==1 && ((x>>3)^(y>>3)^j)&1) draw=FALSE;
          u-=1;
          v-=3;
        }
        if (vert) SwapI64(&u,&v);
        z=za+(u-a)*(zb-za)/36;
        if (m&3) z+=5;
        depth=(i*17+j)%28-2;
        ink=0x74;
        if (draw && a<=u<=b && v==k && 0<=z<=depth) {
          depth=z;
          ink=0x35;
          if ((x^y)&1) ink=0xAB;
          want++;
        }
        if (dc->body[i]!=ink || dc->depth_buf[i]!=depth) ok=FALSE;
      }
      if (res!=want) ok=FALSE;
    }
    if (ok) Bts(&mask,m);
  }
  Fs->rand_seed=seed;
  LBEqu(&Fs->task_flags,TASKf_NONTIMER_RAND,Bt(&f,TASKf_NONTIMER_RAND));
  dc->win_task=old;
  dc->flags=save_flags;
  DCDel(dc);
  Free(task);
  return mask;
}

"Span dither %X DONE\n",SpanDither;
