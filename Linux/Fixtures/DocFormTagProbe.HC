// List parsing and field refresh in Terry A. Davis's DocPlain.HC and DocForm.HC.
Bool FormTag(CDoc *doc,U8 *src,U8 *tag,I64 min_col,I64 value,U8 *expected)
{
  CDocEntry *e=DocPrint(doc,"%s",src);
  U8 *plain=Doc2PlainText(doc,e);
  Bool okay=e->tag && !StrCmp(e->tag,tag) && e->min_col==min_col &&
        e->data(I64)==value && plain && !StrCmp(plain,expected);
  Free(plain);
  return okay;
}

U0 DocFormTagProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *e;
  I64 checks=0;
  doc->flags|=DOCF_NO_CURSOR;
  DefineLstLoad("ST_FORM_FRUIT","Apple\0@fruit\0Berry\0");
  if (FormTag(doc,"$$LS,D=\"ST_FORM_FRUIT\"$$","[]",0,0,
              "LS,D=\"ST_FORM_FRUIT\""))
    checks|=1;
  if (FormTag(doc,"$$LS,\"Berry\",D=\"ST_FORM_FRUIT\"$$","[Berry]",1,0,
              "LS,\"[Berry]\",D=\"ST_FORM_FRUIT\""))
    checks|=2;
  if (FormTag(doc,"$$LS-P,\"fruit\",D=\"ST_FORM_FRUIT\"$$","[Apple]",1,0,
              "LS-P,\"[Apple]\",D=\"ST_FORM_FRUIT\""))
    checks|=4;
  if (FormTag(doc,"$$LS-P,\"[Berry]\",D=\"ST_FORM_FRUIT\"$$","[Berry]",1,1,
              "LS-P,\"[Berry]\",D=\"ST_FORM_FRUIT\""))
    checks|=8;
  if (FormTag(doc,"$$LS-P,\"oops\",D=\"ST_FORM_FRUIT\"$$","[]",1,-1,
              "LS-P,D=\"ST_FORM_FRUIT\""))
    checks|=16;
  if (FormTag(doc,"$$LS-P,D=\"ST_FORM_FRUIT\"$$","[]",0,-2,
              "LS-P,D=\"ST_FORM_FRUIT\""))
    checks|=32;
  if (FormTag(doc,"$$LS-P,\"loose\"$$","[]",1,0,
              "LS-P,\"[]\""))
    checks|=64;
  if (FormTag(doc,"$$MA,LM=\"Do;\"$$","Do;",0,0,
              "MA,LM=\"Do;\""))
    checks|=128;
  e=DocPrint(doc,"$$CB,\"Check\"$$");
  DocDataFmt(doc,e,0);
  if (!(e->de_flags&DOCEF_CHECKED_COLLAPSED) && !StrCmp(e->tag,"[X] Check"))
    checks|=256;
  DocRecalc(doc);
  if (!StrCmp(e->tag,"[ ] Check"))
    checks|=512;
  e=DocPrint(doc,"%s","$$DA-P,A=\"%d\"$$");
  doc->cur_entry=e;
  doc->cur_col=12;
  DocDataFmt(doc,e,5);
  if (doc->cur_col==12 && e->max_col==2 && !StrCmp(e->tag,"5_"))
    checks|=1024;
  DocDel(doc);
  "Form tags %X DONE\n",checks;
}

DocFormTagProbe;
