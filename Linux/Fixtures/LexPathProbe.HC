// Terry A. Davis's Compiler/Lex.HC resolves root and directive names
// with FileNameAbs. ExePutS builds its control before its try block.
I64 LexPathError(I64 which)
{
  CDrv *dv=Fs->cur_dv;
  CCmpCtrl *cc=NULL;
  I64 error=0;
  try {
    if (which>=4 && which<8) Fs->cur_dv=NULL;
    if (which==8) {
      // FileRead sees a single percent after Lex resolves the name.
      cc=CmpCtrlNew("#include \"B:/Bad%%p.HC\";",CCF_DONT_FREE_BUF);
      Lex(cc);
    } else switch (which&3) {
      case 0: cc=CmpCtrlNew("1;",CCF_DONT_FREE_BUF,"X:/Bad%p.HC"); break;
      case 1: ExePutS("1;","X:/Bad%p.HC"); break;
      case 2:
        cc=CmpCtrlNew("#include \"X:/Bad%p.HC\";",CCF_DONT_FREE_BUF);
        Lex(cc);
        break;
      case 3:
        cc=CmpCtrlNew("#help_file \"X:/Bad%p.DD\";",CCF_DONT_FREE_BUF);
        Lex(cc);
        break;
    }
  } catch {
    Fs->cur_dv=dv;
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  if (cc) CmpCtrlDel(cc);
  return error;
}

U0 LexPathProbe()
{
  CCmpCtrl *cc,*last=Fs->last_cc;
  I64 i,bits=0;
  for (i=0;i<4;i++)
    if (LexPathError(i)=='StrPrint') bits|=1<<i;
  for (i=4;i<8;i++)
    if (LexPathError(i)=='Drv') bits|=1<<i;
  if (LexPathError(8)=='StrPrint') bits|=1024;
  cc=CmpCtrlNew("1;",CCF_DONT_FREE_BUF,"X:/abc/../A%%B.HC");
  if (!StrCmp(cc->lex_include_stk->full_name,"X:/A%B.HC")) bits|=256;
  CmpCtrlDel(cc);
  if (Fs->last_cc==last && ExePutS("6*7;","X:/Ok%%.HC")==42 &&
      Fs->last_cc==last) bits|=512;
  "Lex paths %X DONE\n",bits;
}
LexPathProbe;
