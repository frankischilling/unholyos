// Terry A. Davis's Ed in Adam/DolDoc/DocEd.HC builds these pages even
// under EDF_BAIL. Let the child task release its pages when it exits.
class CEdPageTest
{
  U8 *link;
  CHashGeneric *word;
  I64 flags,hits,held;
  Bool opened;
};

U0 EdPageChild(CEdPageTest *p)
{
  // Spawn starts in Home even when the parent selected the RAM drive.
  Cd("B:/");
  I64 hits=p->word->use_cnt,before=TaskMemUsed;
  p->opened=Ed(p->link,EDF_BAIL|p->flags);
  p->held=TaskMemUsed-before;
  p->hits=p->word->use_cnt-hits;
}

Bool EdPageCheck(CHashGeneric *word,U8 *link,I64 num,I64 hits,Bool help=FALSE)
{
  CEdPageTest page;
  CTask *task;
  I64 i,size;
  CDoc *doc=DocNew;
  if (help)
    DocHelpIdx(doc,"PageProbe/NoMatch");
  else
    ACDDefsPut(doc,"Apple",num);
  size=DocSize(doc);
  DocDel(doc);
  for (i=0;i<2;i++) {
    MemSet(&page,0,sizeof(page));
    page.link=link;
    page.flags=i*EDF_WAS_WRITE;
    page.word=word;
    task=Spawn(&EdPageChild,&page,"Page",-1,Fs);
    if (!task) return FALSE;
    DeathWait(&task);
    if (page.held!=size || page.hits!=hits || page.opened!=!i) {
      "Page %s %d bytes %d/%d hits %d/%d opened %d\n",
            link,i,page.held,size,page.hits,hits,page.opened;
      return FALSE;
    }
  }
  return TRUE;
}

U0 EdPageProbe()
{
  CHashTable *saved=ac.hash_table;
  CHashGeneric *apple=ACAlloc(sizeof(CHashGeneric)+6);
  I64 bits=0;
  U8 *dir=DirCur;
  apple->str=apple+1;
  StrCpy(apple->str,"APPLE");
  apple->type=HTT_DICT_WORD;

  // ACReloadProbe wrote two definitions to the B drive.
  Cd("B:/");
  ac.hash_table=HashTableNew(16,adam_task);
  HashAdd(apple,ac.hash_table);
  try {
    if (EdPageCheck(apple,"DN:Apple",-1,1)) bits|=1;
    if (EdPageCheck(apple,"dn:Apple,1",1,3)) bits|=2;
    if (EdPageCheck(apple,"Dn:Apple,2",2,3)) bits|=4;
    if (EdPageCheck(apple,"dN:Apple,3",3,3)) bits|=8;
    if (EdPageCheck(apple,"DN:Apple,0",0,3)) bits|=16;
    if (EdPageCheck(apple,"HI:PageProbe/NoMatch",0,0,TRUE)) bits|=32;
  } catch {
    Fs->catch_except=TRUE;
    bits=0;
  }
  HashTableDel(ac.hash_table);
  ac.hash_table=saved;
  Cd(dir);
  Free(dir);
  "Ed pages %X DONE\n",bits;
}
EdPageProbe;
