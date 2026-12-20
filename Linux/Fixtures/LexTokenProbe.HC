// Token storage and character tests from Terry A. Davis's Compiler/Lex.HC.
I64 LexTokenStorage()
{
  I64 bits=0,used=Fs->data_heap->used_u8s;
  CCmpCtrl *cc=CmpCtrlNew("oak elm \"a\\0b\" \"xyz\" end;",CCF_DONT_FREE_BUF);
  U8 *first;
  if (Lex(cc)==TK_IDENT && cc->cur_str_len==4) {
    first=cc->cur_str;
    if (Lex(cc)==TK_IDENT && cc->cur_str==first && !StrCmp(first,"elm")) bits|=1;
    if (Lex(cc)==TK_STR && cc->cur_str==first && cc->cur_str_len==4 &&
        !MemCmp(first,"a\0b",4)) bits|=2;
    if (Lex(cc)==TK_STR && cc->cur_str==first && !StrCmp(first,"xyz")) bits|=4;
    if (Lex(cc)==TK_IDENT && cc->cur_str==first && !StrCmp(first,"end")) bits|=8;
  }
  CmpCtrlDel(cc);
  if (used==Fs->data_heap->used_u8s) bits|=16;
  return bits;
}

I64 LexTokenMaps()
{
  U32 *alpha=char_bmp_alpha,*dec=char_bmp_dec_numeric,*hex=char_bmp_hex_numeric;
  CCmpCtrl *cc;
  U32 map[16];
  I64 bits=0,t;
  if (!alpha || !dec || !hex || !Bt(alpha,'Z') || !Bt(dec,'3') || Bt(hex,'G'))
    return 0;
  cc=CmpCtrlNew("Zoo Zoo!X;",CCF_DONT_FREE_BUF);
  MemCpy(map,cc->char_bmp_alpha_numeric,sizeof(map));
  Bts(map,'!');
  cc->char_bmp_alpha_numeric=map;
  Btr(alpha,'Z');
  if (Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"Zoo") &&
      Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"Zoo!X")) bits|=1;
  Bts(alpha,'Z');
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("123 0x1F 1.23 1e23;",CCF_DONT_FREE_BUF);
  Btr(dec,'3');
  if (Lex(cc)==TK_I64 && cc->cur_i64==12 && cc->last_U16=='3' &&
      Lex(cc)==TK_I64 && cc->cur_i64==3) bits|=2;
  if (Lex(cc)==TK_I64 && cc->cur_i64==31) bits|=4;
  if (Lex(cc)==TK_F64 && cc->last_U16=='3' &&
      Lex(cc)==TK_I64 && cc->cur_i64==3) bits|=8;
  t=Lex(cc);
  Bts(dec,'3');
  if (t==TK_F64 && cc->cur_f64(U64)==0x4058FFFFFFFFFFFE && cc->last_U16=='3')
    bits|=16;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("0x2g \"\\xg1\" '\\xg2';",CCF_DONT_FREE_BUF);
  Bts(hex,'G');
  if (Lex(cc)==TK_I64 && cc->cur_i64==48) bits|=32;
  if (Lex(cc)==TK_STR && cc->cur_str_len==2 && cc->cur_str[0]==1) bits|=64;
  if (Lex(cc)==TK_CHAR_CONST && cc->cur_i64==2) bits|=128;
  Btr(hex,'G');
  CmpCtrlDel(cc);
  return bits;
}

I64 LexTokenLimit()
{
  U8 src[STR_LEN+2];
  I64 bits=0;
  CCmpCtrl *cc;
  Bool old;
  MemSet(src,'a',STR_LEN);
  src[STR_LEN-1]=';';
  src[STR_LEN]=0;
  cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  if (Lex(cc)==TK_IDENT && cc->cur_str_len==STR_LEN && Lex(cc)==';') bits|=1;
  CmpCtrlDel(cc);
  src[STR_LEN-1]='b';
  src[STR_LEN]=';';
  src[STR_LEN+1]=0;
  cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  old=Silent(TRUE);
  QueIns(cc,Fs->last_cc);
  try {
    Lex(cc);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1) bits|=2;
    if (cc->cur_buf_ptr==src+STR_LEN && cc->last_U16=='b') bits|=4;
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  Silent(old);
  CmpCtrlDel(cc);
  return bits;
}

"Lex tokens %X %X %X DONE\n",LexTokenStorage,LexTokenMaps,LexTokenLimit;
