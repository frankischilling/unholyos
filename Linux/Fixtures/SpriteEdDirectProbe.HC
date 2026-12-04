U0 SpriteEdDirectProbe()
{
  CDoc *source=DocNew,*doc=DocNew;
  U8 *sprite;
  CSprite *head;
  CDocEntry *entry;
  I64 cur=0,res,flags;
  DocPrint(source,"Color{RED};Pt{(4,6)};");
  sprite=Code2Sprite(source);
  head=Sprite2SpriteQue(sprite);
  entry=DocSprite(doc,sprite,"$$SP,\"<Direct>\",BI=%d$$");
  flags=entry->de_flags;
  DocLock(doc);
  res=SpriteEd(doc,entry,0,0,&head,&cur);
  "Sprite edit direct %d %d %d\n",res,SpriteQueSelCnt(head),
        flags==entry->de_flags;
  QueDel(head);
  Free(head);
  Free(sprite);
  DocDel(source);
  DocDel(doc);
}
