// Exercise the source and destination walks in Terry A. Davis's GrScrn.HC.
#ifaot
import U0 GrUpdateTextBG();
import U0 GrUpdateTextFG();
import U0 GrZoomInScrn();
#endif

U64 LayoutHash(U64 *p,I64 bytes)
{
  U64 h=0xCBF29CE484222325;
  I64 i;
  for (i=0;i<bytes/8;i++)
    h=(h^p[i])*0x100000001B3;
  return h;
}

U0 GrLayoutText()
{
  CDC *dc=DCNew(648,480),*old=gr.dc2;
  U32 *cells=CAlloc(4816*4),*text_old=gr.text_base;
  I64 x=gr.pan_text_x,y=gr.pan_text_y,i,flags=GetRFlags;
  Bool col=gr.hide_col,row=gr.hide_row;
  U64 bg,fg,pan,hidden,font=text.font[1],live,mask=gr.to_8_bits[0],
      color=gr.to_8_colors[3];

  for (i=0;i<4816;i++)
    cells[i]=1|((i%251)<<8);
  CLI
  text.font[1]=0x8040201008040201;
  gr.dc2=dc;
  gr.text_base=cells;
  gr.hide_col=gr.hide_row=FALSE;
  gr.pan_text_x=gr.pan_text_y=0;
  MemSet(dc->body,0xA5,648*480);
  GrUpdateTextBG;
  bg=LayoutHash(dc->body,648*480);
  GrUpdateTextFG;
  fg=LayoutHash(dc->body,648*480);
  gr.pan_text_x=-3;
  gr.pan_text_y=-4;
  MemSet(dc->body,0xA5,648*480);
  GrUpdateTextBG;
  GrUpdateTextFG;
  pan=LayoutHash(dc->body,648*480);
  gr.pan_text_x=gr.pan_text_y=0;
  gr.hide_col=gr.hide_row=TRUE;
  MemSet(dc->body,0xA5,648*480);
  GrUpdateTextBG;
  GrUpdateTextFG;
  hidden=LayoutHash(dc->body,648*480);
  // A short glyph still visits all eight masks, including the zeros.
  text.font[1]=0x8001;
  gr.to_8_bits[0]=0x11005500AA007700;
  gr.to_8_colors[3]=0x123456789ABCDEF0;
  for (i=0;i<4816;i++) {
    cells[i]=0xB301;
    if (i&1) cells[i]|=ATTRF_UNDERLINE;
    if (i&2) cells[i]|=ATTRF_SEL;
    if (i&4) cells[i]|=ATTRF_INVERT;
  }
  gr.pan_text_x=2;
  gr.pan_text_y=1;
  MemSet(dc->body,0xA5,648*480);
  GrUpdateTextFG;
  live=LayoutHash(dc->body,648*480);
  gr.to_8_colors[3]=color;
  gr.to_8_bits[0]=mask;
  gr.dc2=old;
  gr.text_base=text_old;
  gr.pan_text_x=x;
  gr.pan_text_y=y;
  gr.hide_col=col;
  gr.hide_row=row;
  text.font[1]=font;
  SetRFlags(flags);
  DCDel(dc);
  Free(cells);
  "Layout text %X %X\n",bg,fg;
  "Layout pan %X %X\n",pan,hidden;
  "Layout live %X\n",live;
}

U0 GrLayoutZoom()
{
  CDC src,dst,*old=gr.dc1,*zoomed=gr.zoomed_dc;
  I64 z=gr.scrn_zoom,x=gr.sx,y=gr.sy,flags=GetRFlags,i,j;
  U8 *buf=MAlloc(2048),*map=gr.scrn_zoom_tables[2];
  U64 h[4];

  src.width_internal=dst.width_internal=dst.width=64;
  dst.height=7;
  CLI
  gr.dc1=&src;
  gr.zoomed_dc=&dst;
  gr.sx=gr.sy=0;
  gr.scrn_zoom=2;
  for (j=0;j<4;j++) {
    for (i=0;i<2048;i++)
      buf[i]=i*37+3+(i>>8);
    src.body=buf+512;
    dst.body=src.body+j-1;
    if (j==3) {
      // The first slice write changes the second lookup for index zero.
      src.body[0]=0;
      gr.scrn_zoom_tables[2]=buf;
      dst.body=buf+256;
    }
    GrZoomInScrn;
    h[j]=LayoutHash(buf,2048);
  }
  gr.scrn_zoom_tables[2]=map;
  gr.scrn_zoom=z;
  gr.sx=x;
  gr.sy=y;
  gr.dc1=old;
  gr.zoomed_dc=zoomed;
  SetRFlags(flags);
  Free(buf);
  "Layout zoom %X %X\n",h[0],h[1];
  "Layout map %X %X DONE\n",h[2],h[3];
}

GrLayoutText;
GrLayoutZoom;
