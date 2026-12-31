// The three evaluators in Terry A. Davis's Compiler/PrsExp.HC call the
// generated expression on the same exception stack as their caller.
I64 lt_frame,lt_caller,lt_tag,lt_retained;
CTask *lt_owner;
U8 *lt_last,*lt_code;
Bool lt_freed;

U0 LtAlloc(U8 *p)
{
  if (Fs==lt_owner) lt_last=p;
}

U0 LtFree(U8 *p)
{
  if (p && Fs==lt_owner) {
    if (p==lt_code) lt_freed=TRUE;
    if (p==lt_last) lt_last=NULL;
  }
}

I64 LexThrowLeaf()
{
  U8 *pc=Caller(1);
  if (lt_last && lt_last<=pc && pc<lt_last+MSize(lt_last))
    lt_code=lt_last;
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
  U8 *save_a=ext[EXT_HEAPLOG_MALLOC],*save_f=ext[EXT_HEAPLOG_FREE];
  I64 bits=0;
  lt_frame=lt_caller=0;
  lt_tag=tag;
  Lex(cc);
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    CmpCtrlDel(cc);
    return 0;
  }
  lt_owner=Fs;
  lt_last=lt_code=NULL;
  lt_freed=FALSE;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&LtAlloc;
    ext[EXT_HEAPLOG_FREE]=&LtFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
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
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=save_a;
  ext[EXT_HEAPLOG_FREE]=save_f;
  // The generated Call never returned. Release the block after checking it.
  if (lt_code && !lt_freed) {
    lt_retained|=1<<mode;
    Free(lt_code);
  }
  if (Fs->last_except==prev && cc->token==';') bits|=8;
  CmpCtrlDel(cc);
  return bits;
}

U0 LexThrowProbe()
{
  lt_retained=0;
  I64 bits=LexThrowRun(0,0);
  CCmpCtrl *cc;
  bits|=LexThrowRun(1,'IntTag')<<4;
  bits|=LexThrowRun(2,'FltTag')<<8;
  cc=CmpCtrlNew("6*7;",CCF_DONT_FREE_BUF);
  Lex(cc);
  if (LexExpressionI64(cc)==42) bits|=4096;
  CmpCtrlDel(cc);
  "Lex throw %X %X DONE\n",bits,lt_retained;
}

LexThrowProbe;
