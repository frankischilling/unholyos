// Layout helpers in Terry A. Davis's Adam/DolDoc/DocRecalc.HC.
U0 RecalcCommands()
{
  CDoc *doc=DocNew;
  CDocEntry *e,*split,*tail,*best;
  I64 bits=0,x=3,y=5,k=10,best_col=0x123456789,attr,plain;

  DocPrint(doc,"abcdefghij");
  e=doc->head.next;
  doc->cur_entry=e;
  doc->cur_col=7;
  e->page_line_num=5;
  e->de_flags|=DOCEF_HOLD;
  e->settings.indent=3;
  split=DocSplitTag(doc,e,4,17,23,DOCT_SOFT_NEW_LINE);
  tail=split->next;
  if (e->next==split && split->last==e && tail->last==split &&
      split->x==17 && split->y==23 && split->page_line_num==5 &&
      split->type_u8==DOCT_SOFT_NEW_LINE && split->settings.indent==3 &&
      split->de_flags&DOCEF_HOLD && !(split->de_flags&DOCEG_HAS_ARG)) bits|=1;
  if (!StrCmp(e->tag,"abcd") && !StrCmp(tail->tag,"efghij") &&
      doc->cur_entry==tail && doc->cur_col==3) bits|=2;
  best=split;
  if (DocWordWrapDel(doc,e,FALSE,FALSE,0,20,&best,&best_col)==4 &&
      e->next==split && best==split && best_col==0x123456789) bits|=4;
  if (DocWordWrapDel(doc,e,TRUE,FALSE,0,20,&best,&best_col)==10 &&
      !StrCmp(e->tag,"abcdefghij") && best==e && !best_col &&
      doc->cur_entry==e && doc->cur_col==7) bits|=8;
  if (!DocWordWrapAdd(doc,e,&k,3,11,4,15) && k==5 &&
      !StrCmp(e->tag,"abcde") && e->next->x==4 && e->next->y==15 &&
      doc->cur_entry==e->next->next && doc->cur_col==2) bits|=16;
  DocDel(doc);

  doc=DocNew;
  e=DocPrint(doc,"$$LK,\"dest\",A=\"MN:DocNew\"$$");
  e->de_flags|=DOCEF_MARGIN_REL_X|DOCEF_CENTER_X|DOCEF_CENTER_Y;
  e->settings.page_len=8;
  e->settings.header=1;
  e->settings.footer=2;
  doc->page_line_num=2;
  DocRecalcXY(doc,e,5,3,41,11,8,28,2,4,&x,&y);
  if (x==13 && y==12 && doc->page_line_num==1 && doc->flags&DOCF_BWD_MOVEMENT)
    bits|=32;
  e->de_flags&=~(DOCEF_CENTER_X|DOCEF_CENTER_Y);
  e->de_flags|=DOCEF_RIGHT_X|DOCEF_PAGE_REL_Y|DOCEF_TOP_Y;
  e->page_line_num=3;
  DocRecalcXY(doc,e,5,3,41,11,8,28,2,4,&x,&y);
  if (x==21 && y==12 && doc->page_line_num==1) bits|=64;
  doc->cur_entry=e;
  doc->flags&=~(DOCF_DONT_HIGHLIGHT_CURSOR|DOCG_BL_IV_UL);
  doc->flags|=DOCEF_BLINK|DOCEF_WORD_WRAP;
  e->settings.shifted_x=-1;
  e->settings.shifted_y=2;
  attr=DocTmpAttr(doc,e,0xC6);
  if (attr==0x905F3B00 && e->settings.final_u32_attr==attr &&
      e->type.u8[1]==0xC4 && e->de_flags&DOCEF_WORD_WRAP) bits|=128;
  doc->flags|=DOCF_DONT_HIGHLIGHT_CURSOR;
  plain=DocTmpAttr(doc,e,0xC6);
  if (plain==0x905FC400) bits|=256;
  DocDel(doc);

  doc=DocNew;
  e=DocPrint(doc,"$$TX,\"scroll\",SCX=6$$");
  if (DocWordWrapDel(doc,e,FALSE,TRUE,0,79,&best,&best_col)==6) bits|=512;
  DocDel(doc);
  "Recalc commands %X %X %X DONE\n",bits,attr,plain;
}
RecalcCommands;
