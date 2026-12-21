// Direct editing and output calls from Terry A. Davis's DocChar.HC and DocPutS.HC.
U0 DocCharProbe()
{
  CDoc *doc=DocNew,*saved=Fs->put_doc;
  CDocEntry *e,*a,*b;
  U8 cursor[4],bytes[16];
  I64 checks=0,n;
  if (!DocPutS(doc,"abc") && !DocPutS(doc,NULL))
    checks|=1;
  e=doc->head.next;
  doc->cur_entry=e;
  doc->cur_col=1;
  EdCharIns('X',0,doc);
  if (!StrCmp(e->tag,"aXbc") && doc->cur_col==2 && e->max_col==4 &&
        !doc->owning_task)
    checks|=2;
  DocLock(doc);
  EdCharDel(doc);
  if (!StrCmp(e->tag,"aXc") && doc->cur_col==2 && e->max_col==4 &&
        doc->owning_task==Fs)
    checks|=4;
  doc->flags|=DOCF_OVERSTRIKE;
  EdCharIns('Z',0,doc);
  if (!StrCmp(e->tag,"aXZ") && doc->cur_col==3 && doc->owning_task==Fs)
    checks|=8;
  DocUnlock(doc);
  DocDel(doc);

  doc=DocNew;
  n=doc->dollar_buf_size;
  doc->dollar_buf[0]='x';
  doc->dollar_buf_ptr=n-3;
  ChkDollarBufSize(doc);
  if (doc->dollar_buf_size==n)
    checks|=16;
  doc->dollar_buf_ptr++;
  ChkDollarBufSize(doc);
  if (doc->dollar_buf_size==n*2 && doc->dollar_buf[0]=='x')
    checks|=32;
  doc->dollar_buf_ptr=0;
  EdCharIns('$$',0,doc);
  EdCharIns('F',0,doc);
  EdCharIns('\r',0,doc);
  if (doc->dollar_buf_ptr==3 && doc->dollar_buf[2]=='\r')
    checks|=0x10000;
  doc->dollar_buf_ptr=2;
  EdCharIns(CH_CTRLA,0,doc);
  if (doc->flags&DOCF_IN_DOLLAR && doc->dollar_buf_ptr==2)
    checks|=64;
  EdCharIns('G',0,doc);
  EdCharIns('$$',0,doc);
  if (!doc->dollar_buf_ptr && !(doc->flags&DOCF_IN_DOLLAR) &&
        !StrCmp(doc->dollar_buf,"$$FG$$") && doc->head.next->type_u8==DOCT_FOREGROUND)
    checks|=128;
  EdCharIns('$$',0,doc);
  EdCharIns('$$',0,doc);
  if (doc->head.last->type_u8==DOCT_TEXT && !StrCmp(doc->head.last->tag,"$$"))
    checks|=256;
  DocDel(doc);

  doc=DocNew;
  cursor[0]=cursor[2]='$$';
  cursor[1]=CH_CURSOR;
  cursor[3]=0;
  DocPutS(doc,cursor);
  a=doc->head.next;
  b=doc->head.last;
  if (a->type_u8==DOCT_CURSOR && a->next==b && b->type_u8==DOCT_TEXT &&
        !StrCmp(b->tag,"$$") && b->max_col==1)
    checks|=512;
  e=DocPutS(doc,"$$FG$$$$BG$$end");
  if (e && e->type_u8==DOCT_BACKGROUND && e->next==doc->head.last &&
        !StrCmp(e->next->tag,"end"))
    checks|=1024;
  EdCharIns('\n',SCF_CTRL,doc);
  if (doc->head.last->type_u8==DOCT_PAGE_BREAK)
    checks|=2048;
  EdCharIns('\n',SCF_CTRL|SCF_SHIFT,doc);
  if (doc->head.last->type_u8==DOCT_NEW_LINE)
    checks|=4096;
  DocDel(doc);

  doc=DocNew;
  Fs->put_doc=doc;
  DocPutS(NULL,"abc\ndef");
  Fs->put_doc=saved;
  a=doc->head.next;
  b=doc->head.last;
  if (!StrCmp(a->tag,"abc") && !StrCmp(b->tag,"def"))
    checks|=8192;
  doc->y=a->y=a->next->y=3;
  b->y=4;
  doc->cur_entry=a->next;
  a->de_flags|=DOCEF_FILTER_SKIP;
  EdLineDel(doc);
  if (doc->cur_entry==b && a->next==b && b->last==a)
    checks|=16384;
  doc->cur_entry=a;
  a->max_col=0;
  EdCharDel(doc);
  if (doc->cur_entry==b && doc->head.next==a && !doc->owning_task)
    checks|=32768;
  b->de_flags|=DOCEF_TREE;
  doc->cmd_U8=0;
  EdCharIns(CH_SPACE,SCF_ALT,doc);
  if (doc->cmd_U8==CH_SPACE && !StrCmp(b->tag,"def") && !doc->owning_task)
    checks|=0x20000;
  DocDel(doc);

  doc=DocNew;
  Fs->put_doc=doc;
  if (!KDDocPutKey('k',0) && !StrCmp(doc->head.next->tag,"k"))
    checks|=0x40000;
  if (!KDDocPutS("line\n") && doc->head.last->type_u8==DOCT_NEW_LINE)
    checks|=0x80000;
  Fs->put_doc=saved;
  DocDel(doc);

  doc=DocNew;
  doc->win_task=Fs;
  MemSet(bytes,0,sizeof(bytes));
  Fs->put_doc=doc;
  DocD(bytes,sizeof(bytes));
  Fs->put_doc=saved;
  doc->cur_entry=doc->head.next;
  doc->cur_col=0;
  EdCharIns('a',SCF_CTRL,doc);
  EdCharIns('3',SCF_ALT,doc);
  if (bytes[0]==0xA3 && doc->cur_col==2)
    checks|=0x100000;
  EdCharIns('\r',0,doc);
  if (!bytes[1] && doc->cur_col==2)
    checks|=0x200000;
  DocDel(doc);
  "Doc chars %X DONE\n",checks;
}

DocCharProbe;
