// Adam/DolDoc/DocPlain.HC::PrsDollarCmd by Terry A. Davis.
I64 doc_lit_calls;

I64 DocLitCall(I64 value)
{
  doc_lit_calls++;
  return value;
}

U0 DocLiteralProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *e;
  I64 bits=0;
  U8 *stk=GetRSP;

  doc_lit_calls=0;
  e=PrsDollarCmd(doc,"FG,0");
  if (e->type_u8==DOCT_FOREGROUND && !e->attr)
    bits|=1;
  Free(e);
  e=PrsDollarCmd(doc,"BG,,,0b1011");
  if (e->type_u8==DOCT_BACKGROUND && e->attr==11)
    bits|=2;
  Free(e);
  e=PrsDollarCmd(doc,"TX,\"bits\",U=0xFFFFFFFFFFFFFFF1");
  if (e->type_u8==DOCT_TEXT && e->user_data==-15)
    bits|=4;
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(doc,"HX,22,7");
  if (e->type_u8==DOCT_HEX_ED && e->len==22 && e->hex_ed_width==7)
    bits|=8;
  Free(e);
  e=PrsDollarCmd(doc,"CM,LE=6,RE=8,U=0x8000000000000000");
  if (e->type_u8==DOCT_CURSOR_MOVEMENT && e->left_exp==6 && e->right_exp==8 &&
      e->user_data==0x8000000000000000)
    bits|=16;
  Free(e);
  e=PrsDollarCmd(doc,"FG,2+DocLitCall(3)");
  if (e->type_u8==DOCT_FOREGROUND && e->attr==5 && doc_lit_calls==1)
    bits|=32;
  Free(e);
  e=PrsDollarCmd(doc,"FG,2 /*gap*/ * DocLitCall(3)");
  if (e->type_u8==DOCT_FOREGROUND && e->attr==6 && doc_lit_calls==2)
    bits|=64;
  Free(e);
  e=PrsDollarCmd(doc,"FG,(7-3)");
  if (e->type_u8==DOCT_FOREGROUND && e->attr==4)
    bits|=128;
  Free(e);
  e=PrsDollarCmd(doc,"FG,-3");
  if (e->type_u8==DOCT_FOREGROUND && e->attr==-3)
    bits|=256;
  Free(e);
  e=PrsDollarCmd(doc,"FG,1.625");
  if (e->type_u8==DOCT_FOREGROUND && e->attr==1)
    bits|=512;
  Free(e);
  e=PrsDollarCmd(doc,"FG,RED");
  if (e->type_u8==DOCT_FOREGROUND && e->attr==RED)
    bits|=1024;
  Free(e);
  e=PrsDollarCmd(doc,"TX,\"data\",U=DocLitCall(9),SCX=17");
  if (e->type_u8==DOCT_TEXT && e->user_data==9 && e->scroll_len==17 &&
      doc_lit_calls==3 && GetRSP==stk)
    bits|=2048;
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(doc,"FG,259(U8)");
  // A HolyC typecast on this immediate keeps the upper bits.
  if (e->type_u8==DOCT_FOREGROUND && e->attr==259)
    bits|=4096;
  Free(e);
  e=PrsDollarCmd(doc,"FG,0x4014000000000000(F64)");
  if (e->type_u8==DOCT_FOREGROUND && e->attr==5)
    bits|=8192;
  Free(e);
  DocDel(doc);
  "Doc literal %X DONE\n",bits;
}

DocLiteralProbe;
