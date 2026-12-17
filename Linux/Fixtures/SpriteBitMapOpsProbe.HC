Bool SpriteBitMapOpsPixels(CDC *img,I64 border)
{
  I64 x,y,expected;
  for (y=0;y<3;y++)
    for (x=0;x<3;x++) {
      expected=border;
      if (x==1 && y==1)
        expected=RED;
      if (GrPeek(img,x,y)!=expected)
        return FALSE;
    }
  return TRUE;
}

U0 SpriteBitMapOpsProbe()
{
  CDC *img=DCNew(9,7);
  I64 x1=0,y1=0,x2=9,y2=7,result=0;
  DCFill(img,WHITE);
  img->color=RED;
  GrPlot(img,3,4);
  GrBitMapEdAddOutline(img,1,BLUE,WHITE);
  GrBitMapEdTrimToExtents(&img,&x1,&y1,&x2,&y2,WHITE);
  if (x1==2 && y1==3 && x2==5 && y2==6 &&
      img->width==3 && img->height==3 && img->width_internal==8) {
    result=1;
    if (SpriteBitMapOpsPixels(img,BLUE))
      result|=2;
    GrBitMapEdEtch(img,1,WHITE);
    if (SpriteBitMapOpsPixels(img,WHITE))
      result|=4;
  }
  DCDel(img);
  "Bitmap operations %d\n",result;
}

// GrBitMapEdTrimToExtents in Terry A. Davis's Adam/Gr/SpriteBitMap.HC
// keeps the last pixel when all rows are empty. Width excludes padding.
U0 SpriteTrimRows()
{
  CDC *img;
  I64 w,x,i,c,x1,y1,x2,y2,points=0,empty=0,corners=0;
  for (w=1;w<=35;w++) {
    for (x=0;x<w;x++) {
      img=DCNew(w,5);
      DCFill(img,WHITE);
      MemSet(img->body+w,RED,img->width_internal-w);
      MemSet(img->body+img->width_internal,TRANSPARENT,w);
      for (i=0;i<w;i+=2) {
        img->body[i]=TRANSPARENT;
        img->body[2*img->width_internal+i]=TRANSPARENT;
      }
      if (x&1) c=BLUE;
      else c=WHITE^0x80;
      img->body[2*img->width_internal+x]=c;
      x1=-11;y1=8;x2=w-11;y2=13;
      GrBitMapEdTrimToExtents(&img,&x1,&y1,&x2,&y2,WHITE);
      if (x1==x-11 && y1==10 && x2==x-10 && y2==11 &&
          img->width==1 && img->height==1 && GrPeek(img,0,0)==c)
        points++;
      DCDel(img);
    }
    img=DCNew(w,5);
    DCFill(img,WHITE);
    MemSet(img->body+4*img->width_internal,TRANSPARENT,w);
    x1=y1=0;x2=w;y2=5;
    GrBitMapEdTrimToExtents(&img,&x1,&y1,&x2,&y2,WHITE);
    if (x1==w-1 && y1==4 && x2==w && y2==5 &&
        img->width==1 && img->height==1) empty++;
    DCDel(img);
    img=DCNew(w,5);
    DCFill(img,BLUE);
    img->body[w-1]=WHITE;
    img->body[4*img->width_internal]=RED;
    x1=y1=0;x2=w;y2=5;
    GrBitMapEdTrimToExtents(&img,&x1,&y1,&x2,&y2,BLUE);
    if (!x1 && !y1 && x2==w && y2==5 &&
        GrPeek(img,w-1,0)==WHITE && GrPeek(img,0,4)==RED) corners++;
    DCDel(img);
  }
  "Trim rows %d %d %d\n",points,empty,corners;
}

U0 SpriteCropRows()
{
  CDC *src=DCNew(48,8),*dst;
  I64 x,y,w,i,j,n=0;
  for (i=0;i<48*8;i++)
    src->body[i]=(i*37+11)&255;
  for (x=0;x<8;x++)
    for (w=1;w<=48-x;w++) {
      dst=DCExt(src,x+w-1,6,x,1);
      if (dst->width!=w || dst->height!=6 || dst->color || dst->thick!=1)
        goto bad;
      for (y=0;y<6;y++) {
        i=y*dst->width_internal;
        if (MemCmp(dst->body+i,src->body+(y+1)*48+x,w)) goto bad;
        for (j=w;j<dst->width_internal;j++)
          if (dst->body[i+j]!=TRANSPARENT) goto bad;
      }
      n++;
bad:
      DCDel(dst);
    }
  DCDel(src);
  "Crop rows %d DONE\n",n;
}

U0 SpriteBitMapDirectProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry=DocPrint(doc,"Bitmap direct probe");
  CDC *dc=DCAlias,*img=DCNew(9,7);
  I64 x1=16,y1=16,x2=25,y2=23;
  I64 flags=entry->de_flags,res;
  DCFill(img,WHITE);
  img->color=RED;
  GrPlot(img,3,4);
  res=SpriteBitMapEd(doc,entry,dc,&x1,&y1,&x2,&y2,&img,WHITE);
  "Bitmap direct %d\n",res==1 && entry->de_flags==flags &&
      x1==19 && y1==20 && x2==20 && y2==21 &&
      img->width==1 && img->height==1 && GrPeek(img,0,0)==RED;
  DCDel(img);
  DCDel(dc);
  DocDel(doc);
}
