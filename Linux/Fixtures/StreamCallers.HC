// Terry A. Davis's Compiler/Lex.HC enters PrsStreamBlk before returning
// the current token. The generated code can inspect every active parser.
I64 stream_frame_bits;
CCmpCtrl *stream_frame_lex;

Bool StreamSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(pc,&off);
  return sym && !StrCmp(sym->str,name);
}

U0 StreamFrame(I64 mode)
{
  I64 i,n=3,*bp=GetRBP,flags;
  U8 *pc[14],*want[14],*entry="ExePutS",*code;
  CCmpCtrl *cc=Fs->last_cc;
  for (i=0;i<14;i++) pc[i]=Caller(i);
  want[2]="ExeCmdLine";
  if (mode==7) {
    want[n++]="ExePutS";
    want[n++]="StreamExePrint";
    want[n++]=NULL;
    want[n++]="ExeCmdLine";
  }
  want[n++]="PrsStreamBlk";
  want[n++]="Lex";
  if (mode==5 || mode==22) {
    want[n++]="PrsStreamBlk";
    want[n++]="Lex";
  }
  if (mode==3 || mode==4 || mode==6 || mode==8 || mode>=11) {
    if (mode==8) want[n++]="PrsGlblVarLst";
    if (12<=mode<=19) want[n++]="PrsStmt";
    switch (mode) {
      case 13: want[n++]="PrsIf"; break;
      case 14: want[n++]="PrsWhile"; break;
      case 15: want[n++]="PrsFor"; break;
      case 16: want[n++]="PrsDoWhile"; break;
      case 17: want[n++]="PrsSwitch"; break;
      case 18: want[n++]="PrsTryBlk"; break;
    }
    if (mode==19 || mode==20) {
      want[n++]="PrsStmt";
      want[n++]="PrsFun";
      want[n++]="PrsGlblVarLst";
    }
    if (mode==21) want[n++]="PrsIf";
    want[n++]="PrsStmt";
    want[n++]="LexStmt2Bin";
    want[n++]="ExeCmdLine";
  }
  if (mode==6) {
    want[n++]="PrsStreamBlk";
    want[n++]="Lex";
  }
  if (mode==2 || mode==4) entry="ExePutS2";
  if (mode==9) entry="ExeDoc";
  if (mode==10) cc=stream_frame_lex;
  if (!StreamSite(pc[0],"StreamFrame") || bp[1]!=pc[1]) return;
  for (i=2;i<n;i++) {
    bp=*bp;
    if (!ChkPtr(bp) || bp[1]!=pc[i]) return;
    if (want[i] && !StreamSite(pc[i],want[i])) return;
    if (i==2 || !want[i-1]) {
      code=bp[2];
      if (!code || pc[i-1]<code || pc[i-1]-code>128) return;
    } else if (mode==7 && (i==4 || i==5)) {
      if (i==5) cc=cc->last;
    } else if (bp[2]!=cc) return;
    if (i==6 && 12<=mode<=20) {
      flags=CMPF_PRS_SEMICOLON;
      if (mode==20) flags=0;
      if (bp[3]!=(mode==18) || (bp[4]!=0)!=(14<=mode<=17) || bp[5]!=flags) return;
    }
    if (i==6 && mode==8 && (bp[3] || !bp[4] || bp[5] || bp[6])) return;
    if (i==7 && mode==19 && (bp[3] || bp[4] || bp[5])) return;
  }
  bp=*bp;
  if (!ChkPtr(bp) || bp[1]!=pc[n] || bp[2]!=cc) return;
  if (mode!=10 && !StreamSite(pc[n++],entry)) return;
  if (!StreamSite(pc[n],"StreamCalls")) return;
  try {
    throw('Frame',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    for (i=1;i<8 && Fs->except_callers[i]==pc[i];i++);
    if (i==8 && StreamSite(Fs->except_callers[0],"StreamFrame"))
      stream_frame_bits|=1<<(mode-1);
  }
}

U0 StreamCalls()
{
  CCmpCtrl *outer=Fs->last_cc;
  CDoc *doc=DocNew;
  stream_frame_bits=0;
  ExePutS("#exe {StreamFrame(1);};");
  ExePutS2("#exe {StreamFrame(2);};");
  ExePutS("1;#exe {StreamFrame(3);};");
  ExePutS2("1;#exe {StreamFrame(4);};");
  ExePutS("#exe {#exe {StreamFrame(5);};};");
  ExePutS("#exe {1;#exe {StreamFrame(6);};};");
  ExePutS("#exe {StreamExePrint(\"StreamFrame(7);\");};");
  ExePutS("I64 stream_glbl=7;#exe {StreamFrame(8);};");
  DocPrint(doc,"#exe {StreamFrame(9);};");
  ExeDoc(doc);
  DocDel(doc);
  stream_frame_lex=CmpCtrlNew(StrNew("#exe {StreamFrame(10);};"));
  Lex(stream_frame_lex);
  CmpCtrlDel(stream_frame_lex);
  ExePutS(";#exe {StreamFrame(11);};");
  ExePutS("{1;#exe {StreamFrame(12);};}");
  ExePutS("if (1) 1;#exe {StreamFrame(13);};");
  ExePutS("while (0) 1;#exe {StreamFrame(14);};");
  ExePutS("for (;0;) 1;#exe {StreamFrame(15);};");
  ExePutS("do 1;#exe {StreamFrame(16);} while (0);");
  ExePutS("switch (1) {case 1: 1;#exe {StreamFrame(17);};}");
  ExePutS("try {1;} #exe {StreamFrame(18);} catch {Fs->catch_except=TRUE;}");
  ExePutS("U0 StreamFunA() {1;#exe {StreamFrame(19);};}");
  ExePutS("U0 StreamFunB() {#exe {StreamFrame(20);};}");
  ExePutS("if (1) #exe {StreamFrame(21);};");
  ExePutS("1;#exe {#exe {StreamFrame(22);};};");
  if (Fs->last_cc==outer) stream_frame_bits|=1<<22;
  "Stream callers %X DONE\n",stream_frame_bits;
}

StreamCalls;
