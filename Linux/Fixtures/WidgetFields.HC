// Exercise Terry A. Davis's Adam/DolDoc/DocWidgetWiz.HC. Supply values
// when DocForm opens the form, then capture each output call before parsing.
CTask *wiw_owner;
I64 wiw_n,wiw_kind,wiw_size,wiw_mode;
U8 *wiw_record,*wiw_pc[2][6],wiw_out[256];
Bool wiw_ok;

U0 WiwFill(U8 *p)
{
  CEdText *t=p;
  CEdSong *s=p;
  CEdHtmlCode *h=p;
  CEdMacroMenu *m=p;
  CEdBttn *b=p;
  CEdCursorMovement *c=p;
  CEdCheckBox *e=p;
  CEdLst *l=p;
  CEdHexEd *x=p;
  CEdBin *i=p;
  CEdTree *r=p;
  switch (wiw_kind) {
    case 0:
      StrCpy(t->tag,"H\"i");
      t->margin_rel=t->left_x=t->blink=t->tree=t->collapsed=TRUE;
      StrCpy(t->shift_x,"7");
      StrCpy(t->shift_y,"-3");
      StrCpy(t->scroll_x,"9");
      StrCpy(t->define_str,"ST_COLORS");
      StrCpy(t->html_link,"/abc");
      break;
    case 1:
      StrCpy(s->tag,"Title");
      StrCpy(s->song,"1A");
      break;
    case 2:
      StrCpy(h->tag,"<br>");
      break;
    case 3:
    case 4:
      if (wiw_mode!=2) StrCpy(m->tag,"Act");
      m->popup=m->blink=m->margin_rel=m->left_is_in_str=TRUE;
      m->underline=m->escape=FALSE;
      StrCpy(m->left_exp,"42");
      StrCpy(m->left_macro,"Test;");
      StrCpy(m->shift_x,"2");
      StrCpy(m->shift_y,"3");
      StrCpy(m->scroll_x,"-4");
      break;
    case 5:
      b->popup=b->center_x=b->margin_rel=b->left_is_in_str=TRUE;
      b->escape=FALSE;
      b->quote=wiw_mode==1;
      StrCpy(b->tag,"OK");
      StrCpy(b->left_macro,"Hi\";");
      StrCpy(b->left_exp,"41");
      break;
    case 6:
      c->page_rel=c->right_x=c->center_y=TRUE;
      c->quote=wiw_mode==1;
      if (wiw_mode) StrCpy(c->left_exp,"23");
      if (wiw_mode==2) StrCpy(c->right_exp,"42");
      break;
    case 7:
      StrCpy(e->tag,"Yes");
      if (wiw_mode) {
        e->refresh=TRUE;
        e->type=RT_U32-RT_I8;
      }
      break;
    case 8:
      if (wiw_mode) {
        StrCpy(l->tag,"Mode");
        l->refresh=TRUE;
        l->type=RT_I32-RT_I8;
      }
      StrCpy(l->define_str,"ST_COLORS");
      break;
    case 9:
      if (wiw_mode) {
        x->zero=FALSE;
        x->refresh=TRUE;
        x->cnt=42;
        x->cols=8;
      }
      break;
    case 10:
      StrCpy(i->bin_ptr_link_file,"A:/Test.DD");
      if (wiw_mode) StrCpy(i->bin_ptr_link_tag,"Anchor");
      break;
    case 11:
      StrCpy(r->tag,"Node");
      r->collapsed=!wiw_mode;
      if (wiw_mode) r->indent=3;
      break;
  }
}

U0 WiwNew(U8 *p)
{
  I64 i,*bp=GetRBP,j;
  if (Fs!=wiw_owner || wiw_n>=2) return;
  j=wiw_n++;
  bp=*bp;
  for (i=0;i<6;i++) wiw_pc[j][i]=Caller(i+1);
  if (!j) {
    wiw_record=p;
    wiw_ok=p && bp[2]==wiw_size;
  } else if (wiw_ok && bp[2]==sizeof(CDoc))
    WiwFill(wiw_record);
  else
    wiw_ok=FALSE;
}

Bool WiwSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(wiw_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool WiwKey(I64,I64)
{
  return FALSE;
}

Bool WiwPut(U8 *s)
{
  I64 i;
  if (Fs!=wiw_owner) return FALSE;
  i=StrLen(wiw_out);
  if (i+StrLen(s)+1>=sizeof(wiw_out))
    wiw_ok=FALSE;
  else {
    wiw_out[i]='|';
    StrCpy(wiw_out+i+1,s);
  }
  return TRUE;
}

Bool WiwTry(I64 m,I64 size,U8 *cmd,I64 mode,U8 *expected)
{
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*copy;
  Bool old=Raw(FALSE),ok;
  CKeyDevEntry *hook=KeyDevAdd(&WiwKey,&WiwPut,0x1321,TRUE);
  CDoc *prev=Fs->put_doc,*doc=DocNew;
  I64 sp=GetRSP;
  I64 noreg err=0;
  wiw_kind=m;
  wiw_size=size;
  wiw_mode=mode;
  wiw_ok=FALSE;
  wiw_n=0;
  *wiw_out=0;
  Fs->put_doc=doc;
  if (mode&8) TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
  else TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  wiw_owner=Fs;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&WiwNew;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (m) {
      case 0: EdInsText; break;
      case 1: EdInsSong; break;
      case 2: EdInsHtml; break;
      case 3: EdInsMacroMenu(TRUE); break;
      case 4: EdInsMacroMenu(FALSE); break;
      case 5: EdInsBttn; break;
      case 6: EdInsCursorMovement; break;
      case 7: EdInsCheckBox; break;
      case 8: EdInsLst; break;
      case 9: EdInsHexEd; break;
      case 10: EdInsBin(37,DOCT_INS_BIN); break;
      case 11: EdInsTree; break;
    }
  } catch {
    Fs->catch_except=TRUE;
    err=Fs->except_ch;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  wiw_owner=NULL;
  sp=GetRSP-sp;
  Fs->put_doc=prev;
  KeyDevRem(hook);
  Raw(old);
  ok=!err && !sp && wiw_ok && wiw_n==2 &&
     WiwSite(0,0,"MAlloc") && WiwSite(0,1,"CAlloc") &&
     WiwSite(0,2,cmd) && WiwSite(0,3,"WiwTry") &&
     WiwSite(1,2,"DocNew") && WiwSite(1,3,"DocForm") &&
     WiwSite(1,4,cmd) && WiwSite(1,5,"WiwTry");
  if (m==11) {
    copy=DocSave(doc);
    ok=ok && !*wiw_out && copy && !StrCmp(copy,expected);
    Free(copy);
  } else
    ok=ok && !StrCmp(wiw_out,expected);
  DocDel(doc);
  return ok;
}

U0 WidgetFields()
{
  I64 bits=0;
  if (WiwTry(0,sizeof(CEdText),"EdInsText",0,
             "|$$TX+LX+MRX+BK+TR+C,\"H\\\"i\"|,SX=7|,SY=-3|,SCX=9|,D=\"ST_COLORS\"|,HTML=\"/abc\"|$$")) Bts(&bits,0);
  if (WiwTry(1,sizeof(CEdSong),"EdInsSong",0,"|$$SO,\"Title\",A=\"1A\"$$")) Bts(&bits,1);
  if (WiwTry(2,sizeof(CEdHtmlCode),"EdInsHtml",0,"|$$HC,\"<br>\"$$")) Bts(&bits,2);
  if (WiwTry(3,sizeof(CEdMacroMenu),"EdInsMacroMenu",0,
             "|$$MA+PU-X+MRX+BK-UL-X+LIS,\"Act\"|,LE=42|,LM=\"Test;\"|,SX=2|,SY=3|,SCX=-4|$$")) Bts(&bits,3);
  if (WiwTry(4,sizeof(CEdMacroMenu),"EdInsMacroMenu",0,
             "|$$MU+PU-X+MRX+BK-UL-X+LIS,\"Act\"|,LE=42|,LM=\"Test;\"|,SX=2|,SY=3|,SCX=-4|$$")) Bts(&bits,4);
  if (WiwTry(5,sizeof(CEdBttn),"EdInsBttn",0,
             "|$$BT+PU-X+CX+MRX-X+LIS,\"OK\"|,LE=41|,LM=\"Hi\\\";\"|$$")) Bts(&bits,5);
  if (WiwTry(6,sizeof(CEdCursorMovement),"EdInsCursorMovement",0,
             "|$$CM+RX+CY+PRY-LE-RE|$$")) Bts(&bits,6);
  if (WiwTry(7,sizeof(CEdCheckBox),"EdInsCheckBox",0,"|$$$$CB,\\\"Yes\\\"$$$$")) Bts(&bits,7);
  if (WiwTry(8,sizeof(CEdLst),"EdInsLst",0,"|$$$$LS,D=\\\"ST_COLORS\\\"$$$$")) Bts(&bits,8);
  if (WiwTry(9,sizeof(CEdHexEd),"EdInsHexEd",0,"|$$$$HX,128,4$$$$")) Bts(&bits,9);
  if (WiwTry(10,sizeof(CEdBin),"EdInsBin",0,
             "|$$IB,\"<37>\",BI=37,BP=\"A:/Test.DD,1\"$$")) Bts(&bits,10);
  if (WiwTry(11,sizeof(CEdTree),"EdInsTree",0,
             "$$TR,\"Node\"$$\n$$ID,2$$*\n$$ID,-2$$\x05")) Bts(&bits,11);
  if (WiwTry(5,sizeof(CEdBttn),"EdInsBttn",1,
             "|$$$$BT+PU-X+CX+MRX-X+LIS,\\\"OK\\\"|,LE=41|,LM=\\\"Hi\\\";\\\"|$$$$")) Bts(&bits,12);
  if (WiwTry(6,sizeof(CEdCursorMovement),"EdInsCursorMovement",1,
             "|$$|$$CM+RX+CY+PRY-RE|,LE=23|$$|$$")) Bts(&bits,13);
  if (WiwTry(7,sizeof(CEdCheckBox),"EdInsCheckBox",1,
             "|$$$$CB+RD,RT=U32,\\\"Yes\\\"$$$$")) Bts(&bits,14);
  if (WiwTry(8,sizeof(CEdLst),"EdInsLst",1,
             "|$$$$LS+RD,RT=I32,\\\"Mode\\\",D=\\\"ST_COLORS\\\"$$$$")) Bts(&bits,15);
  if (WiwTry(9,sizeof(CEdHexEd),"EdInsHexEd",1,"|$$$$HX-Z+RD,42,8$$$$")) Bts(&bits,16);
  if (WiwTry(10,sizeof(CEdBin),"EdInsBin",1,
             "|$$IB,\"<37>\",BI=37,BP=\"A:/Test.DD,Anchor\"$$")) Bts(&bits,17);
  if (WiwTry(11,sizeof(CEdTree),"EdInsTree",1,
             "$$TR-C,\"Node\"$$\n$$ID,3$$*\n$$ID,-3$$\x05")) Bts(&bits,18);
  if (WiwTry(3,sizeof(CEdMacroMenu),"EdInsMacroMenu",2,
             "|$$MA+PU-X+MRX+BK-UL-X+LIS|,LE=42|,LM=\"Test;\"|,SX=2|,SY=3|,SCX=-4|$$")) Bts(&bits,19);
  if (WiwTry(4,sizeof(CEdMacroMenu),"EdInsMacroMenu",2,"")) Bts(&bits,20);
  if (WiwTry(6,sizeof(CEdCursorMovement),"EdInsCursorMovement",2,
             "|$$CM+RX+CY+PRY|,LE=23|,RE=42|$$")) Bts(&bits,21);
  if (WiwTry(0,sizeof(CEdText),"EdInsText",8,"")) Bts(&bits,22);
  "\nWidget fields %X DONE\n",bits;
}

WidgetFields;
