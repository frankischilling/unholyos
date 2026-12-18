// Kernel/KTask.HC::ExeCmdLine publishes the last executed statement.
I64 DocAnswerDelay()
{
  // Busy can finish within one PIT tick when the guest has no HPET.
  Sleep(8);
  return 37;
}

I64 TitleRead()
{
  I64 bits=0;
  if (Fs->title_src==TTS_CUR_LEX) bits|=1;
  if (!StrNCmp(Fs->task_title,"TitleRead",9)) bits|=2;
  Fs->task_title[27]='*';
  return bits;
}

U0 TitleLock()
{
  StrCpy(Fs->task_title,"Song");
  Fs->title_src=TTS_LOCKED_CONST;
}

I64 DocTitleCheck()
{
  I64 bits=0,src=Fs->title_src;
  U8 old[STR_LEN];
  CDoc *doc;
  MemCpy(old,Fs->task_title,STR_LEN);
  Fs->title_src=TTS_CONST;
  MemSet(Fs->task_title,'-',STR_LEN);
  StrCpy(Fs->task_title,"A");
  if (ExePutS("TitleRead();")==3 && Fs->title_src==TTS_CONST &&
      !StrCmp(Fs->task_title,"A") && Fs->task_title[8]=='d' &&
      Fs->task_title[27]=='*') bits|=1;
  ExePutS("TitleLock();");
  if (Fs->title_src==TTS_LOCKED_CONST && !StrCmp(Fs->task_title,"Song"))
    bits|=2;
  if (!ExePutS("TitleRead();") && Fs->title_src==TTS_LOCKED_CONST &&
      !StrCmp(Fs->task_title,"Song")) bits|=4;
  doc=DocNew;
  StrCpy(doc->filename.name,"T:/TitleTest.DD");
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  if (DocEd(doc,DOF_DONT_WINMGR_SYNC) && Fs->title_src==TTS_LOCKED_CONST &&
      !StrCmp(Fs->task_title,"Song")) bits|=8;
  Fs->title_src=TTS_CONST;
  StrCpy(Fs->task_title,"B");
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
  if (!DocEd(doc,DOF_DONT_WINMGR_SYNC) && Fs->title_src==TTS_CONST &&
      !StrCmp(Fs->task_title,"B") && Fs->task_title[3]=='T') bits|=16;
  DocDel(doc);
  if (TASK_NAME_LEN==32 && TASK_EXCEPT_CALLERS==8 && TASKf_KILL_TASK==1 &&
      TASKf_SUSPENDED==2 && TASKf_FILTER_INPUT==6) bits|=32;
  MemCpy(Fs->task_title,old,STR_LEN);
  Fs->title_src=src;
  return bits;
}

I64 er_state,er_change;
U8 *ERTag(CDoc *doc,CDocEntry *,CTask *task)
{
  if (Fs==doc->win_task && Fs->display_doc==doc && !er_state) {
    er_state=1+IsRaw;
    if (er_change) Raw(er_change==1);
  }
  return StrNew("Here",task);
}

I64 ERCase(Bool raw,I64 change)
{
  CDoc *doc=DocNew;
  CDocEntry *e=DocPrint(doc,"$$TX+TC,\"First\"$$");
  Bool old=Raw(raw);
  I64 res;
  e->tag_cb=&ERTag;
  er_change=change;
  er_state=0;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  res=DocEd(doc,DOF_DONT_WINMGR_SYNC);
  res+=er_state*10+100*IsRaw;
  Raw(old);
  DocDel(doc);
  return res;
}

I64 ERCheck()
{
  CDoc *p=Fs->put_doc,*d=Fs->display_doc,*b=Fs->border_doc,*doc=DocNew,*tmp=DocNew;
  I64 sig=tmp->doc_signature,bits=0;
  if (ERCase(0,0)==11 && ERCase(1,0)==121) bits|=1;
  if (ERCase(0,1)==111 && ERCase(1,2)==21) bits|=2;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  tmp->doc_signature=0;
  Fs->put_doc=Fs->display_doc=Fs->border_doc=tmp;
  DocEd(doc,DOF_DONT_WINMGR_SYNC|DOF_DONT_SHOW);
  if (!Fs->put_doc && !Fs->display_doc && !Fs->border_doc && !doc->parent_doc)
    bits|=4;
  Fs->put_doc=p;Fs->display_doc=d;Fs->border_doc=b;
  tmp->doc_signature=sig;
  DocDel(tmp);
  DocDel(doc);
  return bits;
}

U0 DocAnswerProbe()
{
  I64 bits=0;
  CCmpCtrl *cc,*parent=Fs->last_cc;
  Fs->new_answer=FALSE;
  Fs->answer_time=-1.0;
  if (ExePutS("DocAnswerDelay;")==37 && Fs->new_answer &&
      Fs->answer==37 && Fs->answer_type==RT_I64) bits|=1;
  if (Fs->answer_time>0.0) bits|=2;

  Fs->new_answer=FALSE;
  Fs->answer_time=-1.0;
  cc=CmpCtrlNew("2.5;",CCF_DONT_FREE_BUF);
  QueIns(cc,parent);
  cc->pmt_line=9;
  Lex(cc);
  if (ExeCmdLine(cc)==0x4004000000000000 && Fs->new_answer &&
      Fs->answer==0x4004000000000000 && Fs->answer_type==RT_F64 &&
      !cc->pmt_line) bits|=4;
  if (Fs->answer_time!=-1.0) bits|=8;
  QueRem(cc);
  CmpCtrlDel(cc);

  Fs->new_answer=FALSE;
  Fs->answer_time=-1.0;
  if (ExePutS("19;",,CCF_JUST_LOAD)==TRUE && !Fs->new_answer &&
      Fs->answer_time==-1.0 && Fs->answer==0x4004000000000000 &&
      Fs->answer_type==RT_F64) bits|=16;
  "Doc answer %X titles %X editor %X DONE\n",bits,DocTitleCheck,ERCheck;
}
DocAnswerProbe;
