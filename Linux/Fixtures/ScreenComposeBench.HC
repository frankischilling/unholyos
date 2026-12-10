U0 ScreenComposeBench()
{
  CDC *dc=DCNew(GR_WIDTH,GR_HEIGHT),*old_dc=gr.dc2;
  U32 *cells=CAlloc(TEXT_COLS*TEXT_ROWS*4),*old_cells=gr.text_base;
  I64 count=GR_WIDTH*GR_HEIGHT/8,x,y,i,j,mode,sample,times[6][5];
  U64 *src=dc->body,*cache=CAlloc(count*8);
  U8 *planes=CAlloc(count*4),*expected=CAlloc(count*4);
  I64 px=gr.pan_text_x,py=gr.pan_text_y,checks=0;
  Bool hx=gr.hide_col,hy=gr.hide_row,suspended,good;
  F64 start;
  U64 digest=14695981039346656037,old_mask,old_font,mask,color,word;
  U32 old_cell;

  WinMax;
  AutoComplete(0);
  suspended=Suspend(sys_winmgr_task);
  gr.dc2=dc; gr.text_base=cells;
  gr.pan_text_x=gr.pan_text_y=0;
  gr.hide_col=gr.hide_row=FALSE;
  for (y=0;y<TEXT_ROWS;y++)
    for (x=0;x<TEXT_COLS;x++) {
      i=y*TEXT_COLS+x;
      cells[i]=0x1F00;
      if (x>=60) cells[i]=0x7000;
      if (y%5 && x<50 && x%13)
        cells[i]|='A'+(x+y)%26;
      if (!(x%19)) cells[i]|=ATTRF_UNDERLINE;
    }
  GrUpdateTextBG;
  GrUpdateTextFG;
  // Save the stock color conversion, independently of the cache.
  for (i=0;i<count;i++)
    for (j=0;j<8;j++)
      for (x=0;x<4;x++)
        if (Bt(src+i,j*8+x)) Bts(planes+x*count+i,j);
  MemCpy(expected,planes,count*4);
  MemSet(planes,0,count*4);
  MemSet(cache,255,count*8);
  DCBlotColor4(planes,src,cache,count);
  if (!MemCmp(planes,expected,count*4) && !MemCmp(cache,src,count*8))
    checks|=1;
  for (i=0;i<count*4;i++) digest=(digest^planes[i])*1099511628211;

  // Odd lengths, dirty words in every position, and untouched clean bytes.
  for (i=0;i<17;i++) {
    src[i]=0x0804020108040201 ^ (i*0x0101010101010101);
    cache[i]=src[i];
    if (i%3) cache[i]=~src[i];
  }
  MemSet(planes,0xA5,68);
  DCBlotColor4(planes,src,cache,17);
  good=TRUE;
  for (i=0;i<17;i++)
    for (x=0;x<4;x++) {
      j=0;
      if (i%3) {
        for (y=0;y<8;y++) if (Bt(src+i,y*8+x)) j|=1<<y;
      } else j=0xA5;
      if (planes[x*17+i]!=j || cache[i]!=src[i]) good=FALSE;
    }
  if (good) checks|=2;

  // Every possible solid pixel byte, including bits outside the VGA palette.
  for (i=0;i<256;i++) {
    src[i]=i*0x0101010101010101;
    cache[i]=~src[i];
  }
  MemSet(planes,0xA5,1024);
  DCBlotColor4(planes,src,cache,256);
  good=TRUE;
  for (i=0;i<256;i++)
    for (x=0;x<4;x++)
      if (planes[x*256+i]!=255*Bt(&i,x) || cache[i]!=src[i]) good=FALSE;
  if (good) checks|=4;

  // A modified zero mask still paints the trailing empty glyph scanlines.
  old_mask=gr.to_8_bits[0]; old_font=text.font[1]; old_cell=cells[0];
  gr.to_8_bits[0]=0x00000000000000FF;
  text.font[1]=1; cells[0]=0x0F01;
  MemSet(src,0x11,count*8);
  GrUpdateTextFG;
  good=TRUE; color=gr.to_8_colors[15];
  for (y=0;y<8;y++) {
    mask=gr.to_8_bits[!y];
    word=0x1111111111111111&~mask|color&mask;
    if (src[y*GR_WIDTH/8]!=word) good=FALSE;
  }
  gr.to_8_bits[0]=old_mask; text.font[1]=old_font; cells[0]=old_cell;
  if (good) checks|=8;

  for (mode=0;mode<6;mode++) {
    GrUpdateTextBG;
    GrUpdateTextFG;
    DCBlotColor4(planes,src,cache,count);
    for (sample=0;sample<5;sample++) {
      start=tS;
      for (i=0;i<200;i++) {
        switch (mode) {
          case 0: GrUpdateTextBG; break;
          case 1: GrUpdateTextFG; break;
          case 2: DCBlotColor4(planes,src,cache,count); break;
          case 3:
            Btc(src+802,2);
            Btc(src+16005,23);
            DCBlotColor4(planes,src,cache,count);
            break;
          case 4:
            MemSet(cache,255,count*8);
            DCBlotColor4(planes,src,cache,count);
            break;
          case 5:
            GrUpdateTextBG;
            GrUpdateTextFG;
            DCBlotColor4(planes,src,cache,count);
            break;
        }
      }
      times[mode][sample]=ToI64((tS-start)*1000000);
    }
  }
  gr.dc2=old_dc; gr.text_base=old_cells;
  gr.pan_text_x=px; gr.pan_text_y=py;
  gr.hide_col=hx; gr.hide_row=hy;
  Suspend(sys_winmgr_task,suspended);
  DCDel(dc); Free(cells); Free(cache); Free(planes); Free(expected);
  "Screen compose %X %016X\n",checks,digest;
  for (mode=0;mode<6;mode++)
    for (sample=0;sample<5;sample++)
      "Compose time %d %d us\n",mode,times[mode][sample];
  "Compose done\n";
}

ScreenComposeBench;
