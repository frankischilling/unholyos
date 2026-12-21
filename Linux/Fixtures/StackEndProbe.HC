// Exercise Terry A. Davis's Kernel/KDbg.HC with storage above the stack limit.
U0 StackEndProbe()
{
  CTask *t=CAlloc(sizeof(CTask));
  CTaskStk *s=CAlloc(sizeof(CTaskStk)+40*sizeof(U64));
  U64 *p=&s->stk_base;
  U8 *text,*line;
  I64 checks=0;
  CDoc *save=Fs->put_doc,*doc=DocNew;
  t->addr=t;
  t->task_signature=TASK_SIGNATURE_VAL;
  t->hash_table=Fs->hash_table;
  t->stk=s;
  s->stk_size=4*sizeof(U64);
  t->rsp=&p[4];
  t->rip=HashVal(HashFind("_RET",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  t->rbp=&p[0];
  p[0]=&p[3];
  p[3]=&p[4];
  p[4]=0x123456;
  p[5]=0x654321;
  p[35]=0xABCD1234;
  if (ChkOnStk(&p[4],t) && !ChkOnStk(&p[5],t))
    checks|=1;
  if (t->rip && TaskCaller(t,0,TRUE)==p[4])
    checks|=2;
  if (TaskCaller(t,2,TRUE)==p[4])
    checks|=4;
  if (TaskCaller(t,3,TRUE)==p[5])
    checks|=8;
  if (!TaskCaller(t,4,TRUE))
    checks|=0x10;
  t->rbp=&p[5];
  if (!TaskCaller(t,1,TRUE))
    checks|=0x20;
  t->rbp=&p[4];
  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  StkRep(t);
  CallerRep(,t);
  Fs->put_doc=save;
  text=DocSave(doc);
  line=MStrPrint("%08X:%08tX:",&p[5],p[5]);
  if (StrMatch(line,text))
    checks|=0x40;
  if (StrMatch("[RSP+00F8]: 00000000ABCD1234",text))
    checks|=0x80;
  Free(line);
  Free(text);
  DocDel(doc);
  Free(s);
  Free(t);
  "Stack end %X DONE\n",checks;
}

StackEndProbe;
