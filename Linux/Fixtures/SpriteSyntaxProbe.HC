// Error exits in Terry A. Davis's Compiler/CMisc.HC and Adam/Gr/SpriteCode.HC.
CSprite *(*syntax_elem)(CCmpCtrl *,I64);

Bool SyntaxAt(I64 depth,U8 *name)
{
  I64 offset;
  CHash *sym=FunSegFind(Fs->except_callers[depth],&offset);
  return sym && !StrCmp(sym->str,name);
}

Bool SyntaxProbe(I64 mode)
{
  static U8 *bad[17]={"12","(1","(1,2","12","(1","(1,2","(1,2,3",
        "{(1 2)};","{(1,2);","{(1,2)}!","{(1,2)(3,4)};",
        "{(1,2)};","{(1,2),};","0;","0;","0;","0;"};
  CD2I32 p;
  CD3I32 q;
  static I64 tokens[17]={TK_I64,0,0,TK_I64,0,0,0,TK_I64,';','!','(',')',')',
                         TK_I64,TK_I64,TK_I64,TK_I64};
  I64 i=1,n=-1;
  Bool noreg caught=FALSE;
  Bool okay;
  CCmpCtrl *cc=CmpCtrlNew(bad[mode],CCF_DONT_FREE_BUF,"PointGram.HC");
  U8 *src,*temp=NULL;
  CDoc *doc;
  Lex(cc);
  try {
    switch (mode) {
      case 0...2: LexD2I32(cc,&p); break;
      case 3...6: LexD3I32(cc,&q); break;
      case 7...9: Free((*syntax_elem)(cc,SPT_PT)); break;
      case 10: Free((*syntax_elem)(cc,SPT_LINE)); break;
      case 11...12: Free((*syntax_elem)(cc,SPT_BSPLINE2)); break;
      case 13: StreamExePrint("6*7;"); break;
      case 14...16:
        doc=DocNew;
        if (mode==14) src="NoSuchPoint{};";
        else if (mode==15) src="Pt{(1,2)}!";
        else src="Pt{(1 2)};";
        DocPrint(doc,"%s",src);
        temp=Code2Sprite(doc,&n);
        Free(temp);
        break;
    }
  } catch {
    caught=TRUE;
    Fs->catch_except=TRUE;
  }
  okay=caught==(mode<14) && Fs->except_ch=='Compiler' &&
       cc->error_cnt==(mode<13) && cc->token==tokens[mode] &&
       SyntaxAt(0,"LexExcept");
  if (mode<=2 || mode==7 || mode==16)
    okay&=SyntaxAt(i++,"LexD2I32");
  if (3<=mode<=6 || 11<=mode<=12)
    okay&=SyntaxAt(i++,"LexD3I32");
  if (7<=mode<=12 || mode>=15)
    okay&=SyntaxAt(i++,"Code2SpriteElem");
  if (mode==13)
    okay&=SyntaxAt(i++,"StreamExePrint");
  if (mode>=14)
    okay&=SyntaxAt(i++,"Code2Sprite") && !n && !temp;
  okay&=SyntaxAt(i++,"SyntaxProbe");
  CmpCtrlDel(cc);
  return okay;
}

U0 SyntaxRun()
{
  CHashFun *f=HashFind("Code2SpriteElem",adam_task->hash_table,HTT_FUN);
  I64 i,bits=0;
  Bool silent=Silent(TRUE);
  if (f) {
    syntax_elem=f->exe_addr;
    for (i=0;i<17;i++)
      if (SyntaxProbe(i)) Bts(&bits,i);
  }
  Silent(silent);
  "Point callers %X DONE\n",bits;
}
SyntaxRun;
