// Terry A. Davis's Adam/DolDoc/DocGet.HC and Kernel/SerialDev/Message.HC.
I64 input_switch_dollars;

Bool InputSwitchKey(CDoc *doc,U8 *data,I64 ch,I64 sc)
{
  if (doc==DocPut && ch==36 && !sc) input_switch_dollars++;
  if (ch!='\n' && ch!=CH_SHIFT_ESC)
    return FALSE;
  Fs->put_doc=data;
  return TRUE;
}

I64 InputPrompts(CDoc *doc)
{
  CDocEntry *e;
  I64 n=0;
  for (e=doc->head.next;e!=doc;e=e->next)
    if (e->type_u8==DOCT_PMT) n++;
  return n;
}

U0 DocInputSwitch()
{
  CDoc *saved=DocPut,*first=DocNew,*next=DocNew;
  I64 sc,ch,bits=0;
  U8 *st;
  Bool old_raw=Raw(FALSE);
  Fs->put_doc=first;
  DocPrint(first,"first");
  DocTop(first);
  first->line_start_col=13;
  first->top_line_num=9;
  first->head.next->de_flags|=DOCEF_FILTER_SKIP;
  first->find_replace->filter_lines=2;
  Msg(MSG_KEY_DOWN,CH_ESC,SC_ESC);
  Msg(MSG_KEY_DOWN,CH_SHIFT_ESC,SC_ESC|SCF_SHIFT);
  ch=DocGetKey(&sc);
  if (ch==CH_SHIFT_ESC && sc==(SC_ESC|SCF_SHIFT)) bits|=1;
  if (!first->find_replace->filter_lines &&
      !(first->head.next->de_flags&DOCEF_FILTER_SKIP)) bits|=2;
  if (first->line_start_col==13 && first->top_line_num==9) bits|=4;

  DocBottom(first);
  DocPrint(next,"second\n");
  first->user_put_data=next;
  first->user_put_key=&InputSwitchKey;
  input_switch_dollars=0;
  Msg(MSG_KEY_DOWN,'\n',0);
  st=GetStr;
  if (!StrCmp(st,"second")) bits|=8;
  Free(st);
  if (DocPut==next && InputPrompts(first)==1 && InputPrompts(next)==1) bits|=16;

  Fs->put_doc=first;
  Msg(MSG_KEY_DOWN,CH_SHIFT_ESC,SC_ESC|SCF_SHIFT);
  st=GetStr;
  if (!*st && DocPut==next && InputPrompts(first)==2 && InputPrompts(next)==2)
    bits|=32;
  Free(st);
  if (input_switch_dollars==4) bits|=64;
  Fs->put_doc=saved;
  Raw(old_raw);
  DocDel(next);
  DocDel(first);
  "Input switch %X DONE\n",bits;
}

DocInputSwitch;
