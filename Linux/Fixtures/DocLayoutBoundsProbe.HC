Bool DocLayoutBounds(CDoc *doc,I64 min_x,I64 min_y,I64 max_x,I64 max_y)
{
  DocRecalc(doc);
  return doc->min_x==min_x && doc->min_y==min_y &&
      doc->max_x==max_x && doc->max_y==max_y;
}

U0 DocLayoutBoundsProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry;
  I64 checks=0,w=doc->win_task->win_width,h=doc->win_task->win_height;
  doc->flags|=DOCF_NO_CURSOR;
  if (DocLayoutBounds(doc,0,0,0,0))
    checks|=1;

  DocPrint(doc,"value");
  entry=doc->head.next;
  entry->de_flags|=DOCEF_RIGHT_X|DOCEF_BOTTOM_Y;
  if (DocLayoutBounds(doc,w-5,h-1,w,h-1))
    checks|=2;

  entry->de_flags&=~(DOCEF_RIGHT_X|DOCEF_BOTTOM_Y);
  entry->de_flags|=DOCEF_LEFT_X|DOCEF_TOP_Y;
  doc->line_start_col=-7;
  doc->top_line_num=-3;
  if (DocLayoutBounds(doc,-7,-3,-2,-3))
    checks|=4;

  entry->de_flags|=DOCEF_FILTER_SKIP;
  if (DocLayoutBounds(doc,0,0,0,0))
    checks|=8;
  DocDel(doc);
  "Layout Bounds %X DONE\n",checks;
}
DocLayoutBoundsProbe;
