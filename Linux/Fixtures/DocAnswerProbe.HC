// Kernel/KTask.HC::ExeCmdLine publishes the last executed statement.
I64 DocAnswerDelay()
{
  Busy(2000);
  return 37;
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
  "Doc answer %X DONE\n",bits;
}
DocAnswerProbe;
