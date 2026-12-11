U0 HorizontalLinesProbe()
{
  CDC *dc=DCNew(19,7);
  I32 *depth;
  I64 i,expected,checks=0;
  Bool good;
  DCDepthBufAlloc(dc);
  depth=dc->depth_buf;

  DCFill(dc,BLUE);
  dc->body[2*dc->width_internal+19]=123;
  dc->db_z=37;
  dc->color=GREEN;
  good=GrLine(dc,23,2,-5,2);
  for (i=0;i<19;i++)
    good=good && GrPeek(dc,i,2)==GREEN && depth[2*dc->width_internal+i]==I32_MAX;
  if (good && dc->depth_buf==depth && dc->db_z==0 &&
      dc->body[2*dc->width_internal+19]==123)
    checks|=1;

  dc->color=ROP_MONO|RED;
  good=GrLine(dc,14,3,3,3);
  for (i=0;i<19;i++) {
    expected=BLUE;
    if (3<=i<=14)
      expected=RED;
    good=good && GrPeek(dc,i,3)==expected;
  }
  if (good)
    checks|=2;

  dc->db_z=73;
  if (!GrLine(dc,0,-2,5,-2) && dc->db_z==73)
    checks|=4;

  DCExtentsInit(dc);
  dc->flags|=DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
  dc->color=WHITE;
  if (GrLine(dc,16,4,3,4) && dc->min_x==3 && dc->max_x==16 &&
      dc->min_y==4 && dc->max_y==4 && GrPeek(dc,3,4)==BLUE)
    checks|=8;
  dc->flags&=~(DCF_RECORD_EXTENTS|DCF_DONT_DRAW);

  dc->color=ROPF_DITHER|(YELLOW<<16)|RED;
  good=GrLine(dc,4,5,13,5);
  for (i=4;i<=13;i++) {
    expected=RED;
    if ((i^5)&1)
      expected=YELLOW;
    good=good && GrPeek(dc,i,5)==expected;
  }
  if (good)
    checks|=16;

  DCDel(dc);
  "Horizontal line checks %X DONE\n",checks;
}

U0 HorizontalLinesMeasure()
{
  CDC *dc=DCNew(637,64);
  I64 i,elapsed;
  U64 digest=14695981039346656037;
  F64 start;
  DCFill(dc,BLACK);
  start=tS;
  for (i=0;i<32768;i++) {
    dc->color=(i+(i>>6))&15;
    GrLine(dc,685-(i&3),i&63,-14-(i&7),i&63);
  }
  elapsed=ToI64((tS-start)*1000000);
  for (i=0;i<dc->height*dc->width_internal;i++)
    digest=(digest^dc->body[i])*1099511628211;
  DCDel(dc);
  "Horizontal lines %016X %d DONE\n",digest,elapsed;
}

U0 HorizontalDepthProbe()
{
  CDC *dc=DCNew(19,4);
  I32 *depth;
  I64 i,checks=0,n,expected,mask;
  Bool good;
  DCDepthBufAlloc(dc);
  DCFill(dc,BLUE);
  depth=dc->depth_buf+dc->width_internal;
  dc->body[dc->width_internal+19]=123;
  depth[19]=456;
  depth[1]=I32_MIN;
  depth[4]=6;
  depth[5]=7;
  depth[7]=6;
  depth[8]=-1;
  dc->color=RED;
  n=GrHLine(dc,24,1,1,7,7);
  good=n==14;
  for (i=1;i<19;i++)
    if (i==1 || i==4 || i==7 || i==8)
      good=good && GrPeek(dc,i,1)==BLUE && depth[i]<7;
    else
      good=good && GrPeek(dc,i,1)==RED && depth[i]==7;
  if (good && GrPeek(dc,0,1)==BLUE && depth[0]==I32_MAX &&
      dc->body[dc->width_internal+19]==123 && depth[19]==456)
    checks|=1;
  dc->color=ROP_MONO|GREEN;
  if (GrHLine(dc,-9,19,2,I32_MAX,I32_MAX)==19 &&
      GrPeek(dc,0,2)==GREEN && GrPeek(dc,18,2)==GREEN)
    checks|=2;
  dc->color=WHITE;
  if (!GrHLine(dc,0,18,2,-1,-1) && GrPeek(dc,8,2)==GREEN)
    checks|=4;
  if (GrHLine(dc,1,5,3,1,5)==5 &&
      dc->depth_buf[3*dc->width_internal+1]==1 &&
      dc->depth_buf[3*dc->width_internal+5]==5)
    checks|=8;
  dc->color=ROPF_DITHER|(YELLOW<<16)|RED;
  good=GrHLine(dc,1,12,0,11,11)==12;
  for (i=1;i<=12;i++) {
    expected=RED;
    if (i&1)
      expected=YELLOW;
    good=good && GrPeek(dc,i,0)==expected && dc->depth_buf[i]==11;
  }
  if (good)
    checks|=16;
  // Every eight-pixel acceptance pattern, two groups and an odd tail.
  good=TRUE;
  dc->color=GREEN;
  for (mask=0;mask<256;mask++) {
    n=0;
    for (i=0;i<20;i++) {
      dc->body[dc->width_internal+i]=BLUE;
      if (i>=1 && i<=17 && Bt(&mask,(i-1)&7)) {
        depth[i]=7+(i&1);
        n++;
      } else
        depth[i]=6-(i&1)*7;
    }
    good=good && GrHLine(dc,17,1,1,7,7)==n;
    for (i=0;i<20;i++) {
      if (i>=1 && i<=17 && Bt(&mask,(i-1)&7))
        good=good && depth[i]==7 && dc->body[dc->width_internal+i]==GREEN;
      else
        good=good && depth[i]==6-(i&1)*7 && dc->body[dc->width_internal+i]==BLUE;
    }
  }
  if (good)
    checks|=32;
  DCDel(dc);
  "Horizontal depth checks %X DONE\n",checks;
}

U0 HorizontalDepthMeasure()
{
  CDC *dc=DCNew(637,64);
  I64 i,elapsed,n=0;
  U64 digest=14695981039346656037;
  F64 start;
  DCDepthBufAlloc(dc);
  DCFill(dc,BLACK);
  start=tS;
  for (i=0;i<32768;i++) {
    dc->color=(i+(i>>6))&15;
    n+=GrHLine(dc,685-(i&3),-14-(i&7),i&63,42,42);
  }
  elapsed=ToI64((tS-start)*1000000);
  for (i=0;i<dc->height*dc->width_internal;i++)
    digest=(digest^dc->body[i])*1099511628211;
  if (n==32768*637 && dc->depth_buf[636]==42)
    "Horizontal depth %016X %d DONE\n",digest,elapsed;
  else
    "Horizontal depth returned %d\n",n;
  DCDel(dc);
}

U0 AxisLinesProbe()
{
  CDC *dc=DCNew(19,13);
  I32 *depth;
  I64 x,y,i,checks=0,expected;
  Bool good;
  DCDepthBufAlloc(dc);
  depth=dc->depth_buf;
  DCFill(dc,BLUE);
  for (y=0;y<13;y++)
    dc->body[y*dc->width_internal+19]=123;
  dc->db_z=37;
  dc->color=GREEN;
  good=GrLine(dc,4,20,4,-8);
  for (y=0;y<13;y++)
    for (x=0;x<19;x++) {
      expected=BLUE;
      if (x==4) expected=GREEN;
      good=good && GrPeek(dc,x,y)==expected &&
           depth[y*dc->width_internal+x]==I32_MAX;
    }
  for (y=0;y<13;y++)
    good=good && dc->body[y*dc->width_internal+19]==123;
  if (good && dc->depth_buf==depth && !dc->db_z) checks|=1;

  dc->color=ROP_MONO|RED;
  good=GrLine(dc,7,2,7,8) && GrLine(dc,18,12,18,12);
  for (y=0;y<13;y++) {
    expected=BLUE;
    if (2<=y<=8) expected=RED;
    good=good && GrPeek(dc,7,y)==expected;
  }
  if (good && GrPeek(dc,18,12)==RED) checks|=2;

  dc->db_z=73;
  if (!GrLine(dc,-1,2,-1,8) && !GrLine(dc,2,-9,2,-1) &&
      dc->db_z==73) checks|=4;

  dc->color=ROP_XOR|WHITE;
  good=GrLine(dc,4,-5,4,20) && GrLine(dc,-4,6,23,6);
  for (y=0;y<13;y++) {
    expected=GREEN^WHITE;
    if (y==6) expected=GREEN;
    good=good && GrPeek(dc,4,y)==expected;
  }
  if (good && GrPeek(dc,7,6)==(RED^WHITE) &&
      GrPeek(dc,3,6)==(BLUE^WHITE)) checks|=8;
  good=GrLine(dc,4,20,4,-5) && GrLine(dc,23,6,-4,6);
  for (y=0;y<13;y++)
    good=good && GrPeek(dc,4,y)==GREEN &&
         depth[y*dc->width_internal+4]==I32_MAX;
  for (x=0;x<19;x++) {
    expected=BLUE;
    if (x==4) expected=GREEN;
    if (x==7) expected=RED;
    good=good && GrPeek(dc,x,6)==expected;
  }
  if (good && dc->depth_buf==depth) checks|=16;

  dc->color=ROPF_DITHER|(YELLOW<<16)|RED;
  good=GrLine(dc,9,1,9,11);
  for (i=1;i<=11;i++) {
    expected=RED;
    if ((i^9)&1) expected=YELLOW;
    good=good && GrPeek(dc,9,i)==expected;
  }
  if (good) checks|=32;

  DCExtentsInit(dc);
  dc->flags|=DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
  dc->color=WHITE;
  if (GrLine(dc,2,11,2,3) && dc->min_x==2 && dc->max_x==2 &&
      dc->min_y==3 && dc->max_y==11 && GrPeek(dc,2,3)==BLUE)
    checks|=64;
  DCDel(dc);
  "Axis line checks %X DONE\n",checks;
}

U0 AxisLinesMeasure()
{
  CDC *dc=DCNew(64,477);
  I64 i,elapsed;
  U64 digest=14695981039346656037;
  F64 start;
  DCFill(dc,BLACK);
  start=tS;
  for (i=0;i<8192;i++) {
    dc->color=(i+(i>>6))&15;
    GrLine(dc,i&63,485-(i&3),i&63,-14-(i&7));
  }
  elapsed=ToI64((tS-start)*1000000);
  for (i=0;i<dc->height*dc->width_internal;i++)
    digest=(digest^dc->body[i])*1099511628211;
  DCDel(dc);
  "Vertical lines %016X %d DONE\n",digest,elapsed;

  dc=DCNew(256,256);
  DCFill(dc,BLACK);
  digest=14695981039346656037;
  start=tS;
  for (i=0;i<4096;i++) {
    dc->color=ROP_XOR|7;
    if (i>>8==15) dc->color=ROP_XOR|(i&15);
    GrLine(dc,i&255,259,i&255,-5);
    dc->color=ROP_XOR|3;
    if (i>>8==15) dc->color=ROP_XOR|(i&15);
    GrLine(dc,-5,i&255,259,i&255);
  }
  elapsed=ToI64((tS-start)*1000000);
  for (i=0;i<dc->height*dc->width_internal;i++)
    digest=(digest^dc->body[i])*1099511628211;
  DCDel(dc);
  "Axis XOR %016X %d DONE\n",digest,elapsed;
}

U0 DepthSpanProbe()
{
  CDC *dc=DCNew(19,17);
  I32 *depth;
  I64 i,y,x,n,expected,checks=0;
  Bool good;
  DCDepthBufAlloc(dc);
  depth=dc->depth_buf;
  DCFill(dc,BLUE);
  for (y=0;y<17;y++) {
    dc->body[y*dc->width_internal+19]=123;
    depth[y*dc->width_internal+19]=456;
  }
  depth[2*dc->width_internal+4]=-1;
  depth[4*dc->width_internal+4]=3;
  depth[5*dc->width_internal+4]=5;
  dc->color=GREEN;
  good=GrVLine(dc,4,-2,10,-2,10)==9;
  for (y=0;y<17;y++) {
    i=y*dc->width_internal+4;
    if (y==2)
      good=good && GrPeek(dc,4,y)==BLUE && depth[i]==-1;
    else if (y==4)
      good=good && GrPeek(dc,4,y)==BLUE && depth[i]==3;
    else if (y<=10)
      good=good && GrPeek(dc,4,y)==GREEN && depth[i]==y;
    else
      good=good && GrPeek(dc,4,y)==BLUE && depth[i]==I32_MAX;
    good=good && dc->body[y*dc->width_internal+19]==123 &&
         depth[y*dc->width_internal+19]==456;
  }
  if (good) checks|=1;

  dc->color=ROP_MONO|RED;
  good=GrVLine(dc,7,14,-2,30,14)==15;
  for (y=0;y<15;y++)
    good=good && GrPeek(dc,7,y)==RED &&
         depth[y*dc->width_internal+7]==16+y;
  if (good) checks|=2;

  dc->color=YELLOW;
  good=GrHLine(dc,-2,4,15,0,3)==5;
  for (x=0;x<=4;x++)
    good=good && GrPeek(dc,x,15)==YELLOW &&
         depth[15*dc->width_internal+x]==(x+2)/2;
  if (good) checks|=4;

  good=GrHLine(dc,2,8,16,-3,3)==4;
  for (x=2;x<=8;x++) {
    i=16*dc->width_internal+x;
    if (x<5)
      good=good && GrPeek(dc,x,16)==BLUE && depth[i]==I32_MAX;
    else
      good=good && GrPeek(dc,x,16)==YELLOW && depth[i]==x-5;
  }
  if (good) checks|=8;

  dc->color=ROP_XOR|WHITE;
  good=GrVLine(dc,4,0,10,0,0)==10;
  for (y=0;y<=10;y++) {
    i=y*dc->width_internal+4;
    expected=GREEN^WHITE;
    if (y==4) expected=BLUE^WHITE;
    if (y==2)
      good=good && GrPeek(dc,4,y)==BLUE && depth[i]==-1;
    else
      good=good && GrPeek(dc,4,y)==expected && !depth[i];
  }
  if (good) checks|=16;

  dc->color=ROPF_DITHER|(YELLOW<<16)|RED;
  good=GrVLine(dc,9,1,11,3,13)==11;
  for (y=1;y<=11;y++) {
    expected=RED;
    if ((9^y)&1) expected=YELLOW;
    good=good && GrPeek(dc,9,y)==expected &&
         depth[y*dc->width_internal+9]==y+2;
  }
  if (good) checks|=32;

  DCExtentsInit(dc);
  dc->flags|=DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
  dc->color=WHITE;
  if (!GrVLine(dc,3,11,3,8,0) && dc->min_x==3 && dc->max_x==3 &&
      dc->min_y==3 && dc->max_y==11 && GrPeek(dc,3,3)==BLUE &&
      depth[3*dc->width_internal+3]==I32_MAX)
    checks|=64;
  DCDel(dc);
  "Depth span checks %X DONE\n",checks;
}

U0 DepthSpanMeasure()
{
  CDC *dc=DCNew(256,256);
  I64 axis,i,z,n,elapsed;
  U64 digest;
  F64 start;
  DCDepthBufAlloc(dc);
  for (axis=0;axis<2;axis++) {
    DCDepthBufRst(dc);
    DCFill(dc,BLACK);
    n=0;
    start=tS;
    for (i=0;i<4096;i++) {
      z=1000-16*(i>>8);
      dc->color=(i+(i>>8))&15;
      if (axis)
        n+=GrVLine(dc,i&255,259,-4,z+263,z);
      else
        n+=GrHLine(dc,-4,259,i&255,z,z+263);
    }
    elapsed=ToI64((tS-start)*1000000);
    digest=14695981039346656037;
    for (i=0;i<dc->height*dc->width_internal;i++) {
      digest=(digest^dc->body[i])*1099511628211;
      digest=(digest^dc->depth_buf[i])*1099511628211;
    }
    if (n!=4096*256)
      "Depth span count %d ERROR\n",n;
    else if (axis)
      "Gradient vertical %016X %d DONE\n",digest,elapsed;
    else
      "Gradient horizontal %016X %d DONE\n",digest,elapsed;
  }
  DCDel(dc);
}

U0 OffscreenDitherSpanProbe()
{
  CDC *dc=DCNew(19,17),*expected=DCNew(19,17);
  CTask *task=Fs;
  I64 pass,prob,i,x,y,z,h,v,h1,v1,n,m,actual_seed,old_seed=task->rand_seed;
  U32 old_flags=task->task_flags;
  U16 choice;
  Bool good=TRUE;
  DCDepthBufAlloc(dc);
  DCDepthBufAlloc(expected);
  for (pass=0;pass<4;pass++) {
    DCFill(dc,BLUE);
    DCFill(expected,BLUE);
    DCDepthBufRst(dc);
    DCDepthBufRst(expected);
    i=7*dc->width_internal+6;
    dc->depth_buf[i]=expected->depth_buf[i]=1;
    i=4*dc->width_internal+11;
    dc->depth_buf[i]=expected->depth_buf[i]=-1;
    prob=pass*32768;
    if (prob>65535) prob=65535;
    if (pass==3) prob=65536;
    dc->color=ROPF_PROBABILITY_DITHER|(YELLOW<<16)|RED;
    if (pass==1) dc->color|=ROP_MONO;
    dc->dither_probability_u16=prob;
    Seed(0x12345678);
    h=GrHLine(dc,22,-4,7,20,-6);
    v=GrVLine(dc,11,20,-3,19,-4);
    h1=GrHLine(dc,18,18,16,7,99);
    v1=GrVLine(dc,18,16,16,5,99);
    good=good && !GrVLine(dc,18,16,16,-1,-1);
    good=good && !GrHLine(dc,-4,-2,7,0,0);
    actual_seed=task->rand_seed;
    Seed(0x12345678);
    n=0;
    m=0;
    for (x=0;x<19;x++) {
      choice=RandU16;
      i=7*expected->width_internal+x;
      z=x-2;
      if (0<=z<=expected->depth_buf[i]) {
        expected->depth_buf[i]=z;
        expected->body[i]=RED;
        if (choice<prob) expected->body[i]=YELLOW;
        n++;
      }
    }
    choice=RandU16;
    for (y=0;y<17;y++) {
      choice=RandU16;
      i=y*expected->width_internal+11;
      z=y-1;
      if (0<=z<=expected->depth_buf[i]) {
        expected->depth_buf[i]=z;
        expected->body[i]=RED;
        if (choice<prob) expected->body[i]=YELLOW;
        m++;
      }
    }
    choice=RandU16;
    i=16*expected->width_internal+18;
    choice=RandU16;
    expected->depth_buf[i]=7;
    expected->body[i]=RED;
    if (choice<prob) expected->body[i]=YELLOW;
    choice=RandU16;
    choice=RandU16;
    expected->depth_buf[i]=5;
    expected->body[i]=RED;
    if (choice<prob) expected->body[i]=YELLOW;
    choice=RandU16;
    choice=RandU16;
    choice=RandU16;
    good=good && h==n && v==m && h1==1 && v1==1 && actual_seed==task->rand_seed;
    for (i=0;i<dc->height*dc->width_internal;i++)
      good=good && dc->body[i]==expected->body[i] &&
           dc->depth_buf[i]==expected->depth_buf[i];
  }
  // A probability above every U16 choice gives deterministic pixels even
  // when the RNG mixes a timer sample into each step.
  DCFill(dc,BLUE);
  DCDepthBufRst(dc);
  dc->dither_probability_u16=65536;
  Seed(0);
  h=GrHLine(dc,0,18,0,0,0);
  good=good && h==19 && !(task->task_flags&(1<<TASKf_NONTIMER_RAND));
  for (x=0;x<dc->width_internal;x++)
    if (x<dc->width)
      good=good && dc->body[x]==YELLOW && !dc->depth_buf[x];
    else
      good=good && dc->body[x]==BLUE && dc->depth_buf[x]==I32_MAX;
  task->rand_seed=old_seed;
  task->task_flags=(task->task_flags&~(1<<TASKf_NONTIMER_RAND))|
    (old_flags&(1<<TASKf_NONTIMER_RAND));
  DCDel(expected);
  DCDel(dc);
  "Offscreen dither %d DONE\n",good;
}

U0 WindowDitherSpanProbe()
{
  CDC *dc=DCNew(19,17),*expected=DCNew(19,17);
  CTask *task=Fs;
  I64 save[7],i,x,y,z,h,v,n=0,m=0,actual_seed,old_seed=task->rand_seed;
  U32 old_flags=task->task_flags;
  U16 choice;
  Bool good;
  DCDepthBufAlloc(dc);
  DCDepthBufAlloc(expected);
  DCFill(dc,BLUE);
  DCFill(expected,BLUE);
  i=7*dc->width_internal+6;
  dc->depth_buf[i]=expected->depth_buf[i]=7;
  i=4*dc->width_internal+11;
  dc->depth_buf[i]=expected->depth_buf[i]=-1;
  save[0]=task->pix_left; save[1]=task->pix_right;
  save[2]=task->pix_top; save[3]=task->pix_bottom;
  save[4]=task->scroll_x; save[5]=task->scroll_y; save[6]=task->scroll_z;
  task->pix_left=3; task->pix_right=16;
  task->pix_top=2; task->pix_bottom=14;
  task->scroll_x=-2; task->scroll_y=1; task->scroll_z=5;
  dc->win_task=task;
  dc->flags|=DCF_SCRN_BITMAP|DCF_ON_TOP;
  dc->color=ROPF_PROBABILITY_DITHER|(YELLOW<<16)|RED;
  dc->dither_probability_u16=32768;
  Seed(0x12345678);
  h=GrHLine(dc,20,-2,4,18,-4);
  v=GrVLine(dc,10,18,-4,14,-8);
  actual_seed=task->rand_seed;
  dc->flags&=~(DCF_SCRN_BITMAP|DCF_ON_TOP);
  task->pix_left=save[0]; task->pix_right=save[1];
  task->pix_top=save[2]; task->pix_bottom=save[3];
  task->scroll_x=save[4]; task->scroll_y=save[5]; task->scroll_z=save[6];

  Seed(0x12345678);
  for (x=3;x<=16;x++) {
    choice=RandU16;
    i=7*expected->width_internal+x;
    z=x+2;
    if (z<=expected->depth_buf[i]) {
      expected->depth_buf[i]=z;
      expected->body[i]=RED;
      if (choice<32768) expected->body[i]=YELLOW;
      n++;
    }
  }
  choice=RandU16;
  for (y=2;y<=14;y++) {
    choice=RandU16;
    i=y*expected->width_internal+11;
    z=y-2;
    if (z<=expected->depth_buf[i]) {
      expected->depth_buf[i]=z;
      expected->body[i]=RED;
      if (choice<32768) expected->body[i]=YELLOW;
      m++;
    }
  }
  choice=RandU16;
  good=h==n && v==m && actual_seed==task->rand_seed;
  for (i=0;i<dc->height*dc->width_internal;i++)
    good=good && dc->body[i]==expected->body[i] &&
         dc->depth_buf[i]==expected->depth_buf[i];
  task->rand_seed=old_seed;
  task->task_flags=(task->task_flags&~(1<<TASKf_NONTIMER_RAND))|
    (old_flags&(1<<TASKf_NONTIMER_RAND));
  DCDel(expected);
  DCDel(dc);
  "Window dither %d DONE\n",good;
}

U0 CoveredDepthSpanProbe()
{
  CDC *dc=DCNew(37,33),*expected=DCNew(37,33);
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  I64 x,y,i,h,v,n=0,m=0,z,flags=GetRFlags,old_flags=dc->flags;
  U16 saved_z[25];
  Bool good;
  DCDepthBufAlloc(dc);
  DCDepthBufAlloc(expected);
  DCFill(dc,BLUE);
  DCFill(expected,BLUE);
  i=8*dc->width_internal+5;
  dc->depth_buf[i]=expected->depth_buf[i]=7;
  i=8*dc->width_internal+20;
  dc->depth_buf[i]=expected->depth_buf[i]=-1;
  i=7*dc->width_internal+19;
  dc->depth_buf[i]=expected->depth_buf[i]=7;
  task->pix_left=3; task->pix_right=34;
  task->pix_top=2; task->pix_bottom=30;
  task->scroll_x=-2; task->scroll_y=1; task->scroll_z=5;
  task->win_z_num=1;
  dc->win_task=task;
  dc->flags|=DCF_SCRN_BITMAP;
  CLI
  for (y=0;y<5;y++)
    for (x=0;x<5;x++) {
      saved_z[y*5+x]=gr.win_z_buf[y*TEXT_COLS+x];
      gr.win_z_buf[y*TEXT_COLS+x]=1;
      if (y==1 && (x==1 || x==3) || x==2 && (y==2 || y==3))
        gr.win_z_buf[y*TEXT_COLS+x]=2;
    }
  dc->color=RED;
  h=GrHLine(dc,32,-3,5,31,-4);
  dc->color=ROP_MONO|GREEN;
  v=GrVLine(dc,18,29,-4,28,-5);
  for (y=0;y<5;y++)
    for (x=0;x<5;x++)
      gr.win_z_buf[y*TEXT_COLS+x]=saved_z[y*5+x];
  SetRFlags(flags);
  dc->win_task=old_task;
  dc->flags=old_flags;
  for (x=3;x<=33;x++) {
    i=8*expected->width_internal+x;
    z=x+3;
    if (x>>3!=1 && x>>3!=3 && z<=expected->depth_buf[i]) {
      expected->depth_buf[i]=z;
      expected->body[i]=RED;
      n++;
    }
  }
  for (y=2;y<=30;y++) {
    i=y*expected->width_internal+19;
    z=y+1;
    if (y>>3!=2 && y>>3!=3 && z<=expected->depth_buf[i]) {
      expected->depth_buf[i]=z;
      expected->body[i]=GREEN;
      m++;
    }
  }
  good=h==n && v==m && n==13 && m==13;
  for (i=0;i<dc->height*dc->width_internal;i++)
    good=good && dc->body[i]==expected->body[i] &&
         dc->depth_buf[i]==expected->depth_buf[i];
  DCDel(dc);
  DCDel(expected);
  Free(task);
  "Covered depth spans %d DONE\n",good;
}

HorizontalLinesProbe;
HorizontalLinesMeasure;
HorizontalDepthProbe;
HorizontalDepthMeasure;
AxisLinesProbe;
AxisLinesMeasure;
DepthSpanProbe;
DepthSpanMeasure;
WindowDitherSpanProbe;
OffscreenDitherSpanProbe;
CoveredDepthSpanProbe;
