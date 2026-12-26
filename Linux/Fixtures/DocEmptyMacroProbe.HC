// Compare flagged empty macros with Terry A. Davis's Adam/DolDoc/DocRun.HC.
U0 DocEmptyMacroProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry=DocPrint(doc,"$$MA-X,\"Empty macro\",LM=\"\"$$");
  I64 checks=0,i,result,action;
  Bool was_filter=LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  Free(entry->left_macro);
  entry->left_macro=NULL;
  for (i=0;i<8;i++) {
    entry->de_flags&=~(DOCEF_LEFT_MACRO|DOCEF_RIGHT_MACRO|
                      DOCEF_LEFT_IN_STR|DOCEF_RIGHT_IN_STR);
    if (i&1)
      entry->de_flags|=DOCEF_RIGHT_MACRO;
    else
      entry->de_flags|=DOCEF_LEFT_MACRO;
    if (i&2)
      entry->de_flags|=DOCEF_LEFT_IN_STR|DOCEF_RIGHT_IN_STR;
    // Empty and null fields both dispatch when the macro flag is set.
    if (i&4) {
      entry->left_macro=StrNew("");
      entry->right_macro=StrNew("");
    } else
      entry->left_macro=entry->right_macro=NULL;
    if (i&1)
      doc->cmd_U8='\n';
    else
      doc->cmd_U8=CH_SPACE;
    result=DocEntryRun(doc,entry,TRUE,&action);
    if (result==DOCM_CANCEL && action && doc->cmd_U8==CH_SPACE)
      checks|=1<<i;
    Free(entry->left_macro);
    Free(entry->right_macro);
    entry->left_macro=entry->right_macro=NULL;
  }
  entry->de_flags&=~(DOCEF_LEFT_MACRO|DOCEF_RIGHT_MACRO);
  doc->cmd_U8=CH_SPACE;
  result=DocEntryRun(doc,entry,TRUE,&action);
  if (result==DOCM_CANCEL && !action)
    checks|=256;
  if (!was_filter)
    LBtr(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  DocUnlock(doc);
  DocDel(doc);
  "\nEmpty document macros %X DONE\n",checks;
}

DocEmptyMacroProbe;
