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
