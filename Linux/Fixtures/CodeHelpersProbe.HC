// Exercise the helpers in Terry A. Davis's Adam/DolDoc/DocCodeTools.HC.
U0 CodeHelpersProbe()
{
  I64 checks=0,size;
  CDoc *doc=DocNew;
  CRenum head,*r;
  CRILex *rx=CAlloc(sizeof(CRILex));
  CQueVectU8 *v;
  U8 *st;
  if (C_INDENT_SPACES==2 && ASM_RENUM_SPACING==5 && EF_REINDENT==0 &&
      EF_CMP_CHK==1 && EF_RENUM_ASM==2 && EF_CTRL_SLIDER==3 && EF_CH_SC==4 &&
      PU_SPACING==10 && DFT_ADDR_LINK_BIN_SIZE==64)
    checks|=1;
  if (sizeof(CRenum.label)==sizeof(CEdFindText.find_text) &&
      offset(CRenum.label)==16)
    checks|=2;
  if (offset(CRILex.was_new_line)==48 &&
      offset(CRILex.is_not_cont)==49)
    checks|=4;
  rx->cc1=CmpCtrlNew("(a[b]);{x;}",CCF_DONT_FREE_BUF);
  rx->cc2=CmpCtrlNew("(a[b]);{x;}",CCF_DONT_FREE_BUF);
  Lex(rx->cc1);
  EdRIExp(rx);
  if (!rx->depth && !rx->exp_depth && rx->cc1->token==';' && rx->cc2->token==')')
    checks|=8;
  if (EdRILex(rx)=='{' && rx->cc2->token==';')
    checks|=16;
  EdRIStmt(rx,FALSE);
  if (!rx->depth && !rx->cc1->token && rx->cc2->token=='}')
    checks|=32;
  CmpCtrlDel(rx->cc1);
  CmpCtrlDel(rx->cc2);
  Free(rx);

  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"#define OUT 1\n#define IN 2\n");
  DocTop(doc);
  doc->head.last->last->type|=DOCET_SEL;
  EdReplaceTroubleOne(doc,"#define","//<@%d@>",7,TRUE,TRUE);
  st=DocSave(doc,&size);
  if (!StrCmp(st,"#define OUT 1\n//<@7@> IN 2\n"))
    checks|=64;
  Free(st);
  EdReplaceTroubleOne(doc,"#define","//<@%d@>",7,FALSE,FALSE);
  EdReplaceTroubleAll(doc,TRUE,FALSE);
  st=DocSave(doc,&size);
  if (!StrCmp(st,"//<@1@> OUT 1\n//<@1@> IN 2\n"))
    checks|=128;
  Free(st);
  EdReplaceTroubleAll(doc,FALSE,FALSE);
  st=DocSave(doc,&size);
  if (!StrCmp(st,"#define OUT 1\n#define IN 2\n"))
    checks|=256;
  Free(st);
  DocDel(doc);

  doc=DocNew;
  DocPrint(doc,"@@one:\n JMP @@two\n@@two :\n");
  DocTop(doc);
  if (EdRAGetU8(doc)==-1)
    checks|=512;
  EdSelAll(doc,TRUE);
  DocTop(doc);
  if (EdRAGetU8(doc)=='@')
    checks|=1024;
  DocTop(doc);
  QueInit(&head);
  EdRACollect(doc,&head);
  if (head.next!=&head && head.next->next==head.last &&
      !StrCmp(head.next->label,"@@one") && !StrCmp(head.last->label,"@@two"))
    checks|=2048;
  while (head.next!=&head) {
    r=head.next;
    QueRem(r);
    Free(r);
  }
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"U0 F()\n{\n   x;\n}\n");
  DocGoToLine(doc,3);
  if (EdGoToFun(doc,FALSE,FALSE)) {
    v=EdRICode(doc);
    if (QueVectU8Get(v,2)==1)
      checks|=4096;
    QueVectU8Del(v);
  }
  DocGoToLine(doc,3);
  DocLock(doc);
  EdRemFunLeadingSpace(doc);
  if (!DocLock(doc))
    checks|=8192;
  DocUnlock(doc);
  st=DocSave(doc,&size);
  if (!StrCmp(st,"U0 F()\n{\nx;\n}\n"))
    checks|=16384;
  Free(st);
  DocDel(doc);
  "Code helpers %X %d %d DONE\n",checks,sizeof(CRILex),sizeof(CRenum);
}

CodeHelpersProbe;
