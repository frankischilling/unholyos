Bool DocCodeFileLine(U8 *link,U8 *expected,I64 expected_line)
{
  U8 *filename;
  I64 line;
  Bool matches;
  ToFileLine(link,&filename,&line);
  matches=filename && !StrCmp(filename,expected) && line==expected_line;
  Free(filename);
  return matches;
}

Bool DocCodeIndentVector()
{
  CQueVectU8 *indent=QueVectU8New(5);
  Bool matches;
  QueVectU8Put(indent,4,12);
  QueVectU8Put(indent,5+QUE_VECT_U8_CNT,255);
  matches=sizeof(CQueVectU8)==552 && offset(CQueVectU8.total_cnt)==16 &&
    offset(CQueVectU8.body)==40 && indent->min_idx==5 &&
    indent->total_cnt==513 && indent->node_cnt==512 &&
    indent->next==indent->last && indent->last->node_cnt==1 &&
    indent->body[511]==0 && indent->last->body[0]==255 &&
    QueVectU8Get(indent,517)==255;
  QueVectU8Del(indent);
  return matches;
}

U0 DocCodeLexProbe()
{
  I64 checks=0;
  CCmpCtrl *cc;
  CLexFile *file;
  CBlkDev *bd;
  CDoc *doc;
  CDocEntry *entry;
  U8 *src="I64 DocCodeLoadOnly() {return 42;}\nthrow('Test',TRUE);\n";

  cc=CmpCtrlNew("if\nelse + OrdinaryName",CCF_DONT_FREE_BUF|CCF_KEEP_NEW_LINES);
  if (offset(CCmpCtrl.hash_entry)==216 &&
      Lex(cc)==TK_IDENT && PrsKeyWord(cc)==KW_IF && cc->hash_entry &&
      cc->hash_entry->type&HTT_KEYWORD)
    checks|=1;
  if (Lex(cc)=='\n' && PrsKeyWord(cc)==-1)
    checks|=2;
  if (Lex(cc)==TK_IDENT && PrsKeyWord(cc)==KW_ELSE)
    checks|=4;
  if (Lex(cc)=='+' && PrsKeyWord(cc)==-1 &&
      Lex(cc)==TK_IDENT && PrsKeyWord(cc)==-1)
    checks|=8;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("try\ncatch",CCF_DONT_FREE_BUF);
  if (Lex(cc)==TK_IDENT && PrsKeyWord(cc)==KW_TRY &&
      Lex(cc)==TK_IDENT && PrsKeyWord(cc)==KW_CATCH)
    checks|=16;
  CmpCtrlDel(cc);

  if (KW_INCLUDE==0 && KW_NOARGPOP==47 && SEMA_FIX==20)
    checks|=32;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite("B:/DocCodeLoadOnly.HC",src,StrLen(src))) {
    try {
      if (ExeFile2("B:/DocCodeLoadOnly.HC",CCF_JUST_LOAD)==TRUE &&
          ExePutS("DocCodeLoadOnly();")==42)
        checks|=64;
    } catch {
      Fs->catch_except=TRUE;
    }
  }
  doc=DocNew("B:/CodeLexEdit.HC");
  DocPrint(doc,"skip while 1\n");
  DocRecalc(doc);
  entry=doc->head.next;
  cc=CmpCtrlNew(,CCF_KEEP_NEW_LINES|CCF_DONT_FREE_BUF,doc->filename.name);
  file=cc->lex_include_stk;
  Free(file->full_name);
  LexAttachDoc(cc,file,doc,,entry,5);
  if (sizeof(CLexFile)==80 && offset(CLexFile.next)==0 &&
      offset(CLexFile.full_name)==40 && offset(CLexFile.cur_entry)==64 &&
      offset(CLexFile.pad)==77 && !file->next && file->doc==doc &&
      file->cur_entry==entry && file->buf_ptr==entry->tag &&
      file->full_name!=doc->filename.name &&
      !StrCmp(file->full_name,doc->filename.name) &&
      Lex(cc)==TK_IDENT && PrsKeyWord(cc)==KW_WHILE)
    checks|=128;
  CmpCtrlDel(cc);
  DocDel(doc);
  if (DocCodeFileLine("FL:B:/With,Comma.HC,-3","B:/With,Comma.HC",-3) &&
      DocCodeFileLine("FL:42","",42) && DocCodeFileLine(NULL,"",0))
    checks|=256;
  if (DocCodeIndentVector)
    checks|=512;
  "Doc code lex %X DONE\n",checks;
}

DocCodeLexProbe;
