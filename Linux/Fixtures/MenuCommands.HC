// Terry A. Davis's Adam/Menu.HC. Parse siblings one call at a time.
U0 MenuCommands()
{
  CCmpCtrl *cc=CmpCtrlNew(
      "Root { Child(,2+3); More { VeryLongNestedCommand(,,9); } }"
      "Next(7,,8); Tail(); }",CCF_DONT_FREE_BUF);
  CMenuEntry *a,*b,*c,*sub;
  CMenu *old=Fs->cur_menu,*m;
  CDC *dc;
  I64 bits=0;

  Lex(cc);
  a=MenuNewSub(cc,Fs);
  if (a && !a->next && a->dir && !StrCmp(a->name,"Root") &&
      cc->token==TK_IDENT && !StrCmp(cc->cur_str,"Next")) bits|=1;
  if (a && (sub=a->sub) && sub->arg1==5 && !sub->arg2 &&
      sub->msg_code==MSG_KEY_DOWN_UP && sub->next && sub->next->dir &&
      sub->next->sub && sub->next->sub->arg2==9) bits|=2;
  if (a && MenuEntryWidth(a)==6 && MenuEntryWidth(a->sub)==6) bits|=4;
  b=MenuNewSub(cc,Fs);
  if (b && !b->next && b->msg_code==7 && !b->arg1 && b->arg2==8 &&
      cc->token==TK_IDENT && !StrCmp(cc->cur_str,"Tail")) bits|=8;
  c=MenuNewSub(cc,Fs);
  if (c && c->msg_code==MSG_KEY_DOWN_UP && !c->arg1 && !c->arg2 &&
      cc->token=='}' && !MenuNewSub(cc,Fs) && cc->token=='}') bits|=16;
  if (a && b) a->next=b;
  MenuDelSub(a);
  MenuDelSub(NULL);
  if (b && !StrCmp(b->name,"Next")) bits|=32;
  MenuDelSub(b);
  MenuDelSub(c);
  CmpCtrlDel(cc);

  m=MenuPush("ABC { ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijk(,42); }");
  if (MenuTask==Fs && m->task==Fs && m->next==old && MenuEntryWidth(m->sub)==32 &&
      MenuEntryFind(m,"ABC/ABCDEFGHIJKLMNOPQRSTUVWXYZabcde")==m->sub->sub)
    bits|=64;
  dc=DCNew(GR_WIDTH,GR_HEIGHT);
  DrawMenu(dc);
  if (GrPeek(dc,GR_WIDTH-2,2)==BLUE) bits|=128;
  DCDel(dc);
  MenuPop;
  if (Fs->cur_menu==old) bits|=256;
  "Menu commands %X DONE\n",bits;
}
MenuCommands;
