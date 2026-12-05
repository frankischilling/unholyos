I64 callback_flags,callback_get_calls,callback_doc_calls;
CTask *callback_task;
CDoc *callback_doc;

U8 *CallbackGetStr(I64 flags=0)
{
  callback_flags=flags;
  callback_get_calls++;
  if (flags)
    return StrNew("custom");
  return StrNew("");
}

CDoc *CallbackDocPut(CTask *task=NULL)
{
  callback_task=task;
  callback_doc_calls++;
  return callback_doc;
}

U0 DocCallbacksProbe()
{
  I64 checks=0,old_getstr=fp_getstr2,old_doc_put=fp_doc_put;
  Bool was_raw;
  U8 *st;
  callback_flags=callback_get_calls=callback_doc_calls=0;
  callback_task=NULL;
  callback_doc=DocPut;
  if (old_getstr && old_doc_put && callback_doc &&
      (*fp_doc_put)()==callback_doc && (*fp_doc_put)(Fs)==callback_doc)
    checks|=1;

  fp_getstr2=&CallbackGetStr;
  st=(*fp_getstr2)();
  if (st && !*st && !callback_flags && callback_get_calls==1)
    checks|=2;
  Free(st);
  st=GetStr(,NULL,7);
  if (st && !StrCmp(st,"custom") && callback_flags==7 && callback_get_calls==2)
    checks|=4;
  Free(st);
  st=GetStr(,"fallback");
  if (st && !StrCmp(st,"fallback") && !callback_flags && callback_get_calls==3)
    checks|=8;
  Free(st);
  fp_getstr2=old_getstr;

  fp_doc_put=&CallbackDocPut;
  if ((*fp_doc_put)()==callback_doc && !callback_task && callback_doc_calls==1)
    checks|=16;
  PutChars(36);
  if (callback_doc->flags & (1<<33)) {
    GetOutOfDollar;
    if (!(callback_doc->flags & (1<<33)) && callback_doc_calls==2 &&
        callback_task==Fs)
      checks|=32;
  }

  was_raw=Raw(TRUE);
  PutChars(36);
  if (text.raw_flags & RWF_IN_DOLLAR) {
    GetOutOfDollar;
    if (!(text.raw_flags & RWF_IN_DOLLAR) && callback_doc_calls==2)
      checks|=64;
  }
  Raw(was_raw);
  fp_doc_put=old_doc_put;
  if (fp_getstr2==old_getstr && (*fp_doc_put)()==callback_doc)
    checks|=128;
  if (DOCT_TYPES_NUM==43 && DOCEF_HAS_BIN==0x200 &&
      offset(CDocEntry.cursor_x_offset)==offset(CDocEntry.left_exp) &&
      offset(CDocEntry.html_link)==152 && offset(CDocEntry.scroll_len)==176 &&
      offset(CDoc.dollar_buf_ptr)==140 && offset(CDoc.user_put_s)==608)
    checks|=256;
  if (checks!=0x1FF)
    "\nCallback calls %d %d, last flags %d\n",
        callback_get_calls,callback_doc_calls,callback_flags;
  "\nDocument callbacks %X DONE\n",checks;
}

DocCallbacksProbe;
