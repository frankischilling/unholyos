// DocRecalc.HC measures the nearest cell before DocFormBwd moves the cursor.
Bool DocFormCells()
{
  CDoc *doc=DocNew;
  CDocEntry *left,*right,*tail,*e;
  I64 x,col,d;
  Bool ok=TRUE;
  doc->flags|=DOCF_FORM;
  DocPrint(doc,"abc ");
  left=DocPrint(doc,"$$BT,\"ONE\"$$");
  DocPrint(doc," long label $$BT+SIF,\"SKIP\"$$ abc ");
  right=DocPrint(doc,"$$BT,\"TWO\"$$");
  DocPrint(doc,"        ");
  tail=DocPrint(doc,"$$LK,\"LAST\",A=\"MN:DocNew\"$$");
  DocPrint(doc," end");
  DocRecalc(doc);
  for (x=-2;x<52;x++) {
    doc->x=x;
    doc->y=0;
    DocRecalc(doc,RECALCt_FIND_CURSOR);
    if (x<28)
      e=left;
    else if (x<39)
      e=right;
    else
      e=tail;
    col=x-e->x;
    if (col<0 || col>=StrLen(e->tag))
      col=0;
    d=0;
    if (x<0)
      d=x;
    if (x>47)
      d=x-47;
    if (doc->cur_entry!=e || doc->cur_col!=col ||
        doc->x!=e->x+col || doc->y || doc->best_d!=d*d*FONT_WIDTH*FONT_WIDTH)
      ok=FALSE;
  }
  DocDel(doc);
  return ok;
}

U0 DocFormCursorProbe()
{
  I64 i,checks=0,old_form;
  CDoc *doc=DocNew;
  CDocEntry node[6],*head=doc;
  MemSet(node,0,sizeof(node));
  for (i=0;i<6;i++) {
    node[i].min_col=10+i;
    if (i)
      node[i].last=node+i-1;
    else
      node[i].last=head;
    if (i<5)
      node[i].next=node+i+1;
    else
      node[i].next=head;
  }
  doc->head.next=node;
  doc->head.last=node+5;
  doc->head.min_col=0;
  node[0].type=DOCT_INDENT;
  node[1].type=DOCT_CURSOR;
  node[1].de_flags=DOCEF_TAG;
  node[2].type=DOCT_DATA;
  node[2].de_flags=DOCEF_SKIP|DOCEF_FILTER_SKIP;
  node[3].type=DOCT_CHECK_BOX;
  node[3].de_flags=DOCEF_SKIP_IN_FORM;
  node[4].type=DOCT_TEXT;
  node[4].de_flags=DOCEF_LINK;
  node[5].type=DOCT_INDENT;
  doc->flags|=DOCF_FORM;

  doc->cur_entry=node;
  doc->cur_col=99;
  DocFormFwd(doc);
  if (doc->cur_entry==node+2 && doc->cur_col==12)
    checks|=1;
  doc->cur_entry=node+3;
  DocFormFwd(doc);
  if (doc->cur_entry==node+4 && doc->cur_col==14)
    checks|=2;
  doc->cur_entry=node+3;
  DocFormBwd(doc);
  if (doc->cur_entry==node+2 && doc->cur_col==12)
    checks|=4;
  doc->cur_entry=head;
  doc->cur_col=99;
  DocFormFwd(doc,TRUE);
  if (doc->cur_entry==head && !doc->cur_col)
    checks|=8;
  DocFormFwd(doc);
  if (doc->cur_entry==node+4 && doc->cur_col==14)
    checks|=16;
  doc->cur_entry=head;
  DocFormBwd(doc);
  if (doc->cur_entry==node+4 && doc->cur_col==14)
    checks|=32;
  doc->cur_entry=node;
  DocFormBwd(doc);
  if (doc->cur_entry==node+2 && doc->cur_col==12)
    checks|=64;

  node[5].type=DOCT_DATA;
  doc->cur_entry=head;
  doc->cur_col=99;
  DocFormFwd(doc);
  if (doc->cur_entry==node+5 && !doc->cur_col)
    checks|=128;
  node[5].type=DOCT_INDENT;
  old_form=doldoc.type_flags_form[0];
  doldoc.type_flags_form[0]=old_form|1<<DOCT_CURSOR;
  doc->cur_entry=node;
  DocFormFwd(doc);
  if (doc->cur_entry==node+1 && doc->cur_col==11)
    checks|=1024;
  doldoc.type_flags_form[0]=old_form;
  doc->flags&=~DOCF_FORM;
  doc->cur_entry=node;
  DocFormBwd(doc);
  if (doc->cur_entry==node+1 && doc->cur_col==11)
    checks|=256;
  doc->cur_entry=node+5;
  DocFormFwd(doc);
  if (doc->cur_entry==head && !doc->cur_col)
    checks|=512;

  doc->head.next=doc->head.last=doc->cur_entry=head;
  DocDel(doc);
  if (DocFormCells)
    checks|=2048;
  "Form cursor %X DONE\n",checks;
}

DocFormCursorProbe;
