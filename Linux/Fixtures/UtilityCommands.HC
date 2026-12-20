// Direct calls to Terry A. Davis's Adam/Opt/Utils routines.
Bool UtilFileIs(U8 *path,U8 *text)
{
  I64 size;
  U8 *data=FileRead(path,&size);
  Bool same=data && size==StrLen(text) && !MemCmp(data,text,size);
  Free(data);
  return same;
}

U0 UtilAddBin(CDoc *doc,U8 ch)
{
  CDocBin *b=CAlloc(sizeof(CDocBin),doc->mem_task);
  b->num=7;
  b->size=b->use_cnt=1;
  b->data=CAlloc(1,doc->mem_task);
  b->data[0]=ch;
  QueIns(b,doc->bin_head.last);
}

U0 UtilityCommands()
{
  CDoc *a=DocNew,*b=DocNew,*doc;
  CDocEntry *x[2],*y[2],*e;
  CDirEntry first,second;
  I64 flags=DF_NO_MORE_PMTS_THIS_FILE|DF_REMAINDER_ALL_FILE2,
      bits=0,col=3,fuf=0,size;
  U8 *name="B:/One.TXT",*tree="B:/Tree.DD",*buf,cursor[4];

  DocPrint(a,"Alpha");
  DocPrint(b,"Beta");
  x[0]=a->head.next;
  y[0]=b->head.next;
  x[0]->user_data=y[0]->user_data=0;
  x[1]=a;
  y[1]=b;
  if (DiffEntriesCompare(x[0],y[0])<0 && DEPtrCompare(y,x)>0 &&
      !DiffBins(a,b)) bits|=1;
  if (!DiffSub(a,&flags,0,1,0,1,1,1,x,x,x,x) && !(flags&DF_MODIFIED))
    bits|=2;
  if (DiffSub(a,&flags,0,1,0,1,1,1,x,y,x,y) && flags&DF_MODIFIED &&
      !StrCmp(a->head.next->tag,"Beta") && a->head.next!=y[0]) bits|=4;
  x[0]=a->head.next;
  flags=DF_NO_MORE_PMTS_THIS_FILE|DF_REMAINDER_ALL_FILE2;
  DiffSel(a,&flags,0,1,0,0,1,1,x,y);
  if (flags&DF_MODIFIED && a->head.next==a) bits|=8;
  UtilAddBin(a,42);
  UtilAddBin(b,42);
  UtilAddBin(b,43);
  if (!DiffBins(a,b) && DiffBins(b,a)) bits|=65536;
  DocDel(a);
  DocDel(b);

  MemSet(&first,0,sizeof(CDirEntry));
  MemSet(&second,0,sizeof(CDirEntry));
  StrCpy(first.name,"ONE");
  StrCpy(second.name,"ONE");
  first.user_data(F64)=25.0;
  second.user_data(F64)=30.0;
  if (MGFind(&first,&second)==&second && ZRepCompare(&first,&second)==1 &&
      ZRepCompare(&second,&first)==-1) bits|=16;
  flags=0;
  Merge2(&first,&second,&fuf,&flags);
  StrCpy(second.name,"one");
  if (!MGFind(&first,&second) && !flags && !fuf) bits|=32;
  if (DS_USE_FILE1==0 && DS_USE_FILE2==1 && DS_REMAINDER_1==2 &&
      DS_REMAINDER_2==3 && DS_ABORT_FILE==4 && FND_REPLACE==0 &&
      FND_SKIP==1 && FND_ALL==2 && FND_ED==3 && FND_ABORT_FILE==4 &&
      FND_SKIP_FILE==5) bits|=64;

  FileWrite(name,"aba aba\n",8);
  fuf=FUF_CANCEL|FUF_REPLACE|FUF_ALL;
  if (!FindFile("aba",name,&fuf,"b") && UtilFileIs(name,"aba aba\n"))
    bits|=128;
  doc=DocNew;
  if (DocWordsFile(doc,name,char_bmp_alpha)==2 && LongLinesFile(name,6)==1 &&
      !LongLinesFile(name,7)) bits|=256;
  DocDel(doc);
  fuf=FUF_REPLACE|FUF_ALL;
  if (FindFile("aba",name,&fuf,"z")==2 && UtilFileIs(name,"z z\n"))
    bits|=512;
  SUFile(name,SUF_TO_UPPER,0.0);
  if (UtilFileIs(name,"Z Z\n")) bits|=1024;

  cursor[0]='x'; cursor[1]=5; cursor[2]='y'; cursor[3]='\n';
  FileWrite(name,cursor,4);
  CursorRemFile(name);
  if (UtilFileIs(name,"xy\n")) bits|=2048;
  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocTreeMake(doc,"Root");
  buf=DocSave(doc,&size);
  FileWrite(tree,buf,size);
  Free(buf);
  DocDel(doc);
  CollapseFile(tree);
  doc=DocRead(tree);
  if (DocTreeFind(doc,"Root",&e) && e->de_flags&DOCEF_CHECKED_COLLAPSED)
    bits|=4096;
  DocDel(doc);

  doc=DocNew;
  TXTPutS(doc,"\tab",&col);
  if (col==10 && !LinkChkDoc(doc,&fuf) && !LinkChkFile(name,&fuf))
    bits|=8192;
  DocDel(doc);
  doc=DocNew;
  e=DocPrint(doc,"$$LK,\"No.HC.Z\",A=\"FI:B:/No.HC.Z\"$$");
  if (DocOptEntry(doc,e,FUF_RISKY)==2 && !StrCmp(e->tag,"No.HC") &&
      !StrCmp(e->aux_str,"FI:B:/No.HC") && !DocOptDoc(doc,0)) bits|=16384;
  DocDel(doc);
  if (!DocOptFile(name,0) && !DocOptLst(FilesFind(name),0)) bits|=32768;
  first.user_data(F64)=30.75;
  if (!ZRepCompare(&first,&second)) bits|=131072;
  "Utility commands %X DONE\n",bits;
}
UtilityCommands;
