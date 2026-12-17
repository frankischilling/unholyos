// Adam/AHash.HC, Terry A. Davis, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c.
class HelpRow
{
  CHashGeneric *h;
  U8 *idx;
};

Bool HelpReportText(U8 *name,U8 *text)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN),row;
  CHashTable *table;
  CDoc *doc;
  CDocEntry *e;
  Bool found=FALSE;
  if (!f) return FALSE;
  if (!f->src_link) return FALSE;
  MemCpy(&row,f,sizeof(CHashFun));
  row.idx="Probe";
  row.next=NULL;
  table=HashTableNew(1);
  table->body[0]=&row;
  doc=DocNew;
  Who("+p-r",table,"Probe",doc);
  for (e=doc->head.next;e!=doc;e=e->next)
    if (e->de_flags&DOCEF_TAG && e->tag && StrMatch(text,e->tag)) found=TRUE;
  table->body[0]=NULL;
  HashTableDel(table);
  DocDel(doc);
  return found;
}

U0 HelpSymbolsProbe()
{
  CHashClass *c=HashFind("CWho",Fs->hash_table,HTT_CLASS);
  CHashFun *cnt=HashFind("HelpIndexCnt",Fs->hash_table,HTT_FUN);
  CHashFun *next=HashFind("HelpIndexStr",Fs->hash_table,HTT_FUN);
  CHashFun *f;
  I64 (*count)(U8 *ptr,U8 *idx),(*cmp)(HelpRow *a,HelpRow *b);
  U8 *(*get)(U8 **ptr,U8 *idx);
  U8 *p=StrNew("One;Hash/System;Hash;Last"),*cursor=p,*s,*t;
  HelpRow a,b;
  CHashGeneric x,y;
  I64 bits=0;
  if (c)
    if (c->size==16 && !(c->type&HTF_PUBLIC) && MemberFind("idx",c)->offset==8)
      bits|=1;
  if (cnt && next) {
    count=HashVal(cnt);
    get=HashVal(next);
    if ((*count)(p,"Hash")==2 && (*count)(p,"")==4) bits|=2;
    s=(*get)(&cursor,"Hash");
    t=(*get)(&cursor,"Hash");
    if (!StrCmp(s,"Hash/System") && !StrCmp(t,"Hash") && !StrCmp(cursor,"Last") &&
        !StrCmp(p,"One;Hash/System;Hash;Last")) bits|=4;
    if (!(*get)(&cursor,"Hash") && !*cursor) bits|=8;
    Free(s);
    Free(t);
  }
  Free(p);
  a.h=&x;
  b.h=&y;
  x.type=y.type=HTT_FRAME_PTR;
  x.str="Apple";
  y.str="Bee";
  x.user_data0=47;
  y.user_data0=5;
  if (f=HashFind("HashEntriesCompare",Fs->hash_table,HTT_FUN)) {
    cmp=HashVal(f);
    if ((*cmp)(&a,&b)<0 && (*cmp)(&b,&a)>0) bits|=16;
  }
  if (f=HashFind("HashEntriesCompare2",Fs->hash_table,HTT_FUN)) {
    cmp=HashVal(f);
    if ((*cmp)(&a,&b)==42 && (*cmp)(&b,&a)==-42) bits|=32;
  }
  if (f=HashFind("HashEntriesCompare3",Fs->hash_table,HTT_FUN)) {
    cmp=HashVal(f);
    a.idx=b.idx="Hash";
    y.type=HTT_HELP_FILE;
    if ((*cmp)(&a,&b)>0 && (*cmp)(&b,&a)<0) bits|=64;
  }
  if (HelpReportText("CPURep","Report number of cores and clock freq.")) bits|=128;
  if (HelpReportText("Who","Dump hash symbol table.")) bits|=256;
  "Help symbols %X DONE\n",bits;
}
HelpSymbolsProbe;
