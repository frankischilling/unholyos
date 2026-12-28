// Expressions in Terry A. Davis's CMisc.HC, Menu.HC, SpriteCode.HC
// and DocPlain.HC can inspect the parser while it is running.
I64 emb_bits;
CCmpCtrl *emb_cc;
CDoc *emb_doc;
CSprite *(*emb_element)(CCmpCtrl *,I64);

U8 *EmbPath(I64 mode)
{
  switch (mode) {
    case 1: case 2: return "LexExpressionI64 LexD2I32";
    case 3...5: return "LexExpressionI64 LexD3I32";
    case 6...8: return "LexExpressionI64 MenuNewSub MenuNew";
    case 9: return "LexExpressionI64 MenuNewSub MenuNewSub MenuNew MenuPush";
    case 10: return "LexExpressionI64 MenuNewSub";
    case 11: return "LexExpressionI64 LexD2I32 Code2SpriteElem Code2Sprite";
    case 12: return "LexExpressionI64 Code2SpriteElem Code2Sprite";
    case 13: return "LexExpressionF64 Code2SpriteElem Code2Sprite";
    case 14: case 16: return "LexExpressionI64 PrsDollarCmd";
    case 15: return "LexExpression PrsDollarCmd";
    case 17: return "LexExpressionI64 MenuNewSub MenuNew MenuFile";
    case 18: return "LexExpressionI64 MenuNewSub MenuNew MenuFile MenuFilePush";
    case 19: return "LexExpressionI64 LexD2I32 Code2SpriteElem";
    case 20: return "LexExpressionI64 Code2SpriteElem";
    case 21: case 32: return "LexExtStr";
    case 22: return "MenuNewSub MenuNew";
    case 23: return "LexD2I32 Code2SpriteElem Code2Sprite";
    case 24: return "LexExtStr Code2SpriteElem Code2Sprite";
    case 25: return "PrsDollarCmd";
    case 26: return "LexExtStr PrsDollarCmd";
    case 27: return "LexExtStr PrsUnaryTerm PrsExpression2 PrsExpression LexExpression2Bin "
                    "PrsVarInit PrsVarInit2 PrsGlblInit PrsGlblVarLst";
    case 28: return "LexExtStr PrsVarInit2 PrsGlblInit PrsGlblVarLst";
    case 29: return "LexExtStr PrsUnaryTerm PrsExpression2 PrsExpression PrsVarLst "
                    "PrsStmt PrsStmt PrsFun PrsGlblVarLst";
    case 30: return "LexExtStr PrsVarLst PrsClass";
    case 31: return "LexExtStr Lex";
  }
  return NULL;
}

Bool EmbSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(pc,&off);
  return sym && !StrCmp(sym->str,name);
}

I64 EmbTrail(I64 mode)
{
  I64 i,*bp=GetRBP;
  U8 path[384],name[32],*pc[20],*code;
  CCmpCtrl *cc;
  for (i=0;i<20;i++) pc[i]=Caller(i);
  if (!EmbSite(pc[0],"EmbTrail") || bp[1]!=pc[1]) return 4;
  *path=0;
  if (mode>20) StrCpy(path,"ExeCmdLine PrsStreamBlk Lex ");
  CatPrint(path,EmbPath(mode));
  if (27<=mode<=30) CatPrint(path," PrsStmt LexStmt2Bin ExeCmdLine ExePutS");
  for (i=2;*path;i++) {
    StrFirstRem(path," ",name);
    bp=*bp;
    if (i>=19 || !ChkPtr(bp) || bp[1]!=pc[i] || !EmbSite(pc[i],name)) return 4;
    if (i==2) {
      code=bp[2];
      if (!code || pc[1]<code || pc[1]-code>128) return 4;
    } else if (i==3) {
      cc=bp[2];
      if (!ChkPtr(cc) || (emb_cc && cc!=emb_cc)) return 4;
    } else if (EmbSite(pc[i-1],"LexExtStr")) {
      if (bp[2]!=cc || bp[4]!=(mode<31)) return 4;
    } else if (EmbSite(pc[i-1],"LexD2I32") || EmbSite(pc[i-1],"MenuNewSub") ||
               EmbSite(pc[i-1],"Code2SpriteElem")) {
      if (bp[2]!=cc) return 4;
      if (EmbSite(pc[i-1],"MenuNewSub") && bp[3]!=Fs) return 4;
    }
  }
  bp=*bp;
  if (!ChkPtr(bp) || bp[1]!=pc[i] || !EmbSite(pc[i],"EmbCheck")) return 4;
  if ((emb_cc && bp[2]!=emb_cc) || (emb_doc && bp[2]!=emb_doc)) return 4;
  try {
    throw('Emb',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    for (i=1;i<8 && Fs->except_callers[i]==pc[i];i++);
    if (i==8 && EmbSite(Fs->except_callers[0],"EmbTrail"))
      Bts(&emb_bits,mode-1);
  }
  return 4;
}

CTask *emb_task;
I64 emb_prints;

Bool EmbKey(I64,I64)
{
  return FALSE;
}

Bool EmbOutput(U8 *s)
{
  if (Fs!=emb_task || !StrMatch("No exe{} blk\n",s)) return FALSE;
  if (!emb_prints && StrMatch("&StreamPrint &EmbCheck ",s))
    emb_prints=1;
  else if (emb_prints==1 && StrMatch("&StreamPrint &StreamDoc &EmbCheck ",s))
    emb_prints=2;
  else
    emb_prints=-1;
  return TRUE;
}

U0 EmbCheck()
{
  CCmpCtrl *outer=Fs->last_cc;
  CHashFun *f=HashFind("Code2SpriteElem",adam_task->hash_table,HTT_FUN);
  CDoc *doc;
  CKeyDevEntry *hook;
  CDocEntry *e;
  CMenu *m;
  CMenuEntry *se;
  CD2I32 a;
  CD3I32 b;
  U8 *s,*stk=GetRSP,*file="B:/Emb.MU";
  Bool good=TRUE;
  emb_bits=0;
  emb_doc=NULL;
  emb_cc=CmpCtrlNew(StrNew("(EmbTrail(1),EmbTrail(2));"));
  Lex(emb_cc);
  LexD2I32(emb_cc,&a);
  CmpCtrlDel(emb_cc);
  emb_cc=CmpCtrlNew(StrNew("(EmbTrail(3),EmbTrail(4),EmbTrail(5));"));
  Lex(emb_cc);
  LexD3I32(emb_cc,&b);
  CmpCtrlDel(emb_cc);
  emb_cc=NULL;
  good&=a.x==4 && a.y==4 && b.x==4 && b.y==4 && b.z==4;
  m=MenuNew("Top(EmbTrail(6),EmbTrail(7),EmbTrail(8));");
  good&=m->sub->msg_code==4 && m->sub->arg1==4 && m->sub->arg2==4;
  MenuDel(m);
  m=MenuPush("Top { Sub(1,EmbTrail(9),2); }");
  good&=m->sub->sub->arg1==4;
  MenuPop;
  emb_cc=CmpCtrlNew(StrNew("Top(1,EmbTrail(10),2);"));
  Lex(emb_cc);
  se=MenuNewSub(emb_cc,Fs);
  good&=se->arg1==4;
  MenuDelSub(se);
  CmpCtrlDel(emb_cc);
  emb_cc=NULL;
  emb_doc=DocNew;
  DocPrint(emb_doc,"Pt{(EmbTrail(11),1)};Thick{EmbTrail(12)};Rect{(1,2):(2,3),EmbTrail(13)};");
  s=Code2Sprite(emb_doc);
  good&=s!=NULL;
  Free(s);
  emb_doc=DocNew;
  e=PrsDollarCmd(emb_doc,"FG,EmbTrail(14)");
  good&=e->attr==4;
  Free(e);
  e=PrsDollarCmd(emb_doc,"TX,\"arg\",U=EmbTrail(15)");
  good&=e->user_data==4;
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(emb_doc,"HX,EmbTrail(16),5");
  good&=e->len==4 && e->hex_ed_width==5;
  Free(e);
  DocDel(emb_doc);
  emb_doc=NULL;
  s="Top(1,EmbTrail(17),2);";
  if (FileWrite(file,s,StrLen(s))) {
    MenuDel(MenuFile(file));
    s="Top(1,EmbTrail(18),2);";
    if (FileWrite(file,s,StrLen(s))) {
      MenuFilePush(file);
      MenuPop;
    }
    Del(file);
  }
  if (f) {
    emb_element=f->exe_addr;
    emb_cc=CmpCtrlNew(StrNew("{(EmbTrail(19),1)};"));
    Lex(emb_cc);
    Free((*emb_element)(emb_cc,SPT_PT));
    CmpCtrlDel(emb_cc);
    emb_cc=CmpCtrlNew(StrNew("{EmbTrail(20)};"));
    Lex(emb_cc);
    Free((*emb_element)(emb_cc,SPT_THICK));
    CmpCtrlDel(emb_cc);
    emb_cc=NULL;
  }
  emb_cc=CmpCtrlNew(StrNew("\"str\" #exe {EmbTrail(21);} \"ing\";"));
  Lex(emb_cc);
  s=LexExtStr(emb_cc);
  good&=s && !StrCmp(s,"string") && emb_cc->token==';';
  Free(s);
  CmpCtrlDel(emb_cc);
  emb_cc=NULL;
  MenuDel(MenuNew("Top(1,#exe {EmbTrail(22);}4,2);"));
  emb_doc=DocNew;
  DocPrint(emb_doc,"Pt{(#exe {EmbTrail(23);}1,1)};Text{(2,2),\"A\" #exe { EmbTrail(24); } \"B\"};");
  s=Code2Sprite(emb_doc);
  good&=s!=NULL;
  Free(s);
  emb_doc=DocNew;
  e=PrsDollarCmd(emb_doc,"FG,#exe {EmbTrail(25);}4");
  good&=e && e->attr==4;
  Free(e);
  e=PrsDollarCmd(emb_doc,"TX,\"arg\" #exe { EmbTrail(26); } \"s\",U=1");
  good&=e && e->tag && !StrCmp(e->tag,"args") && e->user_data==1;
  Free(e->tag);
  Free(e);
  DocDel(emb_doc);
  emb_doc=NULL;
  ExePutS("U8 *emb_s=\"xx\" #exe {EmbTrail(27);} \"yy\";");
  ExePutS("U8 emb_a[6]=\"xy\" #exe {EmbTrail(28);} \"yx\";");
  ExePutS("U0 EmbS() {U8 *p=\"x\" #exe {EmbTrail(29);} \"y\"; *p;}");
  ExePutS("class CEmbMeta {I64 a fmt \"xy\" #exe {EmbTrail(30);} \"yx\";};");
  emb_cc=CmpCtrlNew(StrNew("#help_index \"Hello\"\\\n#exe {EmbTrail(31);} \"World\";"));
  Lex(emb_cc);
  CmpCtrlDel(emb_cc);
  emb_cc=NULL;
  emb_cc=CmpCtrlNew(StrNew("\"A\"\\\n#exe {EmbTrail(32);} \"B\";"));
  Lex(emb_cc);
  s=LexExtStr(emb_cc,,FALSE);
  good&=s && !StrCmp(s,"AB") && emb_cc->token==TK_STR;
  Free(s);
  CmpCtrlDel(emb_cc);
  emb_cc=NULL;
  doc=DocNew;
  DocPrint(doc,"XYZ");
  emb_task=Fs;
  emb_prints=0;
  hook=KeyDevAdd(&EmbKey,&EmbOutput,0x20000000);
  StreamPrint("out");
  StreamDoc(doc);
  KeyDevRem(hook);
  emb_task=NULL;
  DocDel(doc);
  if (emb_prints==2) Bts(&emb_bits,32);
  if (good && stk==GetRSP && Fs->last_cc==outer)
    Bts(&emb_bits,33);
}
EmbCheck;
"Embedded callers %X DONE\n",emb_bits;
