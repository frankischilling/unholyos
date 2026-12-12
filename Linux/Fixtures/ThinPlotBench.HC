Bool (*tp_plot)(CDC *dc,I64 x,I64 y,I64 z);
CDC *tp_dc[3];
I64 tp_times[15],tp_results[5];

I64 TPDraw(CDC *dc,I64 mode,I64 *elapsed)
{
  I64 i,x,y,z,n=0;
  F64 start;
  DCFill(dc,BLUE);
  DCDepthBufRst(dc);
  start=tS;
  for (i=0;i<65536;i++) {
    x=(i*37)%125;
    y=(i*23)%117;
    if (mode==1) {
      x=(i*37)%149-12;
      y=(i*23)%141-12;
    }
    z=(i&63)-8;
    dc->color=(i>>2)&15;
    if (i&1) dc->color|=ROP_XOR;
    else if (i&2) dc->color|=ROP_MONO;
    if (mode==2) dc->color|=ROPF_DITHER|(YELLOW<<16);
    n+=(*tp_plot)(dc,x,y,z);
  }
  *elapsed=ToI64((tS-start)*1000000);
  return n;
}

Bool TPChecks()
{
  CDC *dc=DCNew(13,11);
  Bool good=TRUE;
  DCFill(dc,BLUE);
  dc->color=ROP_XOR|RED;
  good=(*tp_plot)(dc,12,10,31) && dc->db_z==31 &&
    dc->body[10*16+12]==(BLUE^RED) && dc->color==(ROP_XOR|RED);
  good=good && (*tp_plot)(dc,13,10,-9) && dc->db_z==-9 &&
    dc->body[10*16+13]==BLUE;
  DCExtentsInit(dc);
  dc->flags|=DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
  good=good && (*tp_plot)(dc,5,4,23) && dc->db_z==23 &&
    dc->min_x==5 && dc->max_x==5 && dc->min_y==4 && dc->max_y==4 &&
    dc->body[4*16+5]==BLUE;
  dc->flags&=~(DCF_RECORD_EXTENTS|DCF_DONT_DRAW);
  DCDepthBufAlloc(dc);
  dc->color=GREEN;
  good=good && (*tp_plot)(dc,5,4,3) && (*tp_plot)(dc,5,4,4) &&
    (*tp_plot)(dc,5,4,-1) && dc->db_z==-1 && dc->depth_buf[4*16+5]==3 &&
    dc->body[4*16+5]==GREEN;
  DCDel(dc);
  return good;
}

U0 TPRun()
{
  CHash *entry=HashFind("GrPlot3",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  CDC *scratch=DCNew(125,117);
  I64 mode,sample,unused,n,bytes=scratch->width_internal*scratch->height;
  Bool good;
  tp_plot=&GrPlot3;
  if (entry) tp_plot=HashVal(entry);
  tp_results[4]=entry!=NULL;
  good=TPChecks;
  for (mode=0;mode<3;mode++) {
    tp_dc[mode]=DCNew(125,117);
    if (mode==2) DCDepthBufAlloc(tp_dc[mode]);
    tp_results[mode]=TPDraw(tp_dc[mode],mode,&unused);
  }
  for (mode=0;mode<3;mode++) {
    if (mode==2) DCDepthBufAlloc(scratch);
    for (sample=0;sample<5;sample++) {
      n=TPDraw(scratch,mode,&tp_times[mode*5+sample]);
      good=good && n==tp_results[mode] && scratch->db_z==55 &&
        !MemCmp(scratch->body,tp_dc[mode]->body,bytes);
      if (mode==2)
        good=good && !MemCmp(scratch->depth_buf,tp_dc[mode]->depth_buf,bytes*4);
    }
  }
  tp_results[3]=good;
  DCDel(scratch);
  "TPRESULT %X %X %X\n",tp_dc,tp_times,tp_results;
}

TPRun;
