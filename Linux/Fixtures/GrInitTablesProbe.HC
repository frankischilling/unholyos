// Check the complete tables from Terry A. Davis's Adam/Gr/GrInitB.HC.
U0 GrInitTablesProbe()
{
  I64 i,j,x,y,k,d,lo,hi,n,mask=0x3FF;
  U64 bits;
  CDC *pens[4],*dc,*screens[6];
  U8 *p,expected;
  Bool inside,odd;
  screens[0]=gr.dc2;
  screens[1]=gr.dc_cache;
  screens[2]=gr.dc;
  screens[3]=gr.dc1;
  screens[4]=gr.scrn_image;
  screens[5]=gr.zoomed_dc;
  for (i=0;i<6;i++) {
    dc=screens[i];
    if (!dc || dc->mem_task!=adam_task || dc->width!=GR_WIDTH || dc->height!=GR_HEIGHT ||
        !dc->body || !dc->r || dc->transform!=&DCTransform || dc->lighting!=&DCLighting)
      mask&=~256;
  }
  if (gr.dc->win_task!=sys_winmgr_task || fp_set_std_palette!=&PaletteSetStd ||
      gr.scrn_zoom_tables[0] || gr.scrn_zoom!=1 || gr.sprite_hash->mask!=511)
    mask&=~512;

  for (i=0;i<256;i++) {
    bits=0;
    for (j=0;j<8;j++)
      if (Bt(&i,j))
        bits.u8[j]=0xFF;
    if (gr.to_8_bits[i]!=bits || gr.to_8_colors[i]!=i*0x0101010101010101)
      mask&=~1;
  }
  for (n=1;n<=GR_SCRN_ZOOM_MAX;n++) {
    p=gr.scrn_zoom_tables[n];
    if (!p) { mask&=~2; break; }
    for (i=0;i<256;i++) {
      bits=0;
      for (j=7;j>=0;j--) {
        bits<<=n;
        if (Bt(&i,j)) bits|=(1<<n)-1;
      }
      for (j=0;j<n;j++)
        if (p[i+256*j]!=bits.u8[j])
          mask&=~2;
    }
  }
  for (i=0;i<GR_PEN_BRUSHES_NUM;i++) {
    pens[0]=gr.pen_brushes[i];
    pens[1]=gr.collision_pen_brushes[i];
    pens[2]=gr.even_pen_brushes[i];
    pens[3]=gr.odd_pen_brushes[i];
    for (j=0;j<4;j++) {
      dc=pens[j];
      if (!dc || !dc->body || !dc->r) {
        mask&=~0xFC;
        goto done;
      }
      if (dc->width!=i || dc->height!=i || dc->width_internal!=((i+7)&~7) ||
          dc->mem_task!=sys_winmgr_task || dc->win_task!=sys_winmgr_task ||
          dc->r[0]!=1<<32)
        mask&=~4;
      if (j==1) expected=COLOR_INVALID;
      else expected=COLOR_MONO;
      if (dc->color!=expected || dc->flags || dc->depth_buf)
        mask&=~8;
    }
    k=i+1;
    for (y=0;y<i;y++) {
      lo=hi=0;
      for (x=0;x<pens[0]->width_internal;x++) {
        inside=x<i && SqrI64(2*x+2-k)+SqrI64(2*y+2-k)<k*k;
        odd=(x^y)&1;
        d=y*pens[0]->width_internal+x;
        if (inside) {
          if (x-(i>>1)<lo) lo=x-(i>>1);
          if (x-(i>>1)>hi) hi=x-(i>>1);
          if (pens[0]->body[d]!=COLOR_MONO || pens[1]->body[d]!=COLOR_INVALID)
            mask&=~16;
          if (pens[2]->body[d]!=(!odd)*COLOR_MONO || pens[3]->body[d]!=odd*COLOR_MONO)
            mask&=~32;
        } else if (pens[0]->body[d] || pens[1]->body[d] ||
                   pens[2]->body[d] || pens[3]->body[d])
          mask&=~64;
      }
      if (gr.circle_lo[i][i-1-y]!=lo || gr.circle_hi[i][i-1-y]!=hi)
        mask&=~128;
    }
  }
done:
  "Graphics tables %X DONE\n",mask;
}

GrInitTablesProbe;
