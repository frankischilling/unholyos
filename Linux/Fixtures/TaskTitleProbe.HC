// Terry A. Davis, TempleOS Kernel/KTask.HC and Adam/DolDoc/DocEd.HC.
U8 tt_seen[STR_LEN];

I64 TTRead()
{
  MemCpy(tt_seen,Fs->task_title,STR_LEN);
  Fs->task_title[STR_LEN-1]=0;
  return Fs->title_src;
}

I64 TTDoc(U8 *text)
{
  CDoc *doc=DocNew;
  CCmpCtrl *cc;
  I64 res;
  DocPrint(doc,"%s",text);
  DocRecalc(doc);
  cc=CmpCtrlNew(,CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  Free(cc->lex_include_stk->full_name);
  LexAttachDoc(cc,cc->lex_include_stk,doc);
  Lex(cc);
  res=ExeCmdLine(cc);
  QueRem(cc);
  CmpCtrlDel(cc);
  DocDel(doc);
  return res;
}

U0 TaskTitleProbe()
{
  I64 bits=0,src=Fs->title_src;
  U8 old[STR_LEN],buf[STR_LEN+16],*title=Fs->task_title;
  CDoc *doc;
  MemCpy(old,title,STR_LEN);
  Fs->title_src=TTS_CONST;
  MemSet(title,'-',STR_LEN);
  StrCpy(title,"Q");
  MemSet(buf,'+',sizeof(buf));
  StrCpy(buf,"TTRead();");
  if (ExePutS(buf)==TTS_CUR_LEX && !MemCmp(tt_seen,buf,STR_LEN-1) &&
      tt_seen[STR_LEN-1]=='-') bits|=1;
  if (Fs->title_src==TTS_CONST && !StrCmp(title,"Q") &&
      title[STR_LEN-2]=='+') bits|=2;

  title[STR_LEN-1]='!';
  if (TTDoc("TTRead();\t\n")==TTS_CUR_LEX &&
      !StrCmp(tt_seen,"TTRead();..") && tt_seen[STR_LEN-1]=='!') bits|=4;
  MemSet(buf,' ',sizeof(buf));
  MemCpy(buf,"TTRead();",9);
  buf[STR_LEN]=0;
  title[STR_LEN-1]='?';
  if (TTDoc(buf)==TTS_CUR_LEX && tt_seen[STR_LEN-2]==' ' &&
      tt_seen[STR_LEN-1]=='?') bits|=8;

  doc=DocNew;
  StrCpy(doc->filename.name,"T:/File.DD");
  title[STR_LEN-1]='*';
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
  if (!DocEd(doc,DOF_DONT_WINMGR_SYNC) && Fs->title_src==TTS_CONST &&
      !StrCmp(title,"Q") && title[3]=='F' && title[STR_LEN-1]=='*') bits|=16;
  DocDel(doc);
  MemCpy(title,old,STR_LEN);
  Fs->title_src=src;
  "Task titles %X DONE\n",bits;
}
TaskTitleProbe;
