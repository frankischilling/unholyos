// EdReplace clears CEdFindText before reading either argument in
// Terry A. Davis's Adam/DolDoc/DocFind.HC. The strings can alias that record.
U0 DocFindStorage()
{
  CDoc *doc=DocNew;
  CEdFindText *f=doc->find_replace,saved;
  I64 i,n,want,count=0,lines=0,settings=0;
  U8 *src,*dst,*expected,*s,long_text[145];

  MemSet(long_text,'A',144);
  long_text[144]=0;
  for (i=0;i<12;i++) {
    DocRst(doc,TRUE);
    DocPrint(doc,"red blue red");
    DocTop(doc);
    DocRecalc(doc);
    MemSet(f,0x53,sizeof(CEdFindText));
    StrCpy(f->find_text,"red");
    StrCpy(f->replace_text,"blue");
    MemCpy(&saved,f,sizeof(CEdFindText));
    src="red";
    dst="new";
    want=2;
    expected="red blue red";
    switch (i) {
      case 0: expected="new blue new"; break;
      case 1: src=f->find_text; want=0; break;
      case 2: dst=f->replace_text; expected=" blue "; break;
      case 3: src="blue"; dst=f->find_text; want=1; break;
      case 4: dst=f->find_text+1; expected="ed blue ed"; break;
      case 5: src=f->find_text; dst=f->replace_text; want=0; break;
      case 6: src="blue"; dst=f->replace_text+1; want=1; expected="red  red"; break;
      case 7: src=long_text; want=-1; break;
      case 8: dst=long_text; want=-1; break;
      case 9: src=long_text+1; want=0; break;
      case 10: src="blue"; dst=long_text+1; want=1;
        expected=MStrPrint("red %s red",dst);
        break;
      case 11: src=""; want=0; break;
    }
    if (i&1) DocLock(doc);
    n=EdReplace(doc,src,dst,FALSE);
    if (n==want) Bts(&count,i);
    if (!MemCmp(f,&saved,sizeof(CEdFindText)) &&
        (i&1 && doc->owning_task==Fs || !(i&1) && !doc->owning_task))
      Bts(&settings,i);
    if (i&1) DocUnlock(doc);
    s=DocScanLine(doc,doc->head.next);
    if (!StrCmp(s,expected)) Bts(&lines,i);
    Free(s);
    if (i==10) Free(expected);
  }
  DocDel(doc);
  "Find storage %X %X %X DONE\n",count,lines,settings;
}
DocFindStorage;
