Bool DblBufKey(CDoc *doc,U8 *data,I64 ch,I64 sc)
{
  return FALSE;
}

Bool DblBufText(CDoc *doc,U8 *data,U8 *st)
{
  return FALSE;
}

U0 DocDblBufProbe()
{
  I64 checks=0,flags=DOCF_OVERSTRIKE|DOCF_NO_CURSOR|
      DOCF_DONT_SWAP_OUT|DOCF_CARRIAGE_RETURN;
  CDoc *old_put=DocPut,*old_display=DocDisplay;
  CDoc *front=DocNew,*back;
  Bool ended;
  Fs->put_doc=Fs->display_doc=front;
  if (!DocDblBufSwap && !DocDblBufEnd(Fs))
    checks|=1;

  DocPrint(front,"Old frame");
  front->flags|=flags|DOCF_AUTO_SAVE;
  front->max_entries=123;
  StrCpy(front->filename.name,"Original.DD");
  StrCpy(front->find_replace->find_text,"old");
  front->find_replace->filter_lines=9;
  front->right_click_link=front->left_click_link;
  front->user_put_data="old data";
  front->user_put_key=&DblBufKey;
  front->user_put_s=&DblBufText;
  front->parent_doc=old_display;
  front->desc=17;
  front->user_data=33;

  back=DocDblBufStart;
  if (back && back!=front) {
    if (DocPut(Fs)==back && DocDisplay==front && !DocDblBufStart(Fs))
      checks|=2;
    if (back->win_task==front->win_task && back->mem_task==Fs &&
        back->parent_doc==old_display && back->max_entries==123 &&
        back->find_replace!=front->find_replace &&
        !StrCmp(back->filename.name,"Original.DD") &&
        !StrCmp(back->find_replace->find_text,"old") &&
        back->find_replace->filter_lines==9 &&
        back->left_click_link==front->left_click_link &&
        back->right_click_link==front->right_click_link &&
        back->user_put_data==front->user_put_data &&
        back->user_put_key==&DblBufKey && back->user_put_s==&DblBufText &&
        back->desc==17 && back->user_data==33)
      checks|=4;
    if ((back->flags&(flags|DOCF_DONT_SHOW|DOCF_AUTO_SAVE))==
        (flags|DOCF_DONT_SHOW) && back->head.next==back &&
        front->head.next!=front)
      checks|=8;

    DocPrint(back,"New frame");
    back->flags|=DOCF_AUTO_SAVE;
    back->max_entries=44;
    StrCpy(back->filename.name,"Next.DD");
    StrCpy(back->find_replace->find_text,"next");
    back->find_replace->filter_lines=11;
    back->left_click_link=back->right_click_link=NULL;
    back->user_put_key=back->user_put_s=NULL;
    back->user_put_data="next data";
    back->parent_doc=NULL;
    back->desc=21;
    back->user_data=34;
    if (DocDblBufSwap(Fs) && DocPut==front && DocDisplay(Fs)==back &&
        !(back->flags&DOCF_DONT_SHOW) && back->head.next!=back)
      checks|=16;
    if (front->head.next==front && front->head.last==front &&
        front->parent_doc==old_display && front->max_entries==44 &&
        !StrCmp(front->filename.name,"Next.DD") &&
        !StrCmp(front->find_replace->find_text,"next") &&
        front->find_replace->filter_lines==11 &&
        !front->left_click_link && !front->right_click_link &&
        !front->user_put_key && !front->user_put_s &&
        front->user_put_data==back->user_put_data &&
        front->desc==21 && front->user_data==34 &&
        (front->flags&(flags|DOCF_DONT_SHOW|DOCF_AUTO_SAVE))==flags)
      checks|=32;

    ended=DocDblBufEnd;
    if (ended && DocPut==front && DocDisplay==front &&
        !(front->flags&DOCF_DONT_SHOW) && !DocDblBufEnd && !DocDblBufSwap)
      checks|=64;
  }
  front=DocPut;
  back=DocDisplay;
  Fs->display_doc=old_display;
  Fs->put_doc=old_put;
  DocDel(front);
  if (back!=front)
    DocDel(back);
  "Double buffer %X DONE\n",checks;
}

DocDblBufProbe;
