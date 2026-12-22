// The three evaluators in Terry A. Davis's Compiler/PrsExp.HC call the
// generated expression on the same exception stack as their caller.
I64 lt_frame,lt_caller,lt_tag;

I64 LexThrowLeaf()
{
  try
    throw(lt_tag,TRUE);
  catch {
    lt_frame=Fs->except_rbp;
    lt_caller=Fs->except_callers[0];
  }
  return -1;
}

I64 LexThrowRun(I64 mode,I64 tag)
{
  CCmpCtrl *cc=CmpCtrlNew("LexThrowLeaf();",CCF_DONT_FREE_BUF);
  CExcept *prev=Fs->last_except;
  I64 bits=0;
  lt_frame=lt_caller=0;
  lt_tag=tag;
  Lex(cc);
  try {
    if (!mode)
      LexExpression(cc);
    else if (mode==1)
      LexExpressionI64(cc);
    else
      LexExpressionF64(cc);
  } catch {
    if (Fs->except_ch==tag && !Fs->catch_except) bits|=1;
    if (lt_frame && lt_frame==Fs->except_rbp) bits|=2;
    if (lt_caller && lt_caller==Fs->except_callers[0]) bits|=4;
    Fs->catch_except=TRUE;
  }
  if (Fs->last_except==prev && cc->token==';') bits|=8;
  CmpCtrlDel(cc);
  return bits;
}

U0 LexThrowProbe()
{
  I64 bits=LexThrowRun(0,0);
  CCmpCtrl *cc;
  bits|=LexThrowRun(1,'IntTag')<<4;
  bits|=LexThrowRun(2,'FltTag')<<8;
  cc=CmpCtrlNew("6*7;",CCF_DONT_FREE_BUF);
  Lex(cc);
  if (LexExpressionI64(cc)==42) bits|=4096;
  CmpCtrlDel(cc);
  "Lex throw %X DONE\n",bits;
}

LexThrowProbe;
