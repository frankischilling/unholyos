#define SEARCH_ONLY_HERE 1
#define SEARCH_REPEAT_HERE 2

U8 *search_demo_words_saved,*search_demo_words;
I64 search_demo_size_saved;

U8 *SearchDemoWord(U8 *at,U8 *word)
{
  *at++=ACD_WORD_CHAR;
  StrCpy(at,word);
  at+=StrLen(word)+1;
  *at++=0;
  *at++=0;
  return at;
}

U0 SearchDemoPhoneStart()
{
  U8 *at;
  search_demo_words=CAlloc(128);
  at=SearchDemoWord(search_demo_words,"Ball");
  at=SearchDemoWord(at,"Bar");
  at=SearchDemoWord(at,"Call");
  at=SearchDemoWord(at,"Cap");
  at=SearchDemoWord(at,"Zoo");
  search_demo_words_saved=acd.word_lst;
  search_demo_size_saved=acd.word_lst_size;
  acd.word_lst=search_demo_words;
  acd.word_lst_size=at-search_demo_words+1;
  "Search phone data %d\n",6*7;
}

U0 SearchDemoPhoneEnd()
{
  acd.word_lst=search_demo_words_saved;
  acd.word_lst_size=search_demo_size_saved;
  Free(search_demo_words);
}

I64 search_demo_count_saved;
CDoc *search_demo_word_doc,*search_demo_word_old;

U0 SearchDemoWordsStart()
{
  U8 *at;
  search_demo_words=CAlloc(128);
  at=SearchDemoWord(search_demo_words,"CQRCQ");
  at=SearchDemoWord(at,"WJPWR");
  at=SearchDemoWord(at,"XYHQR");
  search_demo_words_saved=acd.word_lst;
  search_demo_size_saved=acd.word_lst_size;
  search_demo_count_saved=acd.num_words;
  acd.word_lst=search_demo_words;
  acd.word_lst_size=at-search_demo_words+1;
  acd.num_words=3;
  Seed(12345);
}

U0 SearchDemoWordsEnd()
{
  acd.num_words=search_demo_count_saved;
  SearchDemoPhoneEnd;
  Seed(0);
}

U0 SearchDemoDictionaryStatus()
{
  "Vocab dict %d %d DONE\n",acd.num_words,!!acd.word_lst;
}

U0 SearchDemoWordDocStart()
{
  SearchDemoWordsStart;
  search_demo_word_old=DocPut;
  search_demo_word_doc=DocNew;
  Fs->put_doc=search_demo_word_doc;
}

U0 SearchDemoWordDocEnd()
{
  U8 *body,*p;
  I64 i,n,mask=0;
  U8 *words[3];
  words[0]="CQRCQ";
  words[1]="WJPWR";
  words[2]="XYHQR";
  Fs->put_doc=search_demo_word_old;
  body=DocSave(search_demo_word_doc);
  if (body && StrMatch("CQRCQDIXOVAVCVDOCXYR",body) &&
      StrMatch("UVQQJAPHBMHHSOUPBBIE",body))
    mask|=1;
  if (body)
    for (i=0;i<3;i++) {
      n=0;
      p=body;
      while (p=StrMatch(words[i],p)) {
        n++;
        p+=5;
      }
      if (n==2+(i==0)) // CQRCQ also occurs in the displayed grid.
        mask|=2<<i;
    }
  if (mask!=15 && body)
    "%Q\n",body;
  Free(body);
  DocDel(search_demo_word_doc);
  SearchDemoWordsEnd;
  "Word search %d DONE\n",mask;
}

U0 SearchDemoScan(U8 *source,Bool by_file=TRUE)
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  CDoc *old=DocPut,*doc=DocNew;
  U8 *text="SEARCH_ONLY_HERE\nSEARCH_REPEAT_HERE SEARCH_REPEAT_HERE\n"
      "XSEARCH_ONLY_HERE search_only_here\n",*body;
  I64 found=0;
  bd->max_blk=511;
  BlkDevAdd(bd,,FALSE,TRUE);
  FileWrite("B:/Evidence.DD",text,StrLen(text));
  Cd("B:/");
  if (FileOcc("SEARCH_ONLY_HERE","/*","+l-i+$$")==1)
    found|=1;
  Fs->put_doc=doc;
  if (by_file)
    ExeFile(source);
  else
    ExePutS(source);
  Fs->put_doc=old;
  Cd("T:/Home");
  body=DocSave(doc);
  if (body && StrMatch("SEARCH_ONLY_HERE",body))
    found|=2;
  if (body && (StrMatch("B:/Evidence.DD,1",body) ||
      StrMatch("B:/Evidence.DD,0001",body)))
    found|=4;
  if (body && !StrMatch("SEARCH_REPEAT_HERE",body))
    found|=8;
  if (found!=15 && body)
    "%Q\n",body;
  Free(body);
  DocDel(doc);
  "Search define %d DONE\n",found;
}

U0 SearchDemoMeasure()
{
  I64 lines=1024,passes=64,i,n,sum=0;
  U8 *line="seekword seekword other seekword\n",*text,*p;
  F64 start;
  n=StrLen(line);
  p=text=MAlloc(lines*n);
  for (i=0;i<lines;i++,p+=n)
    MemCpy(p,line,n);
  FileWrite("B:/Measure.TXT",text,lines*n);
  Free(text);
  start=tS;
  for (i=0;i<passes;i++)
    sum+=FileOcc("seekword","B:/Measure.TXT","-i+l");
  "Search matches %d %d DONE\n",sum,ToI64((tS-start)*1000000);
}
