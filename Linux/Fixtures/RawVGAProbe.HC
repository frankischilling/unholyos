// Exercises Terry A. Davis's Display.HC raw VGA output and KeyDev.HC routing.
Bool RawVGAGlyph(I64 cell,I64 ch)
{
  I64 i,j,row=cell/text.cols,col=cell%text.cols,in,out;
  U64 glyph=text.font[ch];
  U8 *image=text.raw_scrn_image+row*text.cols*8+col;
  for (i=0;i<8;i++) {
    in=glyph&255;
    out=0;
    for (j=0;j<8;j++) {
      out=(out<<1)|(in&1);
      in>>=1;
    }
    if (image[i*text.cols]!=out)
      return FALSE;
    glyph>>=8;
  }
  return TRUE;
}

Bool RawVGAText()
{
  U8 video[16],*saved_video=text.vga_text_alias;
  I64 col=text.raw_col,flags=text.raw_flags,cols=text.cols,rows=text.rows;
  I64 run_level=sys_run_level;
  Bool single=SingleUser(TRUE),okay;
  MemSet(video,0xAA,sizeof(video));
  text.vga_text_alias=video;
  text.cols=4;
  text.rows=2;
  text.raw_col=0;
  text.raw_flags=0;
  sys_run_level=run_level&~(1<<RLf_VGA);
  RawPutChar('A');
  okay=text.raw_col==1 && video[0]=='A' && video[1]==15;
  text.raw_col=5;
  RawPutChar('B');
  text.raw_col=8;
  text.raw_flags=RWF_SCROLL;
  RawPutChar('C');
  okay=okay && text.raw_col==5 && video[2]=='B' && video[3]==15 &&
      video[8]=='C' && video[9]==15 && !video[10] && !video[11];
  sys_run_level=run_level;
  text.vga_text_alias=saved_video;
  text.raw_col=col;
  text.raw_flags=flags;
  text.cols=cols;
  text.rows=rows;
  SingleUser(single);
  return okay;
}

U0 RawVGAProbe()
{
  I64 saved_col=text.raw_col,saved_flags=text.raw_flags;
  I64 cell=11*text.cols,screen=text.rows*text.cols,checks=0;
  U8 *backup,*value;
  CDoc *doc,*saved_doc=Fs->put_doc;
  Bool old_raw;

  if (!text.raw_scrn_image || text.cols!=80 || text.rows!=60 ||
      !(backup=MAlloc(screen*8))) {
    "Raw VGA checks 0\n";
    return;
  }
  MemCpy(backup,text.raw_scrn_image,screen*8);
  old_raw=Raw(TRUE);
  text.raw_flags=0;
  text.raw_col=cell;
  RawPutChar('A');
  if (text.raw_col==cell+1 && RawVGAGlyph(cell,'A'))
    checks|=1;
  PutS("BC");
  PutChars('D');
  if (text.raw_col==cell+4 && RawVGAGlyph(cell+1,'B') &&
      RawVGAGlyph(cell+2,'C') && RawVGAGlyph(cell+3,'D'))
    checks|=2;

  RawPutChar(0x24);
  RawPutChar('X');
  RawPutChar(0x24);
  RawPutChar(0x24);
  RawPutChar(0x24);
  if (text.raw_col==cell+5 && RawVGAGlyph(cell+4,0x24) && !text.raw_flags) {
    text.raw_flags=RWF_SHOW_DOLLAR;
    RawPutChar(0x24);
    if (text.raw_col==cell+6 && RawVGAGlyph(cell+5,0x24))
      checks|=4;
  }

  text.raw_col=cell+6;
  RawPutChar('\t');
  if (text.raw_col==cell+8 && RawVGAGlyph(cell+6,' ') &&
      RawVGAGlyph(cell+7,' ')) {
    RawPutChar('A');
    RawPutChar(CH_BACKSPACE);
    if (text.raw_col==cell+8 && RawVGAGlyph(cell+8,' ')) {
      RawPutChar('\n');
      if (text.raw_col==cell+text.cols &&
          RawVGAGlyph(cell+text.cols-1,' '))
        checks|=8;
    }
  }
  text.raw_col=screen;
  RawPutChar('B');
  if (text.raw_col==screen+1 && RawVGAGlyph(0,'B'))
    checks|=0x10;
  text.raw_flags|=RWF_SCROLL;
  text.raw_col=text.cols+3;
  RawPutChar('A');
  text.raw_col=screen;
  RawPutChar('C');
  if (text.raw_col==screen-text.cols+1 && RawVGAGlyph(3,'A') &&
      RawVGAGlyph(screen-text.cols,'C') &&
      RawVGAGlyph(screen-text.cols+1,' '))
    checks|=0x20;

  MemCpy(text.raw_scrn_image,backup,screen*8);
  Free(backup);
  text.raw_col=saved_col;
  text.raw_flags=saved_flags;
  Raw(FALSE);
  if (doc=DocNew) {
    doc->flags|=DOCF_NO_CURSOR;
    Fs->put_doc=doc;
    PutS("DolDoc output");
    Fs->put_doc=saved_doc;
    value=DocSave(doc);
    if (value && !StrCmp(value,"DolDoc output") && text.raw_col==saved_col)
      checks|=0x40;
    Free(value);
    DocDel(doc);
  }
  Raw(old_raw);
  if (RawVGAText)
    checks|=0x80;
  "Raw VGA checks %X\n",checks;
}

U0 RawVGAPicture()
{
  I64 col=text.raw_col,flags=text.raw_flags;
  Bool old_raw=Raw(TRUE),single=SingleUser(TRUE);
  text.raw_col=11*text.cols+7;
  text.raw_flags=RWF_SHOW_DOLLAR;
  PutS(" ABC ");
  Busy(3000000);
  text.raw_col=col;
  text.raw_flags=flags;
  Raw(old_raw);
  SingleUser(single);
}
