U0 AdamGrInitProbe()
{
  I64 i,j,k,n,x,y,lo,hi,checks=0;
  U64 bits,expanded,flags;
  U8 *table,*path;
  CDC *dc[4];
  CHash *entry;
  CHashGeneric *code;
  Bool masks=TRUE,zoom=TRUE,brushes=TRUE,sprites=TRUE,coverage=TRUE;

  for (i=0;i<256;i++) {
    bits=0;
    for (j=0;j<8;j++)
      if (Bt(&i,j))
        bits|=0xFF<<(8*j);
    if (gr.to_8_bits[i]!=bits || gr.to_8_colors[i]!=i*0x0101010101010101)
      masks=FALSE;
  }
  if (masks)
    checks|=1;

  for (n=1;n<=GR_SCRN_ZOOM_MAX;n++) {
    table=gr.scrn_zoom_tables[n];
    for (i=0;i<256;i++) {
      expanded=0;
      for (j=7;j>=0;j--) {
        expanded<<=n;
        if (Bt(&i,j))
          expanded|=(1<<n)-1;
      }
      for (j=0;j<n;j++)
        if (table[i+256*j]!=expanded.u8[j])
          zoom=FALSE;
    }
  }
  if (zoom && gr.scrn_zoom==1 && !gr.scrn_zoom_tables[0])
    checks|=2;

  for (i=1;i<GR_PEN_BRUSHES_NUM;i++) {
    dc[0]=gr.pen_brushes[i];
    dc[1]=gr.collision_pen_brushes[i];
    dc[2]=gr.even_pen_brushes[i];
    dc[3]=gr.odd_pen_brushes[i];
    for (j=0;j<4;j++)
      if (dc[j]->width!=i || dc[j]->height!=i)
        brushes=FALSE;
    if (dc[0]->color!=COLOR_MONO || dc[1]->color!=COLOR_INVALID ||
        dc[2]->color!=COLOR_MONO || dc[3]->color!=COLOR_MONO)
      brushes=FALSE;
    n=i+1;
    for (y=1;y<=i;y++) {
      lo=0;
      hi=0;
      for (x=1;x<=i;x++)
        if (SqrI64(x*2-n)+SqrI64(y*2-n)<n*n) {
          k=x-1-(i>>1);
          if (k<lo) lo=k;
          if (k>hi) hi=k;
        }
      if (gr.circle_lo[i][i-y]!=lo || gr.circle_hi[i][i-y]!=hi)
        brushes=FALSE;
    }
  }
  if (brushes)
    checks|=4;

  bits=0;
  for (i=0;i<=gr.sprite_hash->mask;i++)
    for (entry=gr.sprite_hash->body[i];entry;entry=entry->next) {
      code=entry;
      j=code->user_data0;
      if (entry->type!=SPHT_ELEM_CODE || j<0 || j>=SPT_TYPES_NUM ||
          Bt(&bits,j) || StrCmp(entry->str,DefineSub(j,"ST_SPRITE_ELEM_CODES")))
        sprites=FALSE;
      else
        Bts(&bits,j);
    }
  if (sprites && gr.sprite_hash->mask==511 && bits==(1<<SPT_TYPES_NUM)-1)
    checks|=8;

  path=SrcFileName(&WinZBufUpdate,64);
  if (path && StrMatch("/Adam/Gr/GrInitB.HC",path) &&
      gr.dc && gr.dc1 && gr.dc2 && gr.dc_cache && gr.scrn_image && gr.zoomed_dc &&
      (gr.dc->flags&(DCF_SCRN_BITMAP|DCF_ON_TOP))==(DCF_SCRN_BITMAP|DCF_ON_TOP))
    checks|=16;
  Free(path);
  flags=GetRFlags;
  CLI
  WinZBufUpdate;
  for (i=0;i<TEXT_ROWS*TEXT_COLS;i++)
    if (!Bt(gr.win_uncovered_bitmap,gr.win_z_buf[i]))
      coverage=FALSE;
  SetRFlags(flags);
  if (coverage && gr.highest_uncovered>0)
    checks|=32;
  "Adam graphics init %X DONE\n",checks;
}

AdamGrInitProbe;
