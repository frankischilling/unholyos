// Use the 96 definitions written by Terry A. Davis's Sup1Utils/CyrillicFont.HC.
CDC *cy_dc;
I64 cy_count,cy_restored;

U0 CyrillicRaster()
{
  U8 *data=FileRead("B:/CyrillicFont.DD");
  U64 *old,*font=CAlloc(256*FONT_HEIGHT);
  I64 i,flags;
  for (i=0;i<96;i++)
    font[data[i*23+21]]=Str2I64(data+i*23);
  Free(data);
  cy_dc=DCNew(192,96);
  DCFill(cy_dc,WHITE);
  cy_dc->color=BLUE;
  cy_count=0;
  flags=GetRFlags;
  CLI
  old=text.font;
  text.font=font;
  for (i=0;i<96;i++)
    cy_count+=GrPutChar(cy_dc,i%12*16+(i&7),i/12*12+2,0xA0+i);
  text.font=old;
  cy_restored=text.font==old;
  SetRFlags(flags);
  Free(font);
  "Cyrillic glyphs %d restored %d\n",cy_count,cy_restored;
  "CYRASTER %X %X %X\n",cy_dc->body,&cy_count,&cy_restored;
}

CyrillicRaster;
