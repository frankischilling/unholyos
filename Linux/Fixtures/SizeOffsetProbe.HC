class CQueryInner
{
  U8 lead;
  I64 values[3];
};

class CQueryOuter
{
  U16 tag;
  CQueryInner inner;
};

CQueryOuter query_global;

Bool QueryReject(U8 *src)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  U8 *code;
  Bool rejected=FALSE,old_silent=Silent(TRUE);
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  try {
    code=LexStmt2Bin(cc,NULL);
    if (code && code!=INVALID_PTR)
      Free(code);
    else
      rejected=TRUE;
  } catch {
    rejected=Fs->except_ch=='Compiler';
    Fs->catch_except=TRUE;
  }
  QueRem(cc);
  CmpCtrlDel(cc);
  Silent(old_silent);
  return rejected;
}

I64 SizeOffsetProbe()
{
  I64 checks=0;
  CQueryOuter local;
  if (sizeof(U8 ******)==8 && sizeof(local.inner.values ******)==8)
    checks|=1;
  if (sizeof(query_global.inner.values)==24 && sizeof(local.inner.values)==24)
    checks|=2;
  if (offset(query_global.inner.values)==3 && offset(local.inner.values)==3)
    checks|=4;
  if (offset((CQueryOuter.inner.values))==3 && CQueryOuter.inner.values==3)
    checks|=8;
  if (QueryReject("offset(CQueryOuter);")) checks|=16;
  if (QueryReject("offset(U64);")) checks|=32;
  if (QueryReject("offset(CQueryOuter.inner*);")) checks|=64;
  if (QueryReject("offset(CQueryOuter.missing);")) checks|=128;
  return checks;
}

"Size offset %X DONE\n",SizeOffsetProbe;
