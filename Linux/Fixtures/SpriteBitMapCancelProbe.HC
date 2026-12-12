// Cancel a trimmed image in Terry A. Davis's Adam/Gr/SpriteBitMap.HC.
U0 SpriteBitMapCancelProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry=DocPrint(doc,"Edit");
  CDC *dc=DCAlias,*img=DCNew(9,7);
  I64 x1=10,y1=20,x2=19,y2=27,flags=entry->de_flags,res;
  DCFill(img,WHITE);
  img->color=RED;
  GrPlot(img,3,4);
  res=SpriteBitMapEd(doc,entry,dc,&x1,&y1,&x2,&y2,&img,WHITE);
  "Trim cancel %d %d %d %d %d\n",res,x1,y1,x2,y2;
  "Trim image %d %d %d %d\n",img->width,img->height,
        GrPeek(img,0,0),flags==entry->de_flags;
  DCDel(img);
  DCDel(dc);
  DocDel(doc);
}
