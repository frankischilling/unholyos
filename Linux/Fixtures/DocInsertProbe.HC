// Insertion boundaries in Terry A. Davis's DocFile.HC.
U0 DocInsertProbe()
{
  CDoc *doc=DocNew,*src=DocNew,*saved=Fs->put_doc;
  CDocEntry *e,*soft;
  I64 checks=0,size;
  U8 *st;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"abcd");
  e=doc->head.next;
  DocPrint(src,"1");
  soft=DocEntryNewBase(src,DOCT_SOFT_NEW_LINE);
  QueIns(soft,src->head.last);
  DocPrint(src,"2");
  e->min_col=2;
  doc->cur_entry=e;
  doc->cur_col=2;
  Fs->put_doc=doc;
  DocInsDoc(,src);
  Fs->put_doc=saved;
  st=DocSave(doc,&size);
  if (size==6 && !StrCmp(st,"12abcd"))
    checks|=1;
  Free(st);
  DocRst(doc,TRUE);
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"abcd");
  e=doc->head.next;
  doc->cur_entry=e;
  doc->cur_col=2;
  DocInsDoc(doc,src);
  st=DocSave(doc,&size);
  if (size==6 && !StrCmp(st,"ab12cd"))
    checks|=2;
  Free(st);
  DocRst(doc,TRUE);
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"abcd\nef");
  e=doc->head.next;
  doc->cur_entry=e;
  doc->cur_col=4;
  DocInsDoc(doc,src);
  if (doc->cur_entry->type_u8==DOCT_NEW_LINE && doc->cur_col==4)
    checks|=4;
  st=DocSave(doc,&size);
  if (size==9 && !StrCmp(st,"abcd12\nef"))
    checks|=8;
  Free(st);
  DocDel(src);
  DocDel(doc);
  "Doc insert %X DONE\n",checks;
}
DocInsertProbe;
