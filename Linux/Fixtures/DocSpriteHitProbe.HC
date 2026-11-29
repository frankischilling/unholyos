// Exercise sprite cursor search from Terry A. Davis's Adam/DolDoc/DocRecalc.HC.
I64 DocSpriteHit(CDoc *doc,CDocEntry *entry,I64 x,I64 y)
{
  doc->x=x;
  doc->y=y;
  DocRecalc(doc,RECALCt_FIND_CURSOR);
  if (doc->cur_entry!=entry)
    return -1;
  return doc->best_d;
}

U0 DocSpriteHitProbe()
{
  U8 sprite[10];
  I32 xy[2];
  I64 near,far,hidden,skipped,after_tag,from_start,from_start_quirk;
  CDoc *doc=DocNew;
  CDocEntry *entry;
  xy[0]=25;
  xy[1]=8;
  sprite[0]=SPT_PT;
  MemCpy(sprite+1,xy,sizeof(xy));
  sprite[9]=SPT_END;
  entry=DocSprite(doc,sprite);
  DocPrint(doc,"\nX");
  near=DocSpriteHit(doc,entry,3,1);
  far=DocSpriteHit(doc,entry,4,1);
  entry->de_flags|=DOCEF_DONT_DRAW;
  hidden=DocSpriteHit(doc,entry,3,1);
  entry->de_flags|=DOCEF_NO_CLICK_ON;
  skipped=DocSpriteHit(doc,entry,3,1);
  DocDel(doc);

  doc=DocNew;
  entry=DocSprite(doc,sprite,"$$SP,\"TAG\",BI=%d$$");
  DocPrint(doc,"\nX");
  after_tag=DocSpriteHit(doc,entry,6,1);
  entry->de_flags|=DOCEF_FROM_START;
  from_start=DocSpriteHit(doc,entry,3,1);
  from_start_quirk=DocSpriteHit(doc,entry,7,1);
  DocDel(doc);
  "Sprite hit %d %d %d %d %d %d %d\n",
      near,far,hidden,skipped,after_tag,from_start,from_start_quirk;
}

DocSpriteHitProbe;
