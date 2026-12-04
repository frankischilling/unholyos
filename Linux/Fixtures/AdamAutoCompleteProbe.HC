Bool adam_ac_popup_seen=FALSE;

U0 AdamACWatchPopUp(U8 *expected_file)
{
  CTask *parent=Fs->parent_task,*popup=NULL;
  CDoc *doc;
  U8 *text;
  I64 i;
  for (i=0;i<250;i++) {
    popup=parent->popup_task;
    if (TaskValidate(popup) && Bt(&popup->task_flags,TASKf_AWAITING_MSG) &&
        (doc=DocDisplay(popup))) {
      if (expected_file)
        adam_ac_popup_seen=ToBool(StrMatch(expected_file,doc->filename.name));
      else {
        text=DocSave(doc);
        if (text) {
          adam_ac_popup_seen=ToBool(StrMatch("Albatross:",text));
          Free(text);
        }
      }
      if (adam_ac_popup_seen) break;
    }
    Sleep(20);
  }
  if (TaskValidate(popup))
    TaskMsg(popup,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,0,0);
}

Bool AdamACInput(U8 *expected)
{
  I64 ch;
  Bool match=TRUE;
  while (Fs->next_input_filter_task!=Fs) Yield;
  while (ScanKey(&ch)) {
    if (*expected) {
      if (ch!=*expected++) match=FALSE;
    } else
      match=FALSE;
  }
  return match && !*expected;
}

U0 AdamAutoCompleteProbe()
{
  Bool was_on=AutoComplete(OFF);
  CHashTable *saved_table=ac.hash_table;
  CHashAC *saved_match=ac.fillin_matches[0],match;
  U8 *saved_word=acd.fillins[0],word[20];
  I64 ac_count=ac.num_fillins,acd_count=acd.num_fillins,
      partial=ac.partial_len,res=0;
  CTask *observer;

  if (!ac.hash_table) ac.hash_table=HashTableNew(16,adam_task);
  match.str="TaskRep";
  ac.fillin_matches[0]=&match;
  ac.num_fillins=1;
  word[0]=ACD_WORD_CHAR;
  StrCpy(word+1,"Albatross");
  acd.fillins[0]=word;
  acd.num_fillins=1;
  ac.partial_len=4;
  ACFillIn(1);
  if (AdamACInput("Rep")) res|=1;
  ac.partial_len=8;
  ACDFillin(0);
  if (AdamACInput("s")) res|=2;
  ACFillIn(0);
  ACFillIn(2);
  ACDFillin(-1);
  ACDFillin(1);
  ac.partial_len=10;
  ACFillIn(1);
  ACDFillin(0);
  if (AdamACInput("")) res|=4;

  adam_ac_popup_seen=FALSE;
  observer=Spawn(&AdamACWatchPopUp,NULL,"Dictionary observer",-1,Fs);
  ACDDef(0,Fs);
  while (TaskValidate(observer)) Yield;
  if (adam_ac_popup_seen && !Fs->popup_task) res|=8;

  adam_ac_popup_seen=FALSE;
  observer=Spawn(&AdamACWatchPopUp,"TaskRep.HC","Source observer",-1,Fs);
  ACMan(1,Fs);
  while (TaskValidate(observer)) Yield;
  if (adam_ac_popup_seen && !Fs->popup_task) res|=16;

  match.str="AdamACMissingSource";
  ACDDef(-1);
  ACDDef(1);
  ACMan(0);
  ACMan(1);
  ACMan(2);
  if (!Fs->popup_task) res|=32;

  if (!saved_table) HashTableDel(ac.hash_table);
  ac.hash_table=saved_table;
  ac.fillin_matches[0]=saved_match;
  ac.num_fillins=ac_count;
  ac.partial_len=partial;
  acd.fillins[0]=saved_word;
  acd.num_fillins=acd_count;
  AutoComplete(was_on);
  "Adam autocomplete %X DONE\n",res;
}

AdamAutoCompleteProbe;
