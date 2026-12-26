// Time the same GrSetUpTables call in fresh buffers on both DVDs.
// Only the UnholyOS test kernel supplies the private native callback.
U0 GrInitTime()
{
  U0 (*setup)();
  CHashExport *entry=HashFind("BootGrSetup",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  CGrGlbls *old=MAlloc(sizeof(CGrGlbls));
  CDC *image=DCNew(GR_WIDTH,GR_HEIGHT);
  U8 *bits=MAlloc(2048),*colors=MAlloc(2048);
  I64 i,n,t,flags,ticks[9];
  Bool valid=TRUE;
  if (entry)
    setup=entry->val;
  else
    setup=&GrSetUpTables;
  for (n=0;n<9;n++) {
    flags=GetRFlags;
    CLI
    MemCpy(old,&gr,sizeof(CGrGlbls));
    gr.scrn_image=image;
    gr.to_8_bits=bits;
    gr.to_8_colors=colors;
    MemSet(bits,0x55,2048);
    MemSet(colors,0x55,2048);
    MemSet(gr.circle_lo,0,sizeof(gr.circle_lo));
    MemSet(gr.circle_hi,0,sizeof(gr.circle_hi));
    MemSet(gr.pen_brushes,0,sizeof(gr.pen_brushes));
    MemSet(gr.collision_pen_brushes,0,sizeof(gr.collision_pen_brushes));
    MemSet(gr.even_pen_brushes,0,sizeof(gr.even_pen_brushes));
    MemSet(gr.odd_pen_brushes,0,sizeof(gr.odd_pen_brushes));
    MemSet(gr.scrn_zoom_tables,0,sizeof(gr.scrn_zoom_tables));
    try {
      t=GetTSC;
      (*setup)();
      ticks[n]=GetTSC-t;
    } catch {
      MemCpy(&gr,old,sizeof(CGrGlbls));
      SetRFlags(flags);
      PutExcept;
      return;
    }
    if (MemCmp(gr.to_8_bits,old->to_8_bits,2048) ||
        MemCmp(gr.to_8_colors,old->to_8_colors,2048) ||
        MemCmp(gr.circle_lo,old->circle_lo,sizeof(gr.circle_lo)) ||
        MemCmp(gr.circle_hi,old->circle_hi,sizeof(gr.circle_hi)))
      valid=FALSE;
    for (i=0;i<GR_PEN_BRUSHES_NUM;i++) {
      t=gr.pen_brushes[i]->width_internal*i;
      if (MemCmp(gr.pen_brushes[i]->body,old->pen_brushes[i]->body,t) ||
          MemCmp(gr.collision_pen_brushes[i]->body,old->collision_pen_brushes[i]->body,t) ||
          MemCmp(gr.even_pen_brushes[i]->body,old->even_pen_brushes[i]->body,t) ||
          MemCmp(gr.odd_pen_brushes[i]->body,old->odd_pen_brushes[i]->body,t))
        valid=FALSE;
      DCDel(gr.pen_brushes[i]);
      DCDel(gr.collision_pen_brushes[i]);
      DCDel(gr.even_pen_brushes[i]);
      DCDel(gr.odd_pen_brushes[i]);
    }
    for (i=1;i<=GR_SCRN_ZOOM_MAX;i++) {
      if (MemCmp(gr.scrn_zoom_tables[i],old->scrn_zoom_tables[i],256*i))
        valid=FALSE;
      Free(gr.scrn_zoom_tables[i]);
    }
    MemCpy(&gr,old,sizeof(CGrGlbls));
    SetRFlags(flags);
  }
  DCDel(image);
  Free(bits);
  Free(colors);
  Free(old);
  for (n=0;n<9;n++)
    "Table clocks %d %d\n",n,ticks[n];
  "Graphics timing %d %d DONE\n",!!entry,valid;
}

GrInitTime;
