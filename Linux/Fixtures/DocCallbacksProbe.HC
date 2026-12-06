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

I64 CallbackLink(CDoc *,CDocEntry *entry)
{
  entry->left_exp=17;
  entry->right_exp=23;
  entry->de_flags|=DOCEF_RIGHT_EXP;
  return 41;
}

I64 CallbackLeftMacro(CDoc *,CDocEntry *entry)
{
  Free(entry->left_macro);
  entry->left_macro=StrNew("DefineLoad(\"DOCCBMACRO\",\"61\");");
  return 51;
}

I64 CallbackRightMacro(CDoc *,CDocEntry *entry)
{
  entry->right_macro=StrNew("DefineLoad(\"DOCCBMACRO\",\"62\");");
  entry->de_flags|=DOCEF_RIGHT_MACRO|DOCEF_RIGHT_IN_STR;
  return 52;
}

U0 DocCallbacksProbe()
{
  I64 checks=0,old_getstr=fp_getstr2,old_doc_put=fp_doc_put;
  I64 left,right,has_action,left_macro,right_macro,click;
  I64 macro_error=0;
  Bool macro_bottom=FALSE;
  CDoc *doc;
  CDocEntry *entry;
  Bool was_raw,was_filter;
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
  doc=DocNew;
  entry=DocPrint(doc,"$$LK,\"Change action\",A=\"MN:DocEntryRun\",LE=31$$");
  doc->left_click_link=&CallbackLink;
  doc->right_click_link=&CallbackLink;
  doc->cmd_U8=CH_SPACE;
  left=DocEntryRun(doc,entry,TRUE,&has_action);
  if (left==17 && has_action)
    checks|=512;
  entry->de_flags&=~DOCEF_RIGHT_EXP;
  doc->cmd_U8='\n';
  right=DocEntryRun(doc,entry,TRUE,&has_action);
  if (right==23 && has_action)
    checks|=1024;
  DocUnlock(doc);
  DocDel(doc);
  doc=DocNew;
  entry=DocPrint(doc,"$$MA-X+LC+RC+LIS,\"Change macro\",LM=\"0;\"$$");
  Free(entry->left_macro);
  entry->left_macro=StrNew("DefineLoad(\"DOCCBMACRO\",\"31\");");
  entry->left_cb=&CallbackLeftMacro;
  entry->right_cb=&CallbackRightMacro;
  was_filter=LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  DefineLoad("DOCCBMACRO","0");
  doc->cmd_U8=CH_SPACE;
  click=DocEntryRun(doc,entry,TRUE,&has_action);
  left_macro=Str2I64(Define("DOCCBMACRO"));
  if (click==51 && has_action && left_macro==61)
    checks|=2048;
  DefineLoad("DOCCBMACRO","0");
  doc->cmd_U8='\n';
  click=DocEntryRun(doc,entry,TRUE,&has_action);
  right_macro=Str2I64(Define("DOCCBMACRO"));
  if (click==52 && has_action && right_macro==62)
    checks|=4096;
  entry=DocPrint(doc,"$$MA-X+LIS,\"Throw\",LM=\"throw('DocMacro',TRUE);\"$$");
  doc->cur_entry=entry;
  doc->cur_col=1;
  doc->cmd_U8=CH_SPACE;
  try {
    DocEntryRun(doc,entry,TRUE);
  } catch {
    macro_error=Fs->except_ch;
    macro_bottom=doc->cur_entry==doc && !doc->cur_col && doc->owning_task==Fs;
    if (macro_error=='DocMacro' && macro_bottom)
      checks|=8192;
    Fs->catch_except=TRUE;
  }
  if (!was_filter)
    LBtr(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  DocUnlock(doc);
  DocDel(doc);
  if (checks!=0x3FFF) {
    "\nCallback calls %d %d, last flags %d\n",
        callback_get_calls,callback_doc_calls,callback_flags;
    "Link action returns %d %d\n",left,right;
    "Click callback macro values %d %d\n",left_macro,right_macro;
    "Macro exception %X, cursor at bottom %d\n",macro_error,macro_bottom;
  }
  "\nDocument callbacks %X DONE\n",checks;
}

DocCallbacksProbe;
