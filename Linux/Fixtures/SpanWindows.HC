// GrHLine and GrVLine in Terry A. Davis's Adam/Gr/GrBitMap.HC.
// Move the start of each span across a character cell. Every rejected
// depth and every covered pixel consumes a sample on a span. GrLine
// samples only visible points and leaves the depth buffer untouched.
I64 SpanWindows(Bool line)
{
  static I64 want[40]={
    0x2C7425EAC8BC1B78,0x548B4DE2C72833A3,0xA27B52450AB4F59A,
    0x0,0xDFF14F1A50F38800,
    0xB76E712E270E4000,0x59B7F37C5CCD6BC1,0xA633A8E72BD06850,
    0xA70908F5917F7B18,0xDFF14F1A50F38800,
    0x3922CFF1D24CF800,0x59B7F37C5CCD6BC1,0x478C01D45A504446,
    0x371DAEA31318CBFC,0xDFF14F1A50F38800,
    0x664B6790AE576F78,0xEB20BF2F8359D5F3,0x505FC5C8C1549B96,
    0x899CFE02FFFC0AE4,0xDFF14F1A50F38800,
    0x4B483BC5C4DA4200,0x49C37319CA33C1CB,0x13A96E408A029C7A,
    0x0,0xDFF14F1A50F38800,
    0x4B483BC5C4DA4200,0xB64217D05FCE06AB,0x5218B029B18CD914,
    0xC35AC8BB754BB000,0x59B6DE19412608DE,
    0x4B483BC5C4DA4200,0x2C45DED132F68410,0x9D51093316AF4E14,
    0xC35AC8BB754BB000,0xAFFFDADC32959C00,
    0x4B483BC5C4DA4200,0xC187D6B89D654DD1,0x2D062F44B736D47A,
    0xC35AC8BB754BB000,0xDFF14F1A50F38800};
  I64 mask=0;
  CDC *dc=DCNew(37,33);
  CTask *task=CAlloc(sizeof(CTask)),*old=dc->win_task;
  I64 f=Fs->task_flags,seed=Fs->rand_seed,flags,i,j,k,x,y,m,n,r,a,b;
  I64 h,d,s,c,l,t,off;
  U16 saved[25];

  task->pix_left=3;
  task->pix_top=2;
  task->pix_right=34;
  task->pix_bottom=30;
  task->scroll_x=-2;
  task->scroll_y=1;
  task->scroll_z=5;
  task->win_z_num=1;
  dc->win_task=task;
  n=dc->width_internal*dc->height;
  for (m=0;m<4;m++) {
    if (m==1) DCDepthBufAlloc(dc);
    if (m==2) task->next_task=sys_winmgr_task;
    if (m==3) task->next_task=NULL;
    h=d=s=c=l=0;
    for (j=0;j<32;j++) {
      dc->flags=0;
      DCFill(dc,BLUE);
      if (m) {
        DCDepthBufRst(dc);
        for (i=0;i<n;i+=9) dc->depth_buf[i]=-1;
      }
      dc->flags=DCF_SCRN_BITMAP;
      dc->color=ROPF_PROBABILITY_DITHER|(YELLOW<<16)|RED;
      if (j&8) dc->color|=ROP_MONO;
      if (j&16) dc->color=ROPF_PROBABILITY_DITHER|(YELLOW<<16)|ROP_XOR|RED;
      if (line && m==1 && j&8)
        dc->color=ROPF_PROBABILITY_DITHER|ROP_COLLISION;
      if (line && m==2)
        dc->color=ROPF_DITHER|(CYAN<<16)|ROP_XOR|YELLOW;
      if (line && m==3)
        dc->flags|=DCF_ON_TOP;
      dc->db_z=345;
      dc->collision_cnt=0;
      dc->dither_probability_u16=(j&7)*8192;
      Seed(0x4F3812+j);
      flags=GetRFlags;
      CLI
      for (y=0;y<5;y++)
        for (x=0;x<5;x++) {
          i=y*TEXT_COLS+x;
          saved[y*5+x]=gr.win_z_buf[i];
          gr.win_z_buf[i]=1+((x^y^j)&1);
        }
      a=(j&7)+2;
      b=a+26;
      if (m==3) {
        a=-4;
        b=41;
      }
      k=(j&7)+7;
      if (line) {
        r=GrLine(dc,b,a,a,b);
        t=GrLine(dc,a,2,b,k);
        if (!m)
          off=GrLine3(dc,k,25,-3,28,8,9);
        else
          off=GrLine(dc,k,k,k,k);
      } else {
        r=GrHLine(dc,b,a,k,29,-8);
        t=GrVLine(dc,k,a,b,18,-7);
        off=GrHLine(dc,k,k,k,1,43);
      }
      for (y=0;y<5;y++)
        for (x=0;x<5;x++)
          gr.win_z_buf[y*TEXT_COLS+x]=saved[y*5+x];
      SetRFlags(flags);
      c=c*31+r*65536+t*256+off;
      s=s*31+Fs->rand_seed;
      l=l*31+dc->color;
      if (line) l+=dc->db_z*311+dc->collision_cnt;
      for (i=0;i<n;i++) {
        h=h*31+dc->body[i];
        if (m) d=d*31+dc->depth_buf[i];
      }
    }
    i=m*5+line*20;
    if (c==want[i]) Bts(&mask,m*5);
    if (s==want[i+1]) Bts(&mask,m*5+1);
    if (h==want[i+2]) Bts(&mask,m*5+2);
    if (d==want[i+3]) Bts(&mask,m*5+3);
    if (l==want[i+4]) Bts(&mask,m*5+4);
  }
  Fs->rand_seed=seed;
  LBEqu(&Fs->task_flags,TASKf_NONTIMER_RAND,Bt(&f,TASKf_NONTIMER_RAND));
  dc->win_task=old;
  dc->flags=0;
  DCDel(dc);
  Free(task);
  return mask;
}

// Check the order of overlapping pixel and depth stores.
I64 SpanOverlap()
{
  static I64 want[20]={
    0xA118AF025995E196,0x891AF11841A4FF8C,0xF373BC89D58E84E3,
    0x4057113760085AAE,0xD4E65D380C4F1A67,
    0xE70B08C0E9BC92B7,0x891AF11841A4FF8C,0x1161F4186F8571C7,
    0xBC23F23C618CD174,0xD4E65D380C4F1A67,
    0x7A19DC3A9C800F61,0x272F7D23B9E9B16B,0x4D8C5DFF171C9B63,
    0xE6BD65F521961752,0xD4E65D380C4F1A67,
    0x3099241D3563D304,0x891AF11841A4FF8C,0x117D40AB5A9D046E,
    0xD717C353746DE883,0xF080ECA2CADF62E9};
  I64 mask=0;
  CDC *dc=DCNew(31,13);
  I64 f=Fs->task_flags,seed=Fs->rand_seed,i,j,k,m,n=dc->width_internal*dc->height;
  I64 h,d,s,c,e,a,b;
  U8 *body=dc->body;
  DCDepthBufAlloc(dc);
  dc->bkcolor=BLACK;
  for (m=0;m<4;m++) {
    h=d=s=c=e=0;
    for (j=0;j<24;j++) {
      dc->body=dc->depth_buf(U8 *)+j*4;
      for (i=0;i<n;i++) dc->depth_buf[i]=(i*37+j*13)&127;
      dc->color=RED;
      if (m==1) dc->color=ROPF_DITHER|(CYAN<<16)|ROP_MONO|YELLOW;
      if (m==2) dc->color=ROPF_PROBABILITY_DITHER|(RED<<16)|ROP_XOR|GREEN;
      if (m==3) dc->color=ROP_COLLISION;
      dc->dither_probability_u16=23143;
      dc->collision_cnt=0;
      dc->flags=0;
      dc->min_x=dc->min_y=dc->nearest_dist=I64_MAX;
      dc->max_x=dc->max_y=I64_MIN;
      dc->cur_x=19;
      dc->cur_y=-1;
      Seed(901+j);
      a=-3;
      b=43;
      if (j&4) a=-0x100000003;
      if (j&8) b=0x100000009;
      k=GrHLine(dc,a,b,0,5,5);
      k=k*31+GrVLine(dc,j&7,b,a,30,-4);
      if (j&16) dc->flags=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST;
      k=k*31+GrHLine(dc,b,a,1,27,1);
      k=k*31+GrVLine(dc,j,a,b,7,19);
      c=c*31+k;
      s=s*31+Fs->rand_seed;
      e=e*31+dc->collision_cnt+dc->nearest_dist;
      e=e*31+dc->min_x*27+dc->max_x*53+dc->min_y*77+dc->max_y;
      for (i=0;i<n;i++) {
        h=h*31+dc->body[i];
        d=d*31+dc->depth_buf[i];
      }
    }
    if (c==want[m*5]) Bts(&mask,m*5);
    if (s==want[m*5+1]) Bts(&mask,m*5+1);
    if (h==want[m*5+2]) Bts(&mask,m*5+2);
    if (d==want[m*5+3]) Bts(&mask,m*5+3);
    if (e==want[m*5+4]) Bts(&mask,m*5+4);
  }
  Fs->rand_seed=seed;
  LBEqu(&Fs->task_flags,TASKf_NONTIMER_RAND,Bt(&f,TASKf_NONTIMER_RAND));
  dc->body=body;
  DCDel(dc);
  return mask;
}

// GrLine temporarily disables depth writes, even for brushes.
I64 SpanSteps()
{
  static I64 want[20]={
    0x2BA44DA6933E0000,0xC6E86416BCD6E251,0xD126DF13FA36FA58,
    0x549524AB754BB000,0xF4DBE2C6833411F3,
    0x2BA44DA6933E0000,0x1C318B336A93B010,0xD924EF44E2E8A4FD,
    0x549524AB754BB000,0x51ABCD9C931AF073,
    0x2BA44DA6933E0000,0x1C318B336A93B010,0xA6E3DB548AB45000,
    0x549524AB754BB000,0x6ECC3C1EC647A78A,
    0x489E3B829A420000,0xB3B848BC8C2BD749,0xB75C7F845E9DDBAB,
    0x549524AB754BB000,0xCE97BC7402F56BD2};
  I64 mask=0;
  CDC *dc=DCNew(37,33),*brush=DCNew(5,3);
  I64 f=Fs->task_flags,seed=Fs->rand_seed,i,j,k,m,n=dc->width_internal*dc->height;
  I64 h,d,s,c,e,a,b,t,start;
  I32 *db;
  DCDepthBufAlloc(dc);
  db=dc->depth_buf;
  dc->bkcolor=BLACK;
  DCFill(brush,GREEN);
  brush->body[1]=brush->body[10]=TRANSPARENT;
  brush->x0=2;
  brush->y0=1;
  for (m=0;m<4;m++) {
    h=d=s=c=e=0;
    for (j=0;j<32;j++) {
      dc->flags=0;
      DCFill(dc,BLUE);
      DCDepthBufRst(dc);
      for (i=0;i<n;i+=11) db[i]=-1;
      dc->color=ROPF_PROBABILITY_DITHER|(RED<<16)|GREEN;
      if (m==1) dc->color=ROPF_DITHER|(CYAN<<16)|ROP_XOR|YELLOW;
      if (m==2) dc->color=ROP_COLLISION;
      if (m==3) dc->brush=brush;
      dc->dither_probability_u16=22810;
      dc->collision_cnt=0;
      dc->db_z=83;
      dc->min_x=dc->min_y=dc->nearest_dist=I64_MAX;
      dc->max_x=dc->max_y=I64_MIN;
      dc->cur_x=19;
      dc->cur_y=-1;
      if (j&8) dc->flags|=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST;
      if (j&16) dc->flags|=DCF_DONT_DRAW;
      Seed(1000+j);
      t=j&3;
      start=(j>>2)&1;
      a=j-10;
      b=36-j;
      k=GrLine(dc,42,a,-9,b,t,start);
      k=k*31+GrLine(dc,b,41,a,-12,t,start);
      k=k*31+GrLine(dc,12,-3,15,-4,t,start);
      c=c*31+k*65536+(dc->depth_buf==db)*256+dc->db_z;
      s=s*31+Fs->rand_seed;
      e=e*31+dc->collision_cnt+dc->nearest_dist+dc->color;
      e=e*31+dc->min_x*27+dc->max_x*53+dc->min_y*77+dc->max_y;
      for (i=0;i<n;i++) {
        h=h*31+dc->body[i];
        d=d*31+db[i];
      }
      dc->brush=NULL;
    }
    if (c==want[m*5]) Bts(&mask,m*5);
    if (s==want[m*5+1]) Bts(&mask,m*5+1);
    if (h==want[m*5+2]) Bts(&mask,m*5+2);
    if (d==want[m*5+3]) Bts(&mask,m*5+3);
    if (e==want[m*5+4]) Bts(&mask,m*5+4);
  }
  Fs->rand_seed=seed;
  LBEqu(&Fs->task_flags,TASKf_NONTIMER_RAND,Bt(&f,TASKf_NONTIMER_RAND));
  DCDel(dc);
  DCDel(brush);
  return mask;
}

Bool SpanTrapSite(I64 i,U8 *name)
{
  I64 off;
  CHash *sym;
  if (!Fs->except_callers[i]) return FALSE;
  sym=FunSegFind(Fs->except_callers[i],&off);
  return sym && ChkPtr(sym) && sym->str && ChkPtr(sym->str) &&
         off>0 && !StrCmp(name,sym->str);
}

I64 SpanFar(CDC *dc,I64 first,I64 last,I64 y,I64 z1,I64 z2,Bool vert)
{
  I64 noreg res;
  I64 *bp;
  U8 *name="GrHLine";
  if (vert) name="GrVLine";
  try {
    if (vert)
      res=GrVLine(dc,y,first,last,z1,z2);
    else
      res=GrHLine(dc,first,last,y,z1,z2);
  } catch {
    Fs->catch_except=TRUE;
    res=-2;
    bp=Fs->except_rbp;
    if (Fs->except_ch=='DivZero' && SpanTrapSite(1,name) &&
        SpanTrapSite(2,"SpanFar") && bp && ChkPtr(bp)) {
      bp=*bp;
      if (bp && ChkPtr(bp) && bp[1]==Fs->except_callers[1]) {
        bp=*bp;
        if (bp && ChkPtr(bp) && bp[1]==Fs->except_callers[2] && bp[2]==dc)
          res=-1;
      }
    }
  }
  return res;
}

// The full signed range has a wrapped endpoint distance of -1.
I64 SpanRange()
{
  static I64 depths[6]={
    0x5B3290FED42B55CD,0xBFFFF19302323451,0x900BCD632C175613,
    0x900BCD632C175613,0x900BCD632C175613,0x272C92187810FDB2};
  I64 mask=0;
  CDC *dc=DCNew(17,11);
  I64 h=0,d=0,c,t,i,j,a,b;
  DCDepthBufAlloc(dc);
  dc->color=RED;
  for (j=0;j<6;j++) {
    DCDepthBufRst(dc);
    DCFill(dc,BLUE);
    h=d=0;
    a=I64_MIN;
    b=I64_MAX;
    if (j&1) a+=3;
    if (j&2 || j==5) b=37;
    if (j&4) a=-8;
    c=GrHLine(dc,a,b,2,62,65);
    t=GrVLine(dc,3,b,a,91,68);
    for (i=0;i<dc->width_internal*dc->height;i++) {
      h=h*31+dc->body[i];
      d=d*31+dc->depth_buf[i];
    }
    if (c==17 && d==depths[j] &&
        ((!j && t==3 && h==0xC0FEBD0B8CFF823) ||
         (j && t==10 && h==0x6D62A72EA9E403B)))
      Bts(&mask,j);
  }
  if (!SpanFar(dc,I64_MIN,I64_MAX,25,0,0x80000000,FALSE)) mask|=64;
  if (SpanFar(dc,I64_MIN,I64_MAX,2,0,0x80000000,FALSE)==-1) mask|=128;
  if (!SpanFar(dc,I64_MIN,I64_MAX,25,0,0x80000000,TRUE)) mask|=256;
  if (SpanFar(dc,I64_MIN,I64_MAX,2,0,0x80000000,TRUE)==-1) mask|=512;
  DCDel(dc);
  return mask;
}

"Window spans %X %X %X %X %X DONE\n",SpanWindows(FALSE),SpanWindows(TRUE),
      SpanOverlap,SpanSteps,SpanRange;
