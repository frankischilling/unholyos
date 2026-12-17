// Exercise the editor entry points from Terry A. Davis's Adam/DolDoc.
I64 UndoApi()
{
  CDoc *doc=DocNew;
  CDocUndo *u;
  I64 mask=0,col;
  U8 *line;

  doc->flags=0;
  if (!DocCaptureUndo(doc,TRUE) && !doc->flags)
    mask|=1;
  doc->flags=DOCF_ALLOW_UNDO|DOCF_NO_CURSOR;
  DocPrint(doc,"abcd");
  DocTop(doc);
  DocRecalc(doc);
  EdCursorRight(doc);
  DocLock(doc);
  doc->flags&=~DOCF_UNDO_DIRTY;
  if (!DocCaptureUndo(doc) && DocCaptureUndo(doc,TRUE) && doc->undo_cnt==1)
    mask|=2;
  u=doc->undo_head.last;
  if (u->body && u->size>4 && u->doc_flags==doc->flags && doc->owning_task==Fs)
    mask|=4;
  DocPrint(doc,"z");
  doc->flags|=DOCF_UNDO_DIRTY;
  u->time_stamp=I64_MIN;
  if (DocCaptureUndo(doc) && doc->undo_cnt==2 && !(doc->flags&DOCF_UNDO_DIRTY))
    mask|=8;
  u=doc->undo_head.last;
  QueRem(u);
  DocUndoDel(NULL,u);
  DocUndoCntSet(doc);
  if (doc->undo_cnt==1 && doc->undo_head.next==doc->undo_head.last)
    mask|=16;
  doc->flags&=~DOCF_NO_CURSOR;
  DocUndoRestore(doc);
  if (!doc->undo_cnt && doc->flags&DOCF_NO_CURSOR && doc->owning_task==Fs)
    mask|=32;
  line=DocScanLine(doc,doc->head.next,&col);
  if (!StrCmp(line,"abcd") && col==1)
    mask|=64;
  Free(line);
  DocUnlock(doc);
  doc->undo_cnt=3;
  doc->flags|=DOCF_UNDO_DIRTY;
  DocUndoRestore(doc);
  if (!doc->undo_cnt && !(doc->flags&DOCF_UNDO_DIRTY) && !doc->owning_task)
    mask|=128;
  DocDel(doc);
  return mask;
}

Bool StatusIs(U8 *s,U8 *expected)
{
  Bool ok=!StrCmp(s,expected);
  Free(s);
  return ok;
}

I64 StatusApi()
{
  CDoc *doc=DocNew,*border=DocBorderNew(doc);
  CDocEntry e,*p;
  I64 mask=0,found=0;
  U8 bar[6],more[6];

  for (p=border->head.next;p!=border;p=p->next)
    if (p->de_flags&DOCEF_TAG_CB && p->user_data==doc) {
      if (p->tag_cb==&EdFilterCB) found|=1;
      if (p->tag_cb==&EdOverStrikeCB) found|=2;
      if (p->tag_cb==&EdDollarCB) found|=4;
      if (p->tag_cb==&EdMoreCB) found|=8;
      if (p->tag_cb==&EdDollarTypeCB) found|=16;
    }
  if (found==31)
    mask|=1;
  e.user_data=doc;
  doc->flags=0;
  MemSet(bar,0xC4,5);
  bar[5]=0;
  if (StatusIs(EdMoreCB(border,&e,Fs),bar) &&
      StatusIs(EdOverStrikeCB(border,&e,Fs),bar+4) &&
      StatusIs(EdAutoSaveCB(border,&e,Fs),bar+4) &&
      StatusIs(EdFilterCB(border,&e,Fs),bar+4) &&
      StatusIs(EdDollarCB(border,&e,Fs),bar+4))
    mask|=2;
  if (StatusIs(EdDollarTypeCB(border,&e,Fs),"EOF"))
    mask|=4;
  doc->flags|=DOCF_OVERSTRIKE|DOCF_AUTO_SAVE|DOCF_IN_DOLLAR|DOCF_MORE;
  doc->find_replace->filter_lines=3;
  if (StatusIs(EdOverStrikeCB(border,&e,Fs),"O"))
    mask|=8;
  if (StatusIs(EdAutoSaveCB(border,&e,Fs),"S"))
    mask|=16;
  if (StatusIs(EdFilterCB(border,&e,Fs),"F"))
    mask|=32;
  if (StatusIs(EdDollarCB(border,&e,Fs),"$$"))
    mask|=64;
  StrPrint(more,"More%c",0xC4);
  if (StatusIs(EdMoreCB(border,&e,Fs),more))
    mask|=128;
  doc->flags=0;
  DocDel(border);
  DocDel(doc);
  return mask;
}

"Undo API %X border %X DONE\n",UndoApi,StatusApi;
