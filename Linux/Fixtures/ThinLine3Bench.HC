// Exercise the native export when present, and the public source on TempleOS.
Bool (*tl3_line)(CDC *dc,I64 x1,I64 y1,I64 z1,I64 x2,I64 y2,I64 z2,
                 I64 step,I64 start);
I64 tl3_callbacks;
CDC *tl3_dc[3];
I64 tl3_times[9],tl3_results[5];

U0 TL3Transform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  tl3_callbacks++;
  *x+=3;
  *y-=2;
  *z+=7;
}

I64 TL3Draw(CDC *dc,I64 mode,I64 *elapsed)
{
  I64 i,x,y,x2,y2,n=0,flags=GetRFlags,old_flags=dc->flags;
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  U16 saved[16*15];
  F64 start;
  DCFill(dc,BLUE);
  dc->db_z=37;
  if (mode==2) {
    task->next_task=task;
    task->pix_left=3; task->pix_right=123;
    task->pix_top=2; task->pix_bottom=115;
    task->scroll_x=-2; task->scroll_y=1;
    task->win_z_num=1;
    dc->win_task=task;
    dc->flags|=DCF_SCRN_BITMAP;
    CLI
    for (y=0;y<15;y++)
      for (x=0;x<16;x++) {
        saved[y*16+x]=gr.win_z_buf[y*TEXT_COLS+x];
        gr.win_z_buf[y*TEXT_COLS+x]=1+((x^y)&1);
      }
  }
  start=tS;
  for (i=0;i<4096;i++) {
    x=(i*37)%139-7;
    y=(i*23)%131-7;
    x2=124-x; y2=116-y;
    if (!mode) {
      if (i&1) x2=x;
      else y2=y;
    }
    dc->color=(i>>2)&15;
    if (i&1) dc->color|=ROP_XOR;
    if (i&2) n+=(*tl3_line)(dc,x2,y2,13,x,y,7,1,0);
    else n+=(*tl3_line)(dc,x,y,7,x2,y2,13,1,0);
  }
  *elapsed=ToI64((tS-start)*1000000);
  if (mode==2) {
    for (y=0;y<15;y++)
      for (x=0;x<16;x++)
        gr.win_z_buf[y*TEXT_COLS+x]=saved[y*16+x];
    SetRFlags(flags);
  }
  dc->win_task=old_task;
  dc->flags=old_flags;
  Free(task);
  return n;
}

Bool TL3Checks()
{
  CDC *a=DCNew(19,17),*b=DCNew(19,17);
  I64 bytes=a->width_internal*a->height;
  Bool good=TRUE;
  DCFill(a,BLUE); DCFill(b,BLUE);
  a->color=b->color=ROP_XOR|GREEN;
  a->transform=&TL3Transform;
  a->flags|=DCF_TRANSFORMATION|DCF_SYMMETRY;
  DCSymmetrySet(a,9,0,9,1);
  tl3_callbacks=0;
  good=(*tl3_line)(a,1,5,3,4,8,9,1,0) && tl3_callbacks==2 &&
    (a->flags&DCF_TRANSFORMATION) && (a->flags&DCF_SYMMETRY) && a->db_z==0;
  GrLine(b,14,3,11,6);
  GrLine(b,4,3,7,6);
  good=good && !MemCmp(a->body,b->body,bytes);
  a->flags|=DCF_JUST_MIRROR;
  good=good && (*tl3_line)(a,1,5,3,4,8,9,1,0) && tl3_callbacks==4;
  GrLine(b,14,3,11,6);
  good=good && !MemCmp(a->body,b->body,bytes);
  a->flags&=~(DCF_TRANSFORMATION|DCF_SYMMETRY|DCF_JUST_MIRROR);
  a->db_z=73;
  good=good && !(*tl3_line)(a,-9,-8,0,-3,-1,0,1,0) && a->db_z==73;
  DCExtentsInit(a);
  a->flags|=DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
  good=good && (*tl3_line)(a,17,15,9,3,4,8,1,0) && a->min_x==3 &&
    a->max_x==17 && a->min_y==4 && a->max_y==15 &&
    !MemCmp(a->body,b->body,bytes);
  a->flags&=~(DCF_RECORD_EXTENTS|DCF_DONT_DRAW);
  a->color=b->color=ROPF_DITHER|(YELLOW<<16)|RED;
  good=good && (*tl3_line)(a,0,10,7,6,16,9,1,0) &&
    GrLine(b,0,10,6,16) && !MemCmp(a->body,b->body,bytes);
  DCDel(a); DCDel(b);
  return good;
}

U0 TL3Run()
{
  CHash *entry=HashFind("GrLine3",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  CDC *scratch=DCNew(125,117);
  I64 mode,sample,unused,n,bytes=scratch->width_internal*scratch->height;
  Bool good=TRUE;
  tl3_line=&GrLine3;
  if (entry) tl3_line=HashVal(entry);
  tl3_results[4]=entry!=NULL;
  good=TL3Checks;
  for (mode=0;mode<3;mode++) {
    tl3_dc[mode]=DCNew(125,117);
    tl3_results[mode]=TL3Draw(tl3_dc[mode],mode,&unused);
  }
  for (sample=0;sample<3;sample++)
    for (mode=0;mode<3;mode++) {
      n=TL3Draw(scratch,mode,&tl3_times[mode*3+sample]);
      good=good && n==tl3_results[mode] && scratch->db_z==tl3_dc[mode]->db_z &&
        !MemCmp(scratch->body,tl3_dc[mode]->body,bytes);
    }
  tl3_results[3]=good;
  DCDel(scratch);
  "TL3RESULT %X %X %X\n",tl3_dc,tl3_times,tl3_results;
}

TL3Run;
