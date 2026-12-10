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

HorizontalLinesProbe;
HorizontalLinesMeasure;
