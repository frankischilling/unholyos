// Exercise Terry A. Davis's Adam/AHash.HC and Adam/ADefine.HC.
Bool HelpTextIs(CTask *task,CHash *h,U8 *link,U8 *expected)
{
  U8 *text=HelpComment(task,h,link);
  Bool ok=text && !StrCmp(text,expected);
  Free(text);
  return ok;
}

U0 HelpCommentProbe()
{
  I64 bits=0;
  CHashFun f;
  CTask *task;
  CDoc *old;
  U8 *src="public U0 Sample()\n"
          "{ //   first   line\twith tabs    \n"
          "  return; /* body comment */\n"
          "}\n"
          "public   I64   number\n"
          "extern U0 Other(); // extern text\n";
  U8 *link=StrNew("FL:B:/Comment.HC,1");
  FileWrite("B:/Comment.HC",src,StrLen(src));
  task=User;
  TaskWait(task);
  LBtr(&task->display_flags,DISPLAYf_SHOW);
  old=DocPut(task);
  MemSet(&f,0,sizeof(CHashFun));
  f.type=HTT_FUN;
  if (HelpTextIs(task,&f,link,"first line with tabs")) bits|=1;
  Bts(&f.flags,Ff__EXTERN);
  if (HelpTextIs(task,&f,link,"body comment */")) bits|=2;
  f.flags=1<<Ff_INTERNAL;
  if (HelpTextIs(task,&f,"FL:B:/Comment.HC,6","extern text")) bits|=4;
  f.type=HTT_GLBL_VAR;
  if (HelpTextIs(task,&f,"FL:B:/Comment.HC,5","I64 number")) bits|=8;
  if (old==DocPut(task) && !Bt(&task->display_flags,DISPLAYf_SHOW) &&
      !StrCmp(link,"FL:B:/Comment.HC,1")) bits|=16;
  Free(link);
  Kill(task);

  DefineLoad("DD_OS_NAME_VERSION","test");
  DefineLoad("DD_JIFFY_HZ","test");
  DefineLoad("DD_TEMPLEOS_LOC","test");
  LoadDocDefines;
  if (!StrCmp(Define("DD_OS_NAME_VERSION"),"TempleOS V5.03") &&
      DefineCnt("DD_OS_NAME_VERSION")==-1) bits|=32;
  if (!StrCmp(Define("DD_JIFFY_HZ"),"1000Hz") &&
      !StrCmp(Define("DD_TEMPLEOS_LOC"),"80,849")) bits|=64;
  if (HDR_NUM==16 && !StrCmp(Define("HDR_NUM"),"16")) bits|=128;
  "Help comments %X DONE\n",bits;
}
HelpCommentProbe;
