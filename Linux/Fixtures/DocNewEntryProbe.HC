// Entry allocation, insertion and soft wraps in Terry A. Davis's DocNew.HC.
U0 DocNewEntryProbe()
{
  CDoc *doc=DocNew,*saved=Fs->put_doc;
  CDocEntry *e,*copy,*s,*line,*tail;
  CDocBin *b;
  I64 checks=0,sz=DocSize(doc),flags=doldoc.dft_de_flags[DOCT_MARKER];

  if (DocLock(doc) && !DocLock(doc) && doc->owning_task==Fs &&
        DocUnlock(doc) && !DocUnlock(doc))
    checks|=1;
  e=DocEntryNewBase(doc,DOCT_TEXT|0xFA00,,17,-4,93);
  if (e->type==(DOCT_TEXT|0xFA00) && e->x==17 && e->y==-4 &&
        e->page_line_num==93 && e->de_flags==DOCEF_TAG && !e->tag)
    checks|=2;
  if (IsEditableText(e))
    checks|=4;
  e->settings.indent=7;
  e->de_flags|=DOCEF_HIGHLIGHT;
  copy=DocEntryNewTag(doc,e,"abcd");
  if (copy->type==e->type && copy->x==17 && copy->y==-4 &&
        copy->page_line_num==93 && copy->settings.indent==7 &&
        copy->de_flags==e->de_flags && copy->max_col==4 &&
        !StrCmp(copy->tag,"abcd"))
    checks|=8;
  Free(e);
  DocInsEntry(doc,copy);
  if (DocSize(doc)==sz+DocEntrySize(doc,copy) &&
        DocEntrySize(doc,copy)==MSize2(copy)+MSize2(copy->tag))
    checks|=16;
  doc->cur_entry=copy;
  doc->cur_col=2;
  copy->settings.indent=6;
  e=DocEntryNewBase(doc,DOCT_NEW_LINE);
  DocInsEntry(doc,e);
  tail=e->next;
  if (copy->next==e && tail==doc->cur_entry && !doc->cur_col &&
        !StrCmp(copy->tag,"ab") && !StrCmp(tail->tag,"cd") &&
        e->settings.indent==6 && tail->settings.indent==6)
    checks|=32;
  s=DocEntryCopy(doc,tail);
  if (s->next==s && s->last==s && s->tag!=tail->tag && !StrCmp(s->tag,"cd"))
    checks|=64;
  DocEntryDel(doc,s);
  doldoc.dft_de_flags[DOCT_MARKER]=DOCEF_HIGHLIGHT;
  s=DocEntryNewBase(doc,DOCT_MARKER|0x3100,DOCEF_WORD_WRAP);
  doldoc.dft_de_flags[DOCT_MARKER]=flags;
  if (s->de_flags==(DOCEF_HIGHLIGHT|DOCEF_WORD_WRAP) && !s->x && !s->y)
    checks|=128;
  Free(s);
  s=DocEntryNewBase(doc,DOCT_LINK);
  if (!IsEditableText(s) && s->de_flags==(DOCEF_TAG|DOCEF_LINK))
    checks|=256;
  Free(s);
  line=DocEntryNewBase(doc,DOCT_SOFT_NEW_LINE);
  QueIns(line,copy);
  s=DocEntryNewBase(doc,DOCT_SOFT_NEW_LINE);
  QueIns(s,e);
  doc->cur_entry=line;
  doc->cur_col=7;
  DocRemSoftNewLines(doc,copy);
  if (doc->cur_entry==e && !doc->cur_col && copy->next==e && e->next==s)
    checks|=512;
  Fs->put_doc=doc;
  DocRemSoftNewLines;
  Fs->put_doc=saved;
  if (e->next==tail && tail->last==e)
    checks|=1024;
  DocRst(doc,TRUE);
  if (DocSize(doc)==sz && !doc->undo_cnt && doc->cur_bin_num==1 &&
        doc->cur_entry==doc && doc->head.next==doc && doc->head.last==doc)
    checks|=2048;
  flags=doldoc.dft_de_flags[DOCT_TEXT];
  doldoc.dft_de_flags[DOCT_TEXT]=flags|DOCEF_HIGHLIGHT;
  DocPrintPartial(doc,"Test");
  DocPutKey(doc,'\n',SC_ENTER);
  DocPutKey(doc,'x',0);
  doldoc.dft_de_flags[DOCT_TEXT]=flags;
  if (doc->head.next->de_flags&DOCEF_HIGHLIGHT)
    checks|=4096;
  if (doc->head.last->type_u8==DOCT_TEXT &&
        doc->head.last->de_flags&DOCEF_HIGHLIGHT && !StrCmp(doc->head.last->tag,"x"))
    checks|=8192;
  DocRst(doc,TRUE);
  e=DocPrint(doc,"$$SP,\"name\",BI=42$$");
  b=CAlloc(sizeof(CDocBin));
  b->data=CAlloc(1);
  b->size=1;
  b->num=42;
  b->use_cnt=2;
  QueIns(b,&doc->bin_head);
  e->bin_data=b;
  copy=DocEntryCopy(doc,e);
  if (copy->bin_data!=b && copy->bin_data->data!=b->data &&
        copy->bin_data->use_cnt==2 && copy->bin_num==copy->bin_data->num &&
        copy->bin_num==1 && doc->cur_bin_num==2)
    checks|=16384;
  if (copy->bin_data->tag && copy->bin_data->tag!=e->tag &&
        !StrCmp(copy->bin_data->tag,e->tag))
    checks|=32768;
  copy->bin_data->use_cnt=b->use_cnt=1;
  DocEntryDel(doc,copy);
  DocDel(doc);
  "New entries %X DONE\n",checks;
}

DocNewEntryProbe;
