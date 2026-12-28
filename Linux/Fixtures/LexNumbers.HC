// The operator tables are writable. The dollar convention is the default
// when there is no first pair. KEEP_AT_SIGN bypasses all three tables.
I64 LexPairs()
{
  CCmpCtrl *cc=CmpCtrlNew("\x24!1 \x24:2 \x24?3 \x24-4",CCF_DONT_FREE_BUF),
           *at=CmpCtrlNew("@!4",CCF_DONT_FREE_BUF|CCF_KEEP_AT_SIGN);
  I64 flags=GetRFlags,bits=0,a,b,c,d;
  CLI
  a=cmp.dual_U16_tokens1[36];
  b=cmp.dual_U16_tokens2[36];
  c=cmp.dual_U16_tokens3[36];
  d=cmp.dual_U16_tokens1['@'];
  cmp.dual_U16_tokens1[36]=TK_EQU_EQU<<16|'!';
  cmp.dual_U16_tokens2[36]=TK_NOT_EQU<<16|':';
  cmp.dual_U16_tokens3[36]=TK_ADD_EQU<<16|'?';
  cmp.dual_U16_tokens1['@']=TK_EQU_EQU<<16|'!';
  if (Lex(cc)==TK_EQU_EQU && cc->last_U16=='1' &&
      Lex(cc)==TK_I64 && cc->cur_i64==1) bits|=1;
  if (Lex(cc)==TK_NOT_EQU && cc->last_U16=='2' &&
      Lex(cc)==TK_I64 && cc->cur_i64==2) bits|=2;
  if (Lex(cc)==TK_ADD_EQU && cc->last_U16=='3' &&
      Lex(cc)==TK_I64 && cc->cur_i64==3) bits|=4;
  cmp.dual_U16_tokens1[36]='#'<<16|'-';
  if (Lex(cc)=='#' && cc->last_U16=='4' &&
      Lex(cc)==TK_I64 && cc->cur_i64==4) bits|=32;
  cmp.dual_U16_tokens1[36]=a;
  cmp.dual_U16_tokens2[36]=b;
  cmp.dual_U16_tokens3[36]=c;
  if (Lex(at)=='@' && at->last_U16=='!' && Lex(at)=='!' &&
      Lex(at)==TK_I64 && at->cur_i64==4) bits|=8;
  cmp.dual_U16_tokens1['@']=d;
  SetRFlags(flags);
  CmpCtrlDel(at);
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("\x24\x24 \x24ignored\x24 12 \x24",CCF_DONT_FREE_BUF);
  if (Lex(cc)==36 && Lex(cc)==TK_I64 && cc->cur_i64==12 &&
      Lex(cc)==36 && Lex(cc)==TK_EOF) bits|=16;
  CmpCtrlDel(cc);
  return bits;
}

I64 LexBufferedChars()
{
  U8 *src="A\x05\xFF\x1F\tB\nC";
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  I64 bits=0;
  Bool old;
  if (LexGetChar(cc)=='A' && cc->cur_buf_ptr==src+1 && cc->last_U16=='A')
    bits|=1;
  cc->flags|=CCF_USE_LAST_U16;
  if (LexGetChar(cc)=='A' && cc->cur_buf_ptr==src+1 &&
      LexGetChar(cc)==255 && cc->cur_buf_ptr==src+3)
    bits|=2;
  if (LexGetChar(cc)==' ' && LexGetChar(cc)=='\t' &&
      LexGetChar(cc)=='B' && cc->lex_include_stk->line_num==1)
    bits|=4;
  if (LexGetChar(cc)=='\n' && cc->lex_include_stk->line_num==2 &&
      cc->lex_include_stk->line_start==src+7) bits|=8;
  old=Silent(TRUE);
  cc->opts|=OPTF_ECHO;
  if (LexGetChar(cc)=='C' && !LexGetChar(cc) && !LexGetChar(cc) &&
      cc->cur_buf_ptr==src+8) bits|=16;
  Silent(old);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("0xF\x05a\x1F123\x05" "4\x1F" "5.0\n#go",
                CCF_DONT_FREE_BUF|CCF_KEEP_SIGN_NUM);
  if (Lex(cc)==TK_I64 && cc->cur_i64==250 && cc->last_U16==' ' &&
      Lex(cc)==TK_I64 && cc->cur_i64==1234 && cc->last_U16==' ') bits|=32;
  if (Lex(cc)==TK_F64 && cc->cur_f64==5.0 && cc->last_U16=='\n' &&
      cc->last_line_num==1 && cc->lex_include_stk->line_num==2) bits|=64;
  if (Lex(cc)=='#' && cc->last_line_num==2 && cc->last_U16=='g' &&
      Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"go") && Lex(cc)==TK_EOF)
    bits|=128;
  CmpCtrlDel(cc);
  return bits;
}

// Numeric scanning in Terry A. Davis's Compiler/Lex.HC.
#ifaot
import U0 LexIncludeStr(CCmpCtrl *cc,U8 *name,U8 *src,Bool actual_file);
#else
extern U0 LexIncludeStr(CCmpCtrl *cc,U8 *name,U8 *src,Bool actual_file);
#endif

I64 LexNumericEdges()
{
  I64 flags=GetRFlags,bits=0;
  Bool q,Q,g,old;
  CCmpCtrl *cc=CmpCtrlNew("1q2 12q3 1.2q3 0xgFz",CCF_DONT_FREE_BUF);
  CLI
  q=Bts(char_bmp_dec_numeric,'q');
  Q=Bts(char_bmp_dec_numeric,'Q');
  g=Bts(char_bmp_hex_numeric,'G');
  if (Lex(cc)==TK_I64 && cc->cur_i64==432 &&
      Lex(cc)==TK_I64 && cc->cur_i64==1853)
    bits|=1;
  if (Lex(cc)==TK_F64 && cc->cur_f64==1853*Pow10I64(-3))
    bits|=2;
  if (Lex(cc)==TK_I64 && cc->cur_i64==0x10F && cc->last_U16=='z' &&
      (cc->flags&CCF_USE_LAST_U16))
    bits|=4;
  if (!q) Btr(char_bmp_dec_numeric,'q');
  if (!Q) Btr(char_bmp_dec_numeric,'Q');
  if (!g) Btr(char_bmp_hex_numeric,'G');
  SetRFlags(flags);
  if (Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"z") && !Lex(cc))
    bits|=8;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("0b1023 0x19f..2 3...4 5E+3 .125 1xA 2B1",CCF_DONT_FREE_BUF);
  if (Lex(cc)==TK_I64 && cc->cur_i64==2 && cc->last_U16=='2' &&
      Lex(cc)==TK_I64 && cc->cur_i64==23)
    bits|=16;
  if (Lex(cc)==TK_I64 && cc->cur_i64==0x19F && Lex(cc)==TK_DOT_DOT &&
      Lex(cc)==TK_I64 && cc->cur_i64==2 && Lex(cc)==TK_I64 &&
      (cc->flags&CCF_LAST_WAS_DOT) && Lex(cc)==TK_ELLIPSIS &&
      !(cc->flags&CCF_LAST_WAS_DOT) && Lex(cc)==TK_I64 && cc->cur_i64==4)
    bits|=32;
  if (Lex(cc)==TK_F64 && cc->cur_f64==5.0 && Lex(cc)=='+' &&
      Lex(cc)==TK_I64 && cc->cur_i64==3 &&
      Lex(cc)==TK_F64 && cc->cur_f64==0.125)
    bits|=64;
  if (Lex(cc)==TK_I64 && cc->cur_i64==26 &&
      Lex(cc)==TK_I64 && cc->cur_i64==5 && !Lex(cc))
    bits|=128;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("+45 67\x05" "89\nAB ",CCF_DONT_FREE_BUF);
  if (Lex(cc)=='+' && cc->last_U16=='4') {
    LexIncludeStr(cc,NULL,StrNew("123"),FALSE);
    if (Lex(cc)==TK_I64 && cc->cur_i64==12345 && cc->last_U16==' ')
      bits|=256;
  }
  if (Lex(cc)==TK_I64 && cc->cur_i64==6789 && cc->last_U16=='\n' &&
      cc->lex_include_stk->line_num==2 && *cc->lex_include_stk->line_start=='A')
    bits|=512;
  LexIncludeStr(cc,NULL,StrNew("0xC"),FALSE);
  if (Lex(cc)==TK_I64 && cc->cur_i64==12 && cc->last_U16=='\n' &&
      Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"AB") && !Lex(cc))
    bits|=1024;
  CmpCtrlDel(cc);

  old=Silent(TRUE);
  cc=CmpCtrlNew("0X1e2 12.34e-2 0B11",CCF_DONT_FREE_BUF);
  cc->opts|=OPTF_ECHO;
  if (Lex(cc)==TK_I64 && cc->cur_i64==482 &&
      Lex(cc)==TK_F64 && cc->cur_f64==1234*Pow10I64(-4) &&
      Lex(cc)==TK_I64 && cc->cur_i64==3 && !Lex(cc))
    bits|=2048;
  CmpCtrlDel(cc);
  Silent(old);
  return bits;
}

U0 LexNumbers()
{
  U8 *row="12345678901234567890 0xABcdef7654321098 0b1101010110010110 "
          "321456.7890123 25e-3 0XabCD 42 0B11\n";
  I64 i,j,n,t,ticks[9],len=StrLen(row),k,lines;
  U8 *src=MAlloc(512*len+1);
  U64 value,first;
  CCmpCtrl *cc;
  Bool same=TRUE;
  for (i=0;i<512;i++)
    MemCpy(src+i*len,row,len);
  src[i*len]=0;
  for (i=0;i<9;i++) {
    cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
    n=0;
    value=1;
    t=GetTSC;
    while (k=Lex(cc)) {
      value=value*131^k;
      value=value*131^cc->cur_i64;
      n++;
    }
    ticks[i]=GetTSC-t;
    lines=cc->lex_include_stk->line_num;
    if (!i)
      first=value;
    if (value!=first || lines!=513 || n!=4096 ||
        cc->cur_buf_ptr!=src+len*512 || cc->last_U16!=TK_EOF)
      same=FALSE;
    CmpCtrlDel(cc);
  }
  Free(src);
  for (j=0;j<9;j++)
    "Lex clocks %d %d\n",j,ticks[j];
  "Lex numbers %X %d %X %X %X DONE\n",value,same,LexPairs,LexBufferedChars,LexNumericEdges;
}

LexNumbers;
