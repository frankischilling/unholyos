I64 bm_x,bm_y,bm_size;
U8 *bm_body=NULL;

U0 SpriteBitMapProbe(Bool replace=FALSE)
{
  CDoc *shape=DocNew,*doc=DocNew;
  CDocEntry *entry;
  U8 *body;

  if (replace)
    DocPrint(shape,"BitMap{(10,10):(3,2),\n24f_____\n1f3_____\n}; Pt{(14,13)};");
  else
    DocPrint(shape,"Color{RED}; Shift{(4,3)}; Pt{(10,12)};");
  body=Code2Sprite(shape);
  DocDel(shape);
  DocPrint(doc,"Sprite bitmap probe\n");
  doc->cur_entry=DocSprite(doc,body,"$$SP,\"<Bitmap>\",BI=%d$$");
  Free(body);
  doc->cur_col=0;
  DocRecalc(doc);
  entry=doc->cur_entry;
  bm_x=Fs->pix_left+Fs->scroll_x+
    (entry->x+entry->max_col-doc->line_start_col)*FONT_WIDTH;
  bm_y=Fs->pix_top+Fs->scroll_y+
    (entry->y-doc->top_line_num)*FONT_HEIGHT;
  DocEd(doc,DOF_DONT_HOME);
  DocUnlock(doc);
  Free(bm_body);
  bm_body=NULL;
  bm_size=0;
  for (entry=doc->head.next;entry!=doc;entry=entry->next)
    if (entry->type_u8==DOCT_SPRITE && entry->bin_data) {
      bm_size=entry->bin_data->size;
      bm_body=MAllocIdent(entry->bin_data->data);
    }
  DocDel(doc);
  "BMOUT %X %X %X\n",bm_body,&bm_size,bm_body;
}
