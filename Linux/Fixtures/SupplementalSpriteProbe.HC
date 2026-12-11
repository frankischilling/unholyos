// Exercise the original Sup1Utils/CvtSprite300.HC conversion in place.
U0 SupplementalSpriteProbe()
{
  U8 *elems=CAlloc(256);
  CSprite *a=elems-offset(CSprite.start),*b,*c,*d;
  Bool okay;
  a->type=SPT_ELLIPSE;
  a->pwhu.x1=3;
  a->pwhu.y1=4;
  a->pwhu.width=7;
  a->pwhu.height=8;
  b=a(U8 *)+SpriteElemSize(a);
  b->type=SPT_POLYGON;
  b->pwhu.x1=10;
  b->pwhu.y1=11;
  b->pwhu.width=12;
  b->pwhu.height=13;
  b->pwhas.sides=5;
  c=b(U8 *)+SpriteElemSize(b);
  c->type=SPT_BITMAP;
  c->pwhu.x1=2;
  c->pwhu.y1=1;
  c->pwhu.width=8;
  c->pwhu.height=2;
  d=c(U8 *)+SpriteElemSize(c);
  d->type=SPT_END;
  okay=CvtSprite300Sprite(elems)==3 &&
      a->pwhu.x1==7 && a->pwhu.y1==8 &&
      a->pwhu.width==3 && a->pwhu.height==4 &&
      b->pwhu.x1==12 && b->pwhu.y1==13 &&
      b->pwhu.width==10 && b->pwhu.height==11 && b->pwhas.sides==5 &&
      c->pwhu.x1==8 && c->pwhu.y1==2 &&
      c->pwhu.width==2 && c->pwhu.height==1 && d->type==SPT_END;
  "        Sprite conversion %d DONE\n",okay;
  Free(elems);
}
SupplementalSpriteProbe;
