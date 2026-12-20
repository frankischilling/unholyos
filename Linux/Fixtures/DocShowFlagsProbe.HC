// Exercise the Bool parameters in Terry A. Davis's DocRecalcLib.HC.
I64 doc_vals[10]={0,1,2,3,128,255,256,257,-1,-256};

U0 DocShowFlagsProbe()
{
  I64 i,n,cursor=0,highlight=0,scroll=0,old=0,implicit=0,selection=0,edit=0;
  CDoc *doc=DocNew,*saved=Fs->put_doc;
  CDocEntry *entry;
  I64 mask=DOCF_HIDE_CURSOR|DOCF_DONT_HIGHLIGHT_CURSOR|DOCF_NO_SCROLL_BARS;
  I64 flags=doc->flags&~mask;
  DocPrint(doc,"Select");
  entry=doc->head.next;
  I64 kind=entry->type;
  for (i=0;i<10;i++) {
    n=doc_vals[i];
    entry->type=kind;
    EdSelAll(doc,n);
    if (entry->type==(kind|DOCET_SEL))
      selection|=1<<i;
    entry->type=kind;
    doc->flags=flags|mask;
    if (!DocCursor(n,doc) && doc->flags==(flags|mask^DOCF_HIDE_CURSOR))
      cursor|=1<<i;
    doc->flags=flags|mask;
    if (!DocHighlightCursor(n,doc) && doc->flags==(flags|mask^DOCF_DONT_HIGHLIGHT_CURSOR))
      highlight|=1<<i;
    doc->flags=flags|mask;
    if (!DocScroll(n,doc) && doc->flags==(flags|mask^DOCF_NO_SCROLL_BARS))
      scroll|=1<<i;
    doc->flags=flags;
    if (DocScroll(n,doc) && DocCursor(n,doc) && DocHighlightCursor(n,doc) &&
        doc->flags==(flags|(mask*(!n.u8[0]))))
      old|=1<<i;
  }
  Fs->put_doc=doc;
  doc->flags=flags|mask;
  if (!DocCursor(2) && !DocHighlightCursor(128) && !DocScroll(255) &&
      doc->flags==flags)
    implicit|=1;
  Fs->put_doc=NULL;
  if (!DocCursor && !DocHighlightCursor && !DocScroll)
    implicit|=2;
  Fs->put_doc=saved;
  DocRst(doc,TRUE);
  DocPrint(doc,"red RED redder");
  DocTop(doc);
  DocRecalc(doc);
  doc->find_replace->scan_sel_text=128;
  if (!EdReplace(doc,"red","blue",2,128,255))
    edit|=1;
  EdSelAll(doc,2);
  I64 replaced=EdReplace(doc,"red","blue",2,128,255);
  I64 restored=doc->find_replace->scan_sel_text;
  if (restored==-128)
    edit|=2;
  DocRst(doc,TRUE);
  DocPrint(doc,"a[b::c]z");
  DocTop(doc);
  DocRecalc(doc);
  EdCursorRight(doc);
  if (!EdFindPaired(doc,'[',']',2,128) && EdCurU8(doc)==':')
    edit|=4;
  if (EdFindPaired(doc,'[',']',255,256) && EdCurU8(doc)==']' &&
      EdFindPaired(doc,']','[',256,0) && EdCurU8(doc)=='[')
    edit|=8;
  DocDel(doc);
  "Doc flags %X %X %X %X %X %X %X %d %d DONE\n",
        cursor,highlight,scroll,old,implicit,selection,edit,replaced,restored;
}
DocShowFlagsProbe;
