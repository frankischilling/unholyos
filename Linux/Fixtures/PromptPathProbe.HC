// Compare the order of DirCur, input and settings changes in Terry A. Davis's
// Compiler/CMisc.HC, Adam/DolDoc/DocPopUp.HC and Adam/TaskSettings.HC.
extern U8 *CmdLinePmt();
I64 prompt_seen;

U8 *PromptAnswer(I64 flags)
{
  if (flags==GSF_SHIFT_ESC_EXIT && Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT))
    prompt_seen++;
  return StrNew("42;  \t");
}

Bool PromptPick(Bool pick_file)
{
  CDrv *dv=Fs->cur_dv;
  U8 *st=NULL;
  I64 error=0;
  try {
    Fs->cur_dv=NULL;
    if (pick_file)
      st=PopUpPickFile;
    else
      st=PopUpPickDir;
  } catch {
    Fs->cur_dv=dv;
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  Free(st);
  return error=='Drv';
}

I64 PromptRestore()
{
  CTaskSettings *head=Fs->next_settings;
  CTaskSettings *entry=SettingsPush(,TSF_SAME_SONG);
  I64 attr=Fs->text_attr,bits=0;
  if (!entry)
    return 0;
  Free(entry->cur_dir);
  entry->cur_dir=StrNew("?:/Missing");
  Fs->text_attr=attr^1;
  try {
    SettingsPop(,TSF_SAME_SONG);
  } catch {
    if (Fs->except_ch=='Drv' && Fs->next_settings==head)
      bits|=128;
    if (Fs->text_attr==(attr^1))
      bits|=256;
    Fs->catch_except=TRUE;
    if (Fs->next_settings==head) {
      Free(entry->cur_dir);
      Free(entry);
    }
  }
  Fs->text_attr=attr;
  return bits;
}

U0 PromptPathProbe()
{
  CTaskSettings *head=Fs->next_settings,*entry=NULL;
  CDrv *dv=Fs->cur_dv;
  I64 saved=fp_getstr2,bits=0;
  U8 *line=NULL,*dir=Fs->cur_dir;
  I64 answer=Fs->answer,type=Fs->answer_type;
  Bool pending=Fs->new_answer;
  Bool raw=Raw(OFF);
  prompt_seen=0;
  fp_getstr2=&PromptAnswer;
  Fs->answer_type=RT_U0;
  Fs->answer=42;
  Fs->new_answer=TRUE;
  try {
    Fs->cur_dv=NULL;
    line=CmdLinePmt;
  } catch {
    Fs->cur_dv=dv;
    if (Fs->except_ch=='Drv')
      bits|=1;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  if (!Fs->answer && !Fs->new_answer)
    bits|=512;
  if (!line && !prompt_seen && !Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT))
    bits|=2;
  Free(line);
  line=CmdLinePmt;
  if (prompt_seen==1 && !StrCmp(line,"42;;\n"))
    bits|=4;
  Free(line);
  Fs->cur_dir=NULL;
  Fs->cur_dv=NULL;
  try {
    line=CmdLinePmt;
    if (prompt_seen==2 && !StrCmp(line,"42;;\n"))
      bits|=1024;
    Free(line);
  } catch {
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  Fs->cur_dir=dir;
  Fs->answer=answer;
  Fs->answer_type=type;
  Fs->new_answer=pending;
  fp_getstr2=saved;
  try {
    Fs->cur_dv=NULL;
    entry=SettingsPush(,TSF_SAME_SONG);
  } catch {
    Fs->cur_dv=dv;
    if (Fs->except_ch=='Drv')
      bits|=8;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  if (!entry && Fs->next_settings==head)
    bits|=16;
  if (entry) {
    Fs->next_settings=head;
    Free(entry->cur_dir);
    Free(entry);
  }
  if (PromptPick(TRUE))
    bits|=32;
  if (PromptPick(FALSE))
    bits|=64;
  bits|=PromptRestore;
  Raw(raw);
  "\nPrompt path %X DONE\n",bits;
}
PromptPathProbe;
