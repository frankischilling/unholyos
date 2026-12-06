Bool DocPageRelativeAnchor(U8 *command,I64 first_y,I64 first_line,
        I64 second_y,I64 second_line)
{
  CDoc *doc=DocNew;
  CDocEntry *anchor;
  Bool okay=FALSE;

  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"$$PL,8$$first\nsecond\n%s",command);
  anchor=doc->head.last;
  if (anchor!=doc && anchor->type_u8==DOCT_TEXT && anchor->tag &&
      !StrCmp(anchor->tag,"anchor")) {
    anchor->page_line_num=1;
    DocRecalc(doc);
    if (anchor->y==first_y && anchor->page_line_num==first_line) {
      DocRecalc(doc);
      okay=anchor->y==second_y && anchor->page_line_num==second_line;
    }
  }
  DocDel(doc);
  return okay;
}

U0 DocPageRelativeProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry,*anchor;
  I64 checks=0;

  if (DocPageRelativeAnchor("$$TX+PRY+TY,\"anchor\"$$",1,1,1,1))
    checks|=1;
  if (DocPageRelativeAnchor("$$TX+PRY+CY,\"anchor\"$$",5,5,1,1))
    checks|=2;
  if (DocPageRelativeAnchor("$$TX+PRY+BY,\"anchor\"$$",9,1,9,1))
    checks|=4;

  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"$$PL,8$$first\nsecond\n$$CM+PRY+BY,3,-2$$anchor");
  anchor=doc->head.last;
  entry=anchor->last;
  if (entry->type_u8==DOCT_CURSOR_MOVEMENT && anchor->type_u8==DOCT_TEXT) {
    entry->page_line_num=1;
    DocRecalc(doc);
    if (entry->y==9 && entry->page_line_num==1 &&
        anchor->x==3 && anchor->y==13 && anchor->page_line_num==5)
      checks|=8;
  }
  DocDel(doc);
  "Doc page relative %X DONE\n",checks;
}
DocPageRelativeProbe;
