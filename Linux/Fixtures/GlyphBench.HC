I64 (*glyph_draw)(CDC *dc,I64 x,I64 y,U8 ch);
CDC *glyph_dc[3];
I64 glyph_times[15],glyph_counts[4];

I64 GlyphDraw(CDC *dc,I64 mode,I64 *elapsed)
{
  I64 i,x,y,n=0;
  F64 start;
  DCFill(dc,BLUE);
  start=tS;
  for (i=0;i<32768;i++) {
    x=((i*37)%15)*8;
    y=(i*23)%109;
    if (mode==1) x+=(i&7);
    if (mode==2) {x-=4;y-=4;}
    dc->color=(i>>2)&15;
    if (i&1) dc->color|=ROP_XOR;
    else if (i&2) dc->color|=ROP_MONO;
    n+=(*glyph_draw)(dc,x,y,i(U8));
  }
  *elapsed=ToI64((tS-start)*1000000);
  return n;
}

Bool GlyphChecks()
{
  CDC *dc=DCNew(24,12);
  U64 *font=text.font,old_font=font['A'];
  U64 old_mask=gr.to_8_bits[0xA5],old_keep=gr.to_8_bits[0],
      old_ink=gr.to_8_colors[0xA1],old_zero=gr.to_8_colors[0];
  U64 mask=0x80F00F55AA0100FF,keep=0x0100000000800000,
      ink=0x1020304050607080,background=0x5353535353535353,want;
  I64 flags=GetRFlags,x,y,mode;
  Bool good=TRUE;
  CLI
  font['A']=0xA5A5A5A5A5A5A5A5;
  gr.to_8_bits[0xA5]=mask;
  gr.to_8_bits[0]=keep;
  gr.to_8_colors[0xA1]=ink;
  gr.to_8_colors[0]=ink;
  for (mode=0;mode<4;mode++) {
    MemSet(dc->body,0x53,24*12);
    dc->color=0xA1;
    if (mode==1) dc->color|=ROP_MONO;
    if (mode==2) dc->color=ROP_XOR;
    if (mode==3) {
      gr.to_8_colors[0xA1]=0;
      dc->color=ROP_XOR|0xA1;
    }
    // An aligned glyph clipped at the top still has seven visible rows.
    good=good && (*glyph_draw)(dc,8,-1,'A')==1;
    for (y=0;y<12;y++)
      for (x=0;x<3;x++) {
        want=background;
        if (x==1 && y<7) {
          if (mode<2) want=background^((background^ink)&mask&~keep);
          if (mode==2) want=background^(mask&~keep);
        }
        if (dc->body(U64 *)[y*3+x]!=want) good=FALSE;
      }
  }
  font['A']=old_font;
  gr.to_8_bits[0xA5]=old_mask;
  gr.to_8_bits[0]=old_keep;
  gr.to_8_colors[0xA1]=old_ink;
  gr.to_8_colors[0]=old_zero;
  SetRFlags(flags);
  DCDel(dc);
  return good;
}

U0 GlyphRun()
{
  CHash *entry=HashFind("GrPutChar",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  CDC *scratch=DCNew(125,117);
  I64 mode,sample,unused,n,bytes=scratch->width_internal*scratch->height;
  Bool good=TRUE;
  glyph_draw=&GrPutChar;
  if (entry) glyph_draw=HashVal(entry);
  good=GlyphChecks;
  for (mode=0;mode<3;mode++) {
    glyph_dc[mode]=DCNew(125,117);
    glyph_counts[mode]=GlyphDraw(glyph_dc[mode],mode,&unused);
  }
  for (sample=0;sample<5;sample++)
    for (mode=0;mode<3;mode++) {
      n=GlyphDraw(scratch,mode,&glyph_times[mode*5+sample]);
      good=good && n==glyph_counts[mode] &&
        !MemCmp(scratch->body,glyph_dc[mode]->body,bytes);
    }
  glyph_counts[3]=good;
  DCDel(scratch);
  "GLYPHNATIVE %d\n",entry!=NULL;
  "GLYPHRESULT %X %X %X\n",glyph_dc,glyph_times,glyph_counts;
}
GlyphRun;
