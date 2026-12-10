// Compare TextBase composition with the scalar operations in GrScrn.HC.
U8 GrComposeAttr(U32 ch,Bool blink)
{
  I64 a=(ch>>8)&255;
  if (ch&ATTRF_SEL) a^=0xFF;
  if (ch&ATTRF_INVERT) a=((a<<4)&255)|(a>>4);
  if (blink && (ch&ATTRF_BLINK)) a=((a<<4)&255)|(a>>4);
  return a;
}

I64 GrComposeCompare(U8 *expected,I64 px,I64 py,Bool hide_x,Bool hide_y)
{
  I64 x,y,i,cols=TEXT_COLS,rows=TEXT_ROWS,sx=0,sy=0,dx=0,dy=0,
      stride=gr.dc2->width_internal,offset,ox,oy,flags=GetRFlags,res=0;
  U32 ch;
  U64 glyph,mask,color;
  U8 *base=gr.dc2->body,*dst;
  Bool blink;
  CLI
  gr.pan_text_x=px; gr.pan_text_y=py;
  gr.hide_col=hide_x; gr.hide_row=hide_y;
  if (px || hide_x) cols--;
  if (py || hide_y) rows--;
  if (px<0) { sx=1; dx=FONT_WIDTH; }
  if (py<0) { sy=1; dy=FONT_HEIGHT; }
  blink=Blink;
  MemSet(expected,0,GR_WIDTH*GR_HEIGHT);
  MemSet(base,0xA5,GR_WIDTH*GR_HEIGHT);
  for (y=0;y<rows;y++)
    for (x=0;x<cols;x++) {
      ch=gr.text_base[(y+sy)*TEXT_COLS+x+sx];
      color=gr.to_8_colors[GrComposeAttr(ch,blink)>>4];
      dst=expected+(y*FONT_HEIGHT+dy+py)*stride+x*FONT_WIDTH+dx+px;
      for (i=0;i<FONT_HEIGHT;i++)
        dst[i*stride](U64)=color;
    }
  GrUpdateTextBG;
  if (!MemCmp(expected,base,GR_WIDTH*GR_HEIGHT)) res|=1;

  blink=Blink;
  for (y=0;y<rows;y++)
    for (x=0;x<cols;x++) {
      ch=gr.text_base[(y+sy)*TEXT_COLS+x+sx];
      glyph=text.font[ch&255];
      if (ch&ATTRF_UNDERLINE) glyph|=0xFF00000000000000;
      if (!glyph) goto next_cell;
      dst=expected+(y*FONT_HEIGHT+dy)*stride+x*FONT_WIDTH+dx;
      offset=((ch>>16)&0x3FF)+px+32*py;
      if (offset) {
        ox=offset&31;
        if (ox&16) ox|=~31;
        oy=offset>>5;
        if (oy&16) oy|=~31;
        dst+=oy*stride+ox;
        if (dst<expected || dst>=expected+GR_WIDTH*GR_HEIGHT-7*stride-8)
          goto next_cell;
      }
      color=gr.to_8_colors[GrComposeAttr(ch,blink)&15];
      for (i=0;i<FONT_HEIGHT;i++) {
        mask=gr.to_8_bits[glyph&255];
        dst[0](U64)=(dst[0](U64)&~mask)|(color&mask);
        dst+=stride;
        glyph>>=8;
      }
next_cell:
      ;
    }
  GrUpdateTextFG;
  if (!MemCmp(expected,base,GR_WIDTH*GR_HEIGHT)) res|=2;
  SetRFlags(flags);
  return res;
}

U0 GrTextCompositionProbe()
{
  CDC *dc=DCNew(GR_WIDTH,GR_HEIGHT),*old_dc=gr.dc2;
  U32 *cells=CAlloc(TEXT_COLS*TEXT_ROWS*4),*old_cells=gr.text_base;
  U8 *expected=MAlloc(GR_WIDTH*GR_HEIGHT);
  I64 px=gr.pan_text_x,py=gr.pan_text_y,flags=GetRFlags,x,y,res=0,want;
  Bool hide_x=gr.hide_col,hide_y=gr.hide_row;
  U64 font0=text.font[0],font1=text.font[1],palette=gr.to_8_colors[3];
  CLI
  gr.dc2=dc; gr.text_base=cells;
  text.font[0]=0; text.font[1]=0xFF80402010080401;
  gr.to_8_colors[3]=0x0303050303030303;
  for (y=0;y<TEXT_ROWS;y++)
    for (x=0;x<TEXT_COLS;x++) {
      cells[y*TEXT_COLS+x]=((x+3*y)&15)<<12|((x+y)&15)<<8;
      if ((x+y)&1) cells[y*TEXT_COLS+x]|=ATTRF_SEL;
      if (x&2) cells[y*TEXT_COLS+x]|=ATTRF_INVERT;
      if (y&4) cells[y*TEXT_COLS+x]|=ATTRF_BLINK;
      if (!(x%7) && !(y%3))
        cells[y*TEXT_COLS+x]|=1|ATTRF_UNDERLINE|((x&7)<<16)|((y&7)<<21);
    }
  if (GrComposeCompare(expected,0,0,FALSE,FALSE)==3) res|=1;
  if (GrComposeCompare(expected,3,5,FALSE,FALSE)==3) res|=2;
  if (GrComposeCompare(expected,-7,-4,FALSE,FALSE)==3) res|=4;
  if (GrComposeCompare(expected,0,0,TRUE,TRUE)==3) res|=8;

  TextRect(0,TEXT_COLS-1,2,5,0x11223344);
  TextRect(1,TEXT_COLS-2,3,4,0x55667788);
  for (y=2;y<=5;y++)
    for (x=0;x<TEXT_COLS;x++) {
      want=0x11223344;
      if ((y==3 || y==4) && x>0 && x<TEXT_COLS-1) want=0x55667788;
      if (cells[y*TEXT_COLS+x]!=want) goto done;
    }
  res|=16;
done:
  gr.dc2=old_dc; gr.text_base=old_cells;
  gr.pan_text_x=px; gr.pan_text_y=py;
  gr.hide_col=hide_x; gr.hide_row=hide_y;
  text.font[0]=font0; text.font[1]=font1;
  gr.to_8_colors[3]=palette;
  SetRFlags(flags);
  Free(expected); Free(cells); DCDel(dc);
  "Gr text composition %X DONE\n",res;
}

CTask *gr_tile_target=NULL;
I64 gr_tile_mode=0,gr_tile_seen=0;

U0 GrTileHook(CTask *task)
{
  if (task==gr_tile_target) {
    if (gr_tile_mode==1) {
      if (task->win_right==TEXT_COLS) gr_tile_seen|=1;
      if (task->win_right==TEXT_COLS-2 && gr_tile_seen&1) gr_tile_seen|=2;
    } else {
      if (task->win_bottom==4*((TEXT_ROWS-1)/4)+1) gr_tile_seen|=4;
      if (task->win_bottom==TEXT_ROWS-2 && gr_tile_seen&4) gr_tile_seen|=8;
    }
  }
}

U0 GrTileWait(I64)
{
  while (TRUE) Sleep(100);
}

U0 GrTileProbe()
{
  CTask *kids[4],*tasks[64],*p;
  I64 inhib[64],i,j,n=0,flags,res=0;
  U0 (*old_hook)(CTask *task);
  Bool own;
  for (i=0;i<4;i++) kids[i]=Spawn(&GrTileWait,0,"Tile probe",0);
  flags=GetRFlags;
  CLI
  p=sys_winmgr_task;
  do {
    tasks[n]=p; inhib[n++]=p->win_inhibit;
    own=FALSE;
    for (j=0;j<4;j++) if (p==kids[j]) own=TRUE;
    if (own) {
      p->win_inhibit&=~WIF_SELF_FOCUS;
      gr_tile_target=p;
    } else
      p->win_inhibit|=WIF_SELF_FOCUS;
    p=p->last_task;
  } while (p!=sys_winmgr_task && n<64);
  if (p==sys_winmgr_task && gr_tile_target && kids[0] && kids[1] && kids[2] && kids[3]) {
    Bts(&gr_tile_target->display_flags,DISPLAYf_NO_BORDER);
    WinHorz(2,10,gr_tile_target);
    WinVert(2,10,gr_tile_target);
    old_hook=fp_update_ctrls;
    fp_update_ctrls=&GrTileHook;
    gr_tile_mode=1;
    WinTileVert;
    gr_tile_mode=2;
    WinTileHorz;
    fp_update_ctrls=old_hook;
    res=gr_tile_seen;
  }
  for (i=0;i<n;i++) tasks[i]->win_inhibit=inhib[i];
  SetRFlags(flags);
  for (i=0;i<4;i++) if (TaskValidate(kids[i])) Kill(kids[i]);
  gr_tile_target=NULL;
  "Gr tile callbacks %X DONE\n",res;
}

GrTextCompositionProbe;
GrTileProbe;
