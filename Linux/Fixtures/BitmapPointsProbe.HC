CDC *bp_dc[4];
I64 bp_times[20],bp_results[17];

I64 BPDraw(CDC *dc,I64 mode,I64 *elapsed)
{
  I64 i,x,y,z,n=0;
  F64 start;
  DCFill(dc,BLUE);
  DCDepthBufRst(dc);
  dc->collision_cnt=0;
  dc->bkcolor=BLUE;
  dc->thick=1;
  if (mode==3) dc->thick=7;
  start=tS;
  if (!mode) {
    for (i=0;i<65536;i++)
      n+=GrPeek(dc,(i*37)%149-12,(i*23)%141-12);
  } else
    for (i=0;i<65536;i++) {
      x=(i*37)%149-12;
      y=(i*23)%141-12;
      z=(i&63)-8;
      dc->color=(i>>2)&15;
      if (i&1) dc->color|=ROP_XOR;
      else if (i&2) dc->color|=ROP_MONO;
      if (i%13==0) dc->color=ROP_COLLISION;
      if (i&8) dc->color|=ROPF_DITHER|(YELLOW<<16);
      if (mode==1)
        n+=GrPlot(dc,x,y);
      else if (mode==2)
        n+=GrPlot3(dc,x,y,z);
      else
        n+=GrPlot3B(dc,x,y,z);
    }
  *elapsed=ToI64((tS-start)*1000000);
  return n;
}

I64 bp_calls;

U0 BPTransform(CDC *,I64 *x,I64 *y,I64 *z)
{
  bp_calls++;
  *x+=2;
  *y-=1;
  *z+=5;
}

Bool BPChecks()
{
  CDC *dc=DCNew(13,11);
  I32 *db;
  Bool good;
  DCFill(dc,BLUE);
  dc->color=ROPF_DITHER|(YELLOW<<16)|GREEN;
  good=GrPlot3(dc,5,4,-1) && GrPeek(dc,5,4)==YELLOW &&
    dc->color==(ROPF_DITHER|(YELLOW<<16)|GREEN) && dc->db_z==-1;
  dc->color=RED;
  dc->transform=&BPTransform;
  dc->flags|=DCF_TRANSFORMATION|DCF_SYMMETRY;
  DCSymmetrySet(dc,6,0,6,1);
  bp_calls=0;
  good=good && GrPlot3(dc,1,4,3) && GrPeek(dc,3,3)==RED &&
    GrPeek(dc,9,3)==RED && bp_calls==1 && dc->db_z==8;
  dc->flags|=DCF_JUST_MIRROR;
  good=good && GrPlot3B(dc,2,4,7) && GrPeek(dc,4,3)==BLUE &&
    GrPeek(dc,8,3)==RED && bp_calls==2 && dc->db_z==12;
  good=good && GrPlot(dc,2,4) && GrPeek(dc,2,4)==RED && bp_calls==2;
  dc->flags&=~(DCF_TRANSFORMATION|DCF_SYMMETRY|DCF_JUST_MIRROR);
  db=DCDepthBufAlloc(dc);
  dc->color=ROP_XOR|RED;
  dc->db_z=-5;
  good=good && GrPlot(dc,12,10) && GrPeek(dc,12,10)==(BLUE^RED) &&
    dc->depth_buf==db && db[172]==I32_MAX && dc->db_z==-5 &&
    GrPlot(dc,13,10) && dc->body[173]==BLUE && GrPeek(dc,13,10)==-1 &&
    GrPeek(dc,-1,10)==-1 && GrPeek(dc,0,11)==-1 &&
    GrPeek(dc,0,0x100000000)==-1 && GrPeek(dc,0x100000000,0)==-1;
  dc->color=GREEN;
  good=good && GrPlot3(dc,13,10,13) && dc->db_z==13 &&
    GrPlot3B(dc,-1,0,-9) && dc->db_z==-9 &&
    GrPlot3(dc,5,4,4) && db[69]==4 && GrPeek(dc,5,4)==GREEN;
  dc->color=RED;
  good=good && GrPlot3B(dc,5,4,0x100000001) && dc->db_z==0x100000001 &&
    GrPlot3(dc,5,4,-1) && db[69]==4 && GrPeek(dc,5,4)==GREEN &&
    GrPlot3B(dc,5,4,4) && db[69]==4 && GrPeek(dc,5,4)==RED;
  DCExtentsInit(dc);
  dc->flags|=DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
  good=good && GrPlot3(dc,7,5,23) && dc->db_z==23 &&
    dc->min_x==7 && dc->max_x==7 && dc->min_y==5 && dc->max_y==5 &&
    GrPeek(dc,7,5)==BLUE && db[87]==I32_MAX;
  dc->flags&=~(DCF_RECORD_EXTENTS|DCF_DONT_DRAW);
  dc->color=ROPF_PROBABILITY_DITHER|(YELLOW<<16)|GREEN;
  dc->dither_probability_u16=65536;
  good=good && GrPlot3(dc,6,5,2) && GrPeek(dc,6,5)==YELLOW;
  DCDel(dc);
  return good;
}

Bool BPWindow()
{
  CDC *dc=DCNew(93,71),*img=DCNew(33,23);
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  I64 i,k,x,y,flags,old_flags=dc->flags;
  U16 saved[12*9];
  U64 hash;
  Bool good=TRUE;
  CColorROPU32 color;
  task->pix_left=5; task->pix_right=87;
  task->pix_top=8; task->pix_bottom=62;
  task->scroll_x=-4; task->scroll_y=3;
  task->win_z_num=1;
  dc->win_task=task;
  dc->r[0]=3<<31; dc->r[1]=1<<31;
  dc->r[4]=-(1<<31); dc->r[5]=1<<32;
  for (i=0;i<img->width_internal*img->height;i++)
    if (i%7) img->body[i]=i&15;
    else img->body[i]=TRANSPARENT;
  for (k=0;k<8;k++) {
    DCFill(dc,BLUE);
    dc->flags=old_flags|DCF_TRANSFORMATION|DCF_SCRN_BITMAP;
    task->next_task=task;
    if (k>=4) {
      dc->r[1]=dc->r[4]=0;
      dc->r[0]=dc->r[5]=3<<31;
      if (k==5) dc->r[0]=dc->r[5]=3<<30;
      if (k==6) dc->r[0]=dc->r[5]=17<<29;
    }
    if (k==1 || k==5) dc->flags|=DCF_ON_TOP;
    if (k==2 || k==6) task->next_task=sys_winmgr_task;
    dc->color=RED;
    if (k==3 || k==7) dc->color=ROP_MONO|GREEN|ROPF_DITHER|(YELLOW<<16);
    color=dc->color;
    dc->db_z=91;
    dc->brush=img;
    flags=GetRFlags;
    CLI
    for (y=0;y<9;y++)
      for (x=0;x<12;x++) {
        saved[y*12+x]=gr.win_z_buf[y*TEXT_COLS+x];
        gr.win_z_buf[y*TEXT_COLS+x]=1+((x^y)&1);
      }
    good=good && GrBlot3(dc,-6,9,7,img)==1 && GrBlot3(dc,33,54,5,img)==1;
    if (k>=4)
      good=good && GrBlot3(dc,23,-5,7,img)==1 && GrBlot3(dc,37,17,4,img)==1;
    for (y=0;y<9;y++)
      for (x=0;x<12;x++)
        gr.win_z_buf[y*TEXT_COLS+x]=saved[y*12+x];
    SetRFlags(flags);
    good=good && dc->color==color && dc->db_z==91 && dc->brush==img;
    hash=0;
    for (i=0;i<dc->width_internal*dc->height;i++)
      hash=hash*31+dc->body[i];
    bp_results[9+k]=hash;
  }
  dc->brush=NULL;
  dc->flags=old_flags;
  dc->win_task=old_task;
  Free(task);
  DCDel(img);
  DCDel(dc);
  return good;
}

U0 BPRun()
{
  CDC *dc,*scratch;
  I64 mode,sample,unused,n,bytes=128*117;
  Bool good=BPChecks;
  for (mode=0;mode<4;mode++) {
    bp_dc[mode]=dc=DCNew(125,117);
    scratch=DCNew(125,117);
    if (mode>=2) {
      DCDepthBufAlloc(dc);
      DCDepthBufAlloc(scratch);
    }
    bp_results[mode]=BPDraw(dc,mode,&unused);
    bp_results[4+mode]=dc->collision_cnt;
    for (sample=0;sample<5;sample++) {
      n=BPDraw(scratch,mode,&bp_times[mode*5+sample]);
      good=good && n==bp_results[mode] &&
        scratch->collision_cnt==dc->collision_cnt &&
        !MemCmp(scratch->body,dc->body,bytes);
      if (mode>=2)
        good=good && scratch->db_z==55 &&
          !MemCmp(scratch->depth_buf,dc->depth_buf,bytes*4);
    }
    DCDel(scratch);
  }
  bp_results[8]=good && BPWindow;
  "BPRESULT %X %X %X\n",bp_dc,bp_times,bp_results;
}

BPRun;
