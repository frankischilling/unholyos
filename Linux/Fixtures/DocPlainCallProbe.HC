// Direct HolyC calls to the parsers and editor commands in Terry A. Davis's DocPlain.HC.
U0 DocPlainCallProbe()
{
  I64 flags=0,checks=0;
  U32 type=0;
  CCmpCtrl *cc=CmpCtrlNew("+UL+BK-UL+P,SEL+UNKNOWN;",CCF_DONT_FREE_BUF);
  CDoc *doc;
  CDocEntry *e;
  U8 *plain;
  CHash *cmd,*flag,*color;
  I64 cmd_cnt,flag_cnt,color_cnt;
  Lex(cc);
  if (PrsDocFlags(cc,&flags,&type)==47 && cc->token==',' &&
      flags==0x800010000000 && type==0x10000000)
    checks|=1;
  Lex(cc);
  if (PrsDocFlagSingle(cc,&flags,&type,TRUE)==30 && cc->token=='+' &&
      flags==0x800050000000 && type==0x50000000)
    checks|=2;
  if (PrsDocFlags(cc,&flags,&type)==-1 && cc->token==TK_IDENT &&
      !StrCmp(cc->cur_str,"UNKNOWN") && type==0x50000000)
    checks|=4;
  CmpCtrlDel(cc);
  doc=DocNew;
  cmd=HashFind("TX",doldoc.hash,DHT_DOC_CMD);
  flag=HashFind("UL",doldoc.hash,DHT_DOC_FLAG);
  color=HashFind("RED",doldoc.hash,DHT_COLOR);
  cmd_cnt=cmd->use_cnt;
  flag_cnt=flag->use_cnt;
  e=PrsDollarCmd(doc,"TX+UL,\"plain\"");
  if (e && e->type_u8==DOCT_TEXT && !StrCmp(e->tag,"plain") &&
      e->type&0x80000000 && e->de_flags&0x80000000)
    checks|=8;
  if (cmd->use_cnt>cmd_cnt && flag->use_cnt>flag_cnt)
    checks|=256;
  plain=Doc2PlainText(doc,e);
  if (plain && !StrCmp(plain,"TX+UL,\"plain\""))
    checks|=16;
  Free(plain);
  Free(e->tag);
  Free(e);
  color_cnt=color->use_cnt;
  e=PrsDollarCmd(doc,"RED");
  if (color->use_cnt>color_cnt && e->type_u8==DOCT_FOREGROUND && e->attr==RED)
    checks|=512;
  Free(e);
  e=DocPrint(doc,"$$BT,\"Action\"$$");
  doc->cur_entry=e;
  doc->cur_col=e->min_col;
  DocEntryToggle(doc);
  e=doc->head.next;
  if (e->type_u8==DOCT_TEXT && StrFind("Action",e->tag))
    checks|=32;
  DocDel(doc);
  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"a$$RED$$b$$FG$$\n");
  DocFlagsToggle(doc,DOCF_PLAIN_TEXT);
  if (doc->flags&DOCF_PLAIN_TEXT && doc->flags&DOCF_NO_CURSOR)
    checks|=64;
  DocFlagsToggle(doc,DOCF_PLAIN_TEXT);
  if (!(doc->flags&DOCF_PLAIN_TEXT) && doc->flags&DOCF_NO_CURSOR)
    checks|=128;
  DocDel(doc);
  "Plain calls %X DONE\n",checks;
}

DocPlainCallProbe;
