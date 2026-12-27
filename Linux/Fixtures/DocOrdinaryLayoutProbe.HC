Bool DocOrdinarySame(CDoc *a,CDoc *b)
{
  CDocEntry *ea=a->head.next,*eb=b->head.next;
  if (a->x!=b->x || a->y!=b->y || a->line!=b->line || a->col!=b->col ||
      a->min_x!=b->min_x || a->min_y!=b->min_y ||
      a->max_x!=b->max_x || a->max_y!=b->max_y ||
      a->page_line_num!=b->page_line_num)
    return FALSE;
  while (ea!=a && eb!=b) {
    if ((ea==a->cur_entry)!=(eb==b->cur_entry) ||
        ea->type!=eb->type || ea->de_flags!=eb->de_flags ||
        ea->x!=eb->x || ea->y!=eb->y || ea->page_line_num!=eb->page_line_num ||
        ea->min_col!=eb->min_col || ea->max_col!=eb->max_col ||
        MemCmp(&ea->settings,&eb->settings,sizeof(CDocSettings)))
      return FALSE;
    if (ToBool(ea->tag)!=ToBool(eb->tag) || (ea->tag && StrCmp(ea->tag,eb->tag)))
      return FALSE;
    ea=ea->next;
    eb=eb->next;
  }
  return ea==a && eb==b;
}

U8 *DocOrdinaryTag(CDoc *,CDocEntry *entry,CTask *task)
{
  entry->settings.shifted_x=3;
  return StrNew("dynamic tag",task);
}

CDoc *DocOrdinaryNew(I64 controls)
{
  CDoc *doc=DocNew;
  CDocEntry *entry;
  I64 i;

  doc->flags|=DOCF_NO_CURSOR;
  doc->settings_head.page_len=6;
  doc->settings_head.header=1;
  doc->settings_head.footer=1;
  doc->settings_head.left_margin=2;
  doc->settings_head.indent=1;
  doc->settings_head.cur_text_attr=0x19;
  if (controls==2) {
    DocPrint(doc,"First\n$$WW,1$$$$FG,5$$$$TX+CX,\"heading\"$$\n");
    for (i=0;i<10;i++) {
      DocPrint(doc,"T:/Home>$$PT$$Dir;\t%02d\n",i);
      DocPrint(doc,"$$FD,3$$$$BD,4$$files: $$LK,\"Kernel\",A=\"MN:KMain\"$$");
      DocPrint(doc,"\t$$BG,6$$bytes$$FG,7$$\n$$FG$$$$BG$$done\n");
    }
    DocPrint(doc,"$$WW,0$$$$UL,1$$end$$UL,0$$.\n");
  } else if (controls) {
    DocPrint(doc,"Heading\n$$FG,3$$Color\n");
    entry=DocPrint(doc,"$$TX+TC,\"seed\"$$");
    entry->tag_cb=&DocOrdinaryTag;
    DocPrint(doc,"\n\n$$WW,1$$One two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen.\n");
    DocPrint(doc,"$$WW,0$$After wrap\tend\n");
  } else {
    for (i=0;i<12;i++)
      DocPrint(doc,"line %02d\n\n",i);
  }
  return doc;
}

U0 DocOrdinaryLayoutProbe()
{
  CDoc *a,*b;
  I64 checks=0,i;

  for (i=0;i<3;i++) {
    a=DocOrdinaryNew(i);
    b=DocOrdinaryNew(i);
    DocRecalc(a);
    DocRecalc(b,RECALCF_TO_HTML);
    if (DocOrdinarySame(a,b))
      checks|=1<<i;

    a->head.next->tag[1]=0;
    b->head.next->tag[1]=0;
    a->cur_entry=a->head.next->next;
    b->cur_entry=b->head.next->next;
    DocRecalc(a);
    DocRecalc(b,RECALCF_TO_HTML);
    if (DocOrdinarySame(a,b))
      checks|=8<<i;
    DocDel(b);
    DocDel(a);
  }
  "Doc ordinary layout %X DONE\n",checks;
}
DocOrdinaryLayoutProbe;
