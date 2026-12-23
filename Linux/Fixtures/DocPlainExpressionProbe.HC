// Adam/DolDoc/DocPlain.HC::PrsDollarCmd by Terry A. Davis.
// Compare LexExpression with LexExpressionI64 on the same command.
I64 plain_expr_hits;

I64 PlainExprSum(I64 a,I64 b)
{
  plain_expr_hits++;
  return a+b;
}

I64 PlainExprThrow()
{
  throw('Plain');
  return 0;
}

U0 PlainExprProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *e;
  I64 bits=0;
  U8 *stk=GetRSP;
  plain_expr_hits=0;
  e=PrsDollarCmd(doc,"CM,LE=1.5,RE=-2.25,U=0.5");
  // Keep the low bits produced by Lex and Pow10I64 in TempleOS.
  if (e->type_u8==DOCT_CURSOR_MOVEMENT && e->left_exp==0x3FF8000000000000 &&
      e->right_exp==0xC002000000000001 && e->user_data==0x3FE0000000000000)
    bits|=1;
  Free(e);
  e=PrsDollarCmd(doc,"HX,19.75,3.5");
  if (e->type_u8==DOCT_HEX_ED && e->len==19 && e->hex_ed_width==3)
    bits|=2;
  Free(e);
  e=PrsDollarCmd(doc,"FG,1.5+2.25");
  if (e->type_u8==DOCT_FOREGROUND && e->attr==3)
    bits|=4;
  Free(e);
  e=PrsDollarCmd(doc,"TX,\"sum\",U=PlainExprSum(2,3)*4,SCX=5.75");
  if (e->type_u8==DOCT_TEXT && e->user_data==20 && e->scroll_len==5 &&
      plain_expr_hits==1 && !StrCmp(e->tag,"sum"))
    bits|=8;
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(doc,"TX,\"abc\" /*gap*/ \"def\",SX=35.5,SY=4.75");
  if (e->type_u8==DOCT_TEXT && !StrCmp(e->tag,"abcdef") &&
      (e->type>>16&31)==3 && (e->type>>21&31)==4)
    bits|=16;
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(doc,"TX,\"data\",U=1.0e3,LEN=ToF64(17)");
  if (e->type_u8==DOCT_TEXT && e->user_data==0x408F3FFFFFFFFFFE &&
      !e->len && !(e->de_flags&DOCEF_DFT_LEN))
    bits|=32;
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(doc,"TX+SCX,\"dup\",U=1,U=PlainExprSum(2,4),SCX=2");
  if (e->type_u8==DOCT_ERROR && !e->de_flags && plain_expr_hits==1)
    bits|=64;
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(doc,"FG,PlainExprThrow");
  if (e->type_u8==DOCT_ERROR && !e->de_flags)
    bits|=256;
  Free(e);
  e=PrsDollarCmd(doc,"TX,\"macro\",U=RED+BLUE");
  if (e->type_u8==DOCT_TEXT && e->user_data==RED+BLUE)
    bits|=512;
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(doc,"CM,LE=PlainExprSum(5,6),RE=PlainExprSum(7,8)");
  if (e->type_u8==DOCT_CURSOR_MOVEMENT && e->left_exp==11 &&
      e->right_exp==15 && plain_expr_hits==3 && GetRSP==stk)
    bits|=128;
  Free(e);
  DocDel(doc);
  "Plain expression %X DONE\n",bits;
}

PlainExprProbe;
