// PlotCSV.HC
// Draws a line chart from a single CSV column.

Bool PlotCSVDigit(U8 ch)
{
  return '0'<=ch && ch<='9';
}

Bool PlotCSVReadNumber(U8 *start,F64 *value)
{
  U8 *p,*end,*sign,*out;
  I64 digits=0,exponent=0;

  p=start;
  if (*p=='-' || *p=='+')
    p++;
  while (PlotCSVDigit(*p)) {
    digits++;
    p++;
  }
  if (*p=='.') {
    p++;
    while (PlotCSVDigit(*p)) {
      digits++;
      p++;
    }
  }
  if (!digits || digits>18)
    return FALSE;
  if (*p=='e' || *p=='E') {
    p++;
    sign=p;
    if (*p=='+' || *p=='-')
      p++;
    if (!PlotCSVDigit(*p))
      return FALSE;
    while (PlotCSVDigit(*p)) {
      exponent=10*exponent+*p-'0';
      if (exponent>100)
        return FALSE;
      p++;
    }
    if (*sign=='+') {
      // Str2F64 accepts the exponent digits directly or with a minus sign.
      for (out=sign;out<p;out++)
        *out=out[1];
      p--;
    }
  }
  if (*p)
    return FALSE;
  *value=Str2F64(start+(*start=='+'),&end);
  return !*end;
}

Bool PlotCSVShow(F64 *samples,I64 count,F64 low,F64 high)
{
  I64 height=144;
  CDC *dc=DCNew(320,height);
  U8 *sprite;
  I64 i,x,y,old_x=0,old_y=0;
  CDocEntry *entry;

  if (!dc)
    return FALSE;
  DCFill(dc,WHITE);
  dc->color=DKGRAY;
  GrLine(dc,15,15,15,129);
  GrLine(dc,15,129,305,129);
  dc->color=BLUE;
  for (i=0;i<count;i++) {
    x=16;
    if (count>1)
      x+=288*i/(count-1);
    y=72;
    if (high>low)
      y=128-ToI64(112.0*((samples[i]-low)/(high-low)));
    if (i)
      GrLine(dc,old_x,old_y,x,y);
    GrPlot(dc,x,y);
    old_x=x;
    old_y=y;
  }
  sprite=DC2Sprite(dc);
  DCDel(dc);
  if (!sprite)
    return FALSE;
  "Plot of %d samples, low %g, high %g\n",count,low,high;
  entry=Sprite(sprite);
  Free(sprite);
  // A DolDoc sprite draws over the text grid from its anchor.
  "%h*c",(height+FONT_HEIGHT-1)/FONT_HEIGHT+1,'\n';
  return !!entry;
}

I64 PlotCSV(U8 *path)
{
  F64 samples[512],low,high,value;
  U8 *data,*row,*next,*end;
  I64 size,count=0,line=0;
  Bool valid=TRUE;

  data=FileRead(path,&size);
  if (!data) {
    "Unable to read CSV file\n";
    return 0;
  }
  if (size>65536 || StrLen(data)!=size) {
    "Use a text CSV file up to 64 KiB.\n";
    Free(data);
    return 0;
  }
  for (row=data;row;row=next) {
    line++;
    next=StrFirstOcc(row,"\n");
    if (next)
      *next++=0;
    while (*row==' ' || *row=='\t')
      row++;
    end=row+StrLen(row);
    while (end>row && (end[-1]==' ' || end[-1]=='\t' || end[-1]=='\r'))
      *--end=0;
    if (*row) {
      if (count==512) {
        "The plot accepts up to 512 samples.\n";
        valid=FALSE;
        break;
      }
      if (!PlotCSVReadNumber(row,&value)) {
        "Expected one decimal number on line %d\n",line;
        valid=FALSE;
        break;
      }
      if (!count)
        low=high=value;
      else {
        low=Min(low,value);
        high=Max(high,value);
      }
      samples[count++]=value;
    }
  }
  Free(data);
  if (!valid)
    return 0;
  if (!count) {
    "No samples found.\n";
    return 0;
  }
  if (!PlotCSVShow(samples,count,low,high)) {
    "Unable to display the plot.\n";
    return 0;
  }
  return count;
}
