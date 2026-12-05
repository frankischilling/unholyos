I64 lex_expression_calls;

F64 LexExpressionProbeCall()
{
  lex_expression_calls++;
  return -2.5;
}

U0 LexExpressionProbe()
{
  I64 checks=0,value;
  CCmpCtrl *cc;
  lex_expression_calls=0;

  cc=CmpCtrlNew("5*7-4;",CCF_DONT_FREE_BUF);
  Lex(cc);
  if (LexExpression(cc)==31 && cc->token==';')
    checks|=1;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("2.75;",CCF_DONT_FREE_BUF);
  Lex(cc);
  value=LexExpression(cc);
  if (value==0x4006000000000001 && cc->token==';')
    checks|=2;
  else
    "Float bits %016X token %X\n",value,cc->token;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("2.75;",CCF_DONT_FREE_BUF);
  Lex(cc);
  if (LexExpressionI64(cc)==2 && cc->token==';')
    checks|=4;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("17;",CCF_DONT_FREE_BUF);
  Lex(cc);
  if (LexExpressionF64(cc)==17.0 && cc->token==';')
    checks|=8;
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("LexExpressionProbeCall();",CCF_DONT_FREE_BUF);
  Lex(cc);
  value=LexExpression(cc);
  if (value==0xC004000000000000 && lex_expression_calls==1 && cc->token==';')
    checks|=16;
  else
    "Call bits %016X calls %d token %X\n",value,lex_expression_calls,cc->token;
  CmpCtrlDel(cc);

  "Lex expression %X DONE\n",checks;
}

LexExpressionProbe;
