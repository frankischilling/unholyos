// Check the macro commands from Terry A. Davis's Adam/DolDoc/DocMacro.HC.
Bool MacroEntry(U8 *name,I64 row,I64 kind,I64 argc=-1)
{
  CHashFun *f=HashFind(name,Fs->hash_table,kind);
  U8 *link=MStrPrint("MN:%s",name),*file=NULL;
  I64 line=0,flags=0;
  Bool ok=FALSE;
  if (argc>0) flags=1<<Ff_RET1;
  if (f && !(f->type&HTF_PUBLIC) && f->idx && !StrCmp(f->idx,"DolDoc/Misc") &&
      f->src_link && StrMatch("/Adam/DolDoc/DocMacro.HC",f->src_link) &&
      (argc<0 || f->exe_addr && f->arg_cnt==argc && f->flags==flags) &&
      EdLinkCvt(link,&file,,&line,EDF_BAIL)==LK_FILE_LINE &&
      file && StrMatch("/Adam/DolDoc/DocMacro.HC",file) && line==row)
    ok=TRUE;
  if (!ok) "Bad macro entry %s\n",name;
  Free(file);
  Free(link);
  return ok;
}

U0 MacroCommands()
{
  CJob head,*a=CAlloc(sizeof(CJob)),*b=CAlloc(sizeof(CJob)),
    *c=CAlloc(sizeof(CJob)),*d=CAlloc(sizeof(CJob));
  CMacroTmp *t;
  U8 *st;
  I64 bits=0,links=0;
  if (MacroEntry("captured_macro_name",3,HTT_GLBL_VAR)) links++;
  if (MacroEntry("sys_macro_repeat_n",6,HTT_GLBL_VAR)) links++;
  if (MacroEntry("SysMacroStripKey",8,HTT_FUN,3)) links++;
  if (MacroEntry("MT_NULL",25,HTT_DEFINE_STR)) links++;
  if (MacroEntry("MT_MSG",26,HTT_DEFINE_STR)) links++;
  if (MacroEntry("MT_CHAR",27,HTT_DEFINE_STR)) links++;
  if (MacroEntry("CMacroTmp",29,HTT_CLASS)) links++;
  if (MacroEntry("Cmd2MT",36,HTT_FUN,1)) links++;
  if (MacroEntry("SysMacro2Str",53,HTT_FUN,1)) links++;
  if (MacroEntry("PlaySysMacro",105,HTT_FUN,1)) links++;
  if (MacroEntry("EdInsCapturedMacro",122,HTT_FUN,0)) links++;
  if (MacroEntry("SM_RECORD",132,HTT_DEFINE_STR)) links++;
  if (MacroEntry("SM_INS",133,HTT_DEFINE_STR)) links++;
  if (MacroEntry("SM_PLAY",134,HTT_DEFINE_STR)) links++;
  if (MacroEntry("SM_REPEAT_N",135,HTT_DEFINE_STR)) links++;
  if (MacroEntry("SM_STOP",136,HTT_DEFINE_STR)) links++;
  if (MacroEntry("PopUpMacroMenu",138,HTT_FUN,0)) links++;
  if (MacroEntry("MacroTask",176,HTT_FUN,1)) links++;
  if (MacroEntry("EdMacroUtil",207,HTT_FUN,0)) links++;
  if (sizeof(CMacroTmp)==168 && MT_NULL==0 && MT_MSG==1 && MT_CHAR==2 &&
      SM_RECORD==0 && SM_INS==1 && SM_PLAY==2 && SM_REPEAT_N==3 && SM_STOP==4)
    bits|=1;
  QueInit(&head);
  st=SysMacro2Str(&head);
  if (st && !*st) bits|=2;
  Free(st);
  a->job_code=b->job_code=c->job_code=d->job_code=JOBT_MSG;
  a->msg_code=b->msg_code=d->msg_code=MSG_KEY_DOWN;
  c->msg_code=MSG_KEY_UP;
  a->aux1='A'; b->aux1='B'; c->aux1='A'; c->aux2=0x123456789;
  d->aux1='C';
  t=Cmd2MT(a);
  if (t && !t->next && !t->last && t->type==MT_CHAR &&
      t->buf-t(U8 *)==24 && !StrCmp(t->buf,"A")) bits|=4;
  Free(t);
  t=Cmd2MT(c);
  if (t && t->type==MT_MSG && !StrCmp(t->buf,"Msg(0x3,0x41,0x123456789);"))
    bits|=8;
  Free(t);
  QueIns(a,head.last); QueIns(b,head.last);
  QueIns(c,head.last); QueIns(d,head.last);
  st=SysMacro2Str(&head);
  if (!StrCmp(st,"\"AB\";Msg(0x3,0x41,0x123456789);\"C\";") &&
      head.next==a && head.last==d && c->last==b) bits|=16;
  Free(st);
  SysMacroStripKey(&head,'A',0);
  st=SysMacro2Str(&head);
  if (!StrCmp(st,"\"BC\";")) bits|=32;
  Free(st);
  b->job_code=0;
  b->aux2=77;
  SysMacroStripKey(&head,0,77);
  if (head.next==d && d->last==&head) bits|=64;
  d->aux1='"';
  t=Cmd2MT(d);
  if (t && t->type==MT_CHAR && !StrCmp(t->buf,"\\\"")) bits|=128;
  Free(t);
  QueRem(d);
  JobDel(d);
  "Macro commands %X %d DONE\n",bits,links;
}
MacroCommands;
