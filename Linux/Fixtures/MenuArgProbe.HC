// Check the caller's compiler queue during Terry A. Davis's Adam/Menu.HC.
CCmpCtrl *ma_outer;
I64 ma_order,ma_mask,ma_stream;

I64 MenuArgCall(I64 n)
{
  CMenu *nested;
  ma_order=ma_order*10+n;
  if (Fs->last_cc==ma_outer && ma_outer->next==&Fs->next_cc)
    ma_mask|=1<<n;
  if (n==2) {
    nested=MenuNew("Inside(,MenuArgCall(3));");
    if (nested && nested->sub && nested->sub->arg1==33 &&
        Fs->last_cc==ma_outer) ma_mask|=1;
    MenuDel(nested);
  }
  return n*11;
}

U0 MenuArgProbe()
{
  I64 bits=0;
  CCmpCtrl *cc;
  CMenuEntry *e;
  CMenu *m,*old=Fs->cur_menu;
  ma_outer=Fs->last_cc;
  ma_mask=ma_order=ma_stream=0;
  m=MenuNew("Top { Child(MenuArgCall(1),MenuArgCall(2),MenuArgCall(4));"
      "Numbers(3.75,-2.75,0x100000001); Empty(,,); }",0x123456789);
  if (m && m->task==Fs && m->flags==0x123456789 && m->sub && m->sub->dir)
    bits|=1;
  if ((e=MenuEntryFind(m,"Top/Child")) && e->msg_code==11 &&
      e->arg1==22 && e->arg2==44 && ma_order==1234) bits|=2;
  if (ma_mask==31) bits|=4;
  if ((e=MenuEntryFind(m,"Top/Numbers")) && e->msg_code==3 &&
      e->arg1==-2 && e->arg2==0x100000001) bits|=8;
  if ((e=MenuEntryFind(m,"Top/Empty")) && e->msg_code==MSG_KEY_DOWN_UP &&
      !e->arg1 && !e->arg2 && !e->next) bits|=16;
  MenuDel(m);
  cc=CmpCtrlNew("Single(,MenuArgCall(5),-9); Last();",CCF_DONT_FREE_BUF);
  Lex(cc);
  e=MenuNewSub(cc,Fs);
  if (e && !e->next && e->arg1==55 && e->arg2==-9 &&
      cc->token==TK_IDENT && !StrCmp(cc->cur_str,"Last") &&
      ma_order==12345 && ma_mask&32) bits|=32;
  MenuDelSub(e);
  CmpCtrlDel(cc);
  m=MenuPush("#exe {ma_stream=Fs->last_cc==ma_outer;}\n"
             "Action(,,MenuArgCall(6));");
  if (m && m->next==old && Fs->cur_menu==m &&
      m->sub && m->sub->arg2==66 && ma_order==123456) bits|=64;
  if (ma_stream && ma_mask&64) bits|=128;
  MenuPop;
  if (Fs->cur_menu==old && Fs->last_cc==ma_outer &&
      ma_outer->next==&Fs->next_cc) bits|=256;
  "Menu arguments %X DONE\n",bits;
}

MenuArgProbe;
