// Include stack and quoted chunks from Terry A. Davis's Compiler/Lex.HC.
#ifaot
import CLexFile *LexFilePush(CCmpCtrl *cc);
import CLexFile *LexFilePop(CCmpCtrl *cc);
import U0 LexBackupLastChar(CCmpCtrl *cc);
import U0 LexIncludeStr(CCmpCtrl *cc,U8 *name,U8 *src,Bool actual_file);
import CDoc *LexDocRead(U8 *name,I64 flags);
import Bool LexDollar(CCmpCtrl *cc,CDoc *doc,CDocEntry *doc_e);
import I64 LexInStr(CCmpCtrl *cc,U8 *buf,I64 size,Bool *done);
#else
extern CLexFile *LexFilePush(CCmpCtrl *cc);
extern CLexFile *LexFilePop(CCmpCtrl *cc);
extern U0 LexBackupLastChar(CCmpCtrl *cc);
extern U0 LexIncludeStr(CCmpCtrl *cc,U8 *name,U8 *src,Bool actual_file);
extern CDoc *LexDocRead(U8 *name,I64 flags);
extern Bool LexDollar(CCmpCtrl *cc,CDoc *doc,CDocEntry *doc_e);
extern I64 LexInStr(CCmpCtrl *cc,U8 *buf,I64 size,Bool *done);
#endif

U0 LexStreamProbe()
{
  CCmpCtrl *cc;
  CLexFile *parent,*child;
  CDoc *doc;
  CDocEntry *entry;
  U8 buf[12],*src,*pos;
  Bool done;
  I64 res=0,used=Fs->data_heap->used_u8s,i;
  cc=CmpCtrlNew("Name+4;",CCF_DONT_FREE_BUF);
  parent=cc->lex_include_stk;
  Lex(cc);
  pos=cc->cur_buf_ptr;
  child=LexFilePush(cc);
  if (child==cc->lex_include_stk && child->next==parent && !child->depth &&
      !child->line_num && !child->buf && !child->full_name &&
      cc->cur_buf_ptr==pos && cc->flags&CCF_USE_LAST_U16)
    res|=1;
  if (LexFilePop(cc)==parent && parent->depth==-1)
    res|=2;
  LexBackupLastChar(cc);
  if (parent->last_U16=='+' && parent->buf_ptr==pos &&
      !(cc->flags&CCF_USE_LAST_U16))
    res|=4;
  cc->flags|=CCF_USE_LAST_U16;
  src=StrNew("Child;");
  LexIncludeStr(cc,"B:/Child.HC",src,TRUE);
  child=cc->lex_include_stk;
  if (child->buf==src && child->line_start==src && child->buf_ptr==src &&
      cc->cur_buf_ptr==src && child->line_num==1 && child->next==parent &&
      !StrCmp(child->full_name,"B:/Child.HC"))
    res|=8;
  LexIncludeStr(cc,"ignored",StrNew("1;"),FALSE);
  if (cc->lex_include_stk->depth==1 &&
      !StrCmp(cc->lex_include_stk->full_name,parent->full_name) &&
      Lex(cc)==TK_I64 && cc->cur_i64==1 && Lex(cc)==';')
    res|=16;
  if (Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"Child") && Lex(cc)==';' &&
      Lex(cc)=='+' && cc->lex_include_stk==parent && Lex(cc)==TK_I64 &&
      cc->cur_i64==4 && Lex(cc)==';')
    res|=32;
  if (!LexFilePop(cc) && !LexFilePop(cc) && !cc->lex_include_stk)
    res|=64;
  parent=LexFilePush(cc);
  if (parent->depth==-1 && !parent->next)
    res|=128;
  CmpCtrlDel(cc);
  if (Fs->data_heap->used_u8s==used)
    res|=256;

  cc=CmpCtrlNew("ab\\x41\\0Z\";",CCF_DONT_FREE_BUF);
  pos=cc->cur_buf_ptr;
  MemSet(buf,0x55,sizeof(buf));
  if (!LexInStr(cc,buf,1,&done) && !done && cc->cur_buf_ptr==pos && buf[0]==0x55)
    res|=512;
  if (LexInStr(cc,buf,4,&done)==3 && !done && !MemCmp(buf,"abA",3) &&
      buf[3]==0x55)
    res|=1024;
  if (LexInStr(cc,buf,4,&done)==3 && done && !MemCmp(buf,"\0Z",3) &&
      LexGetChar(cc)==';')
    res|=2048;
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("\\xFq\\w\\d",CCF_DONT_FREE_BUF);
  if (LexInStr(cc,buf,sizeof(buf),&done)==6 && done &&
      !MemCmp(buf,"\x0Fq\\w\d",6))
    res|=4096;
  CmpCtrlDel(cc);

  src=MAlloc(2*STR_LEN+4);
  src[0]='"';
  for (i=1;i<=2*STR_LEN;i++) src[i]='a';
  src[i++]='"';
  src[i++]=';';
  src[i]=0;
  cc=CmpCtrlNew(src);
  if (Lex(cc)==TK_STR && cc->cur_str_len==2*STR_LEN+1 &&
      !MemCmp(cc->cur_str,src+1,2*STR_LEN) && !cc->cur_str[2*STR_LEN] &&
      Lex(cc)==';')
    res|=8192;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("X",CCF_DONT_FREE_BUF);
  doc=LexDocRead("B:/NoStream.HC",DOCF_DBL_DOLLARS);
  DocPrint(doc,"Hello");
  DocRecalc(doc);
  entry=doc->head.next;
  while (entry!=doc && entry->type_u8!=DOCT_TEXT)
    entry=entry->next;
  pos=cc->cur_buf_ptr;
  if (entry!=doc && doc->flags&DOCF_DBL_DOLLARS &&
      !LexDollar(cc,doc,entry) && !cc->dollar_buf)
    res|=16384;
  cc->flags|=CCF_IN_QUOTES;
  if (entry!=doc && LexDollar(cc,doc,entry) && cc->dollar_cnt==2 &&
      cc->dollar_buf && cc->dollar_buf[0]=='\d' && cc->cur_buf_ptr==pos)
    res|=32768;
  cc->flags&=~CCF_IN_QUOTES;
  parent=cc->lex_include_stk;
  LexAttachDoc(cc,,doc);
  if (cc->lex_include_stk->flags&LFSF_DOC && LexGetChar(cc)=='H' &&
      LexFilePop(cc)==parent)
    res|=65536;
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("\d\d\dA\d\";",CCF_DONT_FREE_BUF);
  if (LexInStr(cc,buf,3,&done)==2 && !done && !MemCmp(buf,"\d\d",2) &&
      cc->dollar_cnt==1 && cc->flags&CCF_USE_LAST_U16 &&
      LexInStr(cc,buf,4,&done)==3 && done && !MemCmp(buf,"A\d",3) &&
      !cc->dollar_cnt && LexGetChar(cc)==';')
    res|=131072;
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("'1234567\\'';",CCF_DONT_FREE_BUF);
  if (Lex(cc)==TK_CHAR_CONST && cc->cur_i64==0x2737363534333231 &&
      LexGetChar(cc)=='\'' && LexGetChar(cc)==';')
    res|=262144;
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("'12345678';",CCF_DONT_FREE_BUF);
  if (Lex(cc)==TK_CHAR_CONST && cc->cur_i64==0x3837363534333231 &&
      LexGetChar(cc)==';')
    res|=524288;
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("ab\x05c\x1Fz\n\xFE\";",CCF_DONT_FREE_BUF);
  if (LexInStr(cc,buf,3,&done)==2 && !done && cc->last_U16=='b' &&
      LexInStr(cc,buf+2,9,&done)==6 && done && !MemCmp(buf,"abc z\n\xFE",8) &&
      cc->lex_include_stk->line_num==2 && LexGetChar(cc)==';')
    res|=1048576;
  CmpCtrlDel(cc);
  "Lex stream %X DONE\n",res;
}
LexStreamProbe;
