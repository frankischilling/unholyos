U0 SpriteMainDirectProbe()
{
  CDoc *source=DocNew,*doc=DocNew;
  U8 *sprite,*data;
  CDocEntry *entry;
  I64 res,flags;
  DocPrint(source,"Color{RED};Pt{(4,6)};");
  sprite=Code2Sprite(source);
  entry=DocSprite(doc,sprite,"$$SP,\"<Direct>\",BI=%d$$");
  doc->cur_entry=entry;
  doc->cur_col=0;
  DocRecalc(doc);
  flags=entry->de_flags;
  res=SpriteMainEd(doc);
  data=entry->bin_data->data;
  "Sprite main direct %d %d\n",res,entry->bin_data->size==13 &&
        !MemCmp(data,sprite,11) && data[11]==SPT_TRANSFORM_ON &&
        data[12]==SPT_END && entry->de_flags==flags;
  Free(sprite);
  DocDel(source);
  DocDel(doc);
}
