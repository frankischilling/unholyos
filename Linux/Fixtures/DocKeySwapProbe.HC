// Check the scheduling and hook order in Terry A. Davis's Adam/DolDoc/DocPutKey.HC.
I64 dk_hook,dk_calls,dk_before,dk_after;

I64 KeyHook(CDoc *doc,U8 *data,I64 ch,I64 sc)
{
  if (data==&dk_hook && !doc->owning_task && ch=='x' && sc==0)
    dk_calls++;
  return dk_hook;
}

I64 DocKeyCodes()
{
  CDoc *doc=DocNew;
  CDocEntry *first;
  I64 checks=0;
  doc->flags|=DOCF_DONT_SWAP_OUT;
  doc->flags&=~(DOCF_OVERSTRIKE|DOCF_AUTO_SAVE);
  DocPrint(doc,"abc");
  first=doc->head.next;
  doc->cur_entry=first;
  doc->cur_col=2;
  DocPutKey(doc,0,SC_HOME|SCF_E0_PREFIX);
  if (doc->cur_entry==first && doc->cur_col==2)
    checks|=1;
  DocPutKey(doc,0,SC_END|SCF_E0_PREFIX);
  if (doc->cur_entry==first && doc->cur_col==2)
    checks|=2;
  DocPutKey(doc,0,SC_INS|SCF_E0_PREFIX);
  if (!(doc->flags&DOCF_OVERSTRIKE))
    checks|=4;
  doc->flags&=~DOCF_OVERSTRIKE;
  DocPutKey(doc,0,SC_INS|SCF_KEY_UP);
  if (doc->flags&DOCF_OVERSTRIKE)
    checks|=8;
  DocPutKey(doc,0,SC_INS|SCF_SHIFT|SCF_CTRL);
  if (doc->flags&DOCF_OVERSTRIKE)
    checks|=16;
  doc->flags&=~DOCF_OVERSTRIKE;
  DocPutKey(doc,CH_CTRLS,SCF_CTRL|SCF_SHIFT|SCF_KEY_UP);
  if (doc->flags&DOCF_AUTO_SAVE)
    checks|=32;
  doc->flags&=~DOCF_AUTO_SAVE;
  DocPutKey(doc,CH_CTRLP,SCF_CTRL|SCF_KEY_UP);
  if (doc->flags&DOCF_SUPERSCRIPT_MODE)
    checks|=64;
  DocPutKey(doc,CH_CTRLP,SCF_CTRL|SCF_KEY_UP);
  if (!(doc->flags&DOCF_SUPERSCRIPT_MODE))
    checks|=128;
  DocDel(doc);
  return checks;
}

U0 DocKeySwapProbe()
{
  CDoc *doc=DocNew;
  I64 n,checks=0;
  doc->flags&=~DOCF_DONT_SWAP_OUT;
  doc->user_put_data=&dk_hook;
  doc->user_put_key=&KeyHook;
  dk_calls=0;
  PUSHFD
  CLI
  dk_hook=1;
  n=Fs->swap_cnter;
  DocPutKey(doc,'x');
  if (dk_calls==1 && Fs->swap_cnter==n && doc->cur_entry==doc)
    checks|=1;
  dk_hook=0x100;
  n=Fs->swap_cnter;
  DocPutKey(doc,'x');
  dk_before=Fs->swap_cnter-n;
  if (dk_calls==2 && !dk_before && !doc->owning_task && doc->cur_entry==doc)
    checks|=2;
  doc->user_put_key=NULL;
  n=Fs->swap_cnter;
  DocPutKey(doc,'a');
  if (Fs->swap_cnter==n+1 && !doc->owning_task)
    checks|=4;
  DocLock(doc);
  n=Fs->swap_cnter;
  DocPutKey(doc,'b');
  if (Fs->swap_cnter==n+1 && doc->owning_task==Fs)
    checks|=8;
  DocUnlock(doc);
  doc->flags|=DOCF_DONT_SWAP_OUT;
  n=Fs->swap_cnter;
  DocPutKey(doc,'c');
  if (Fs->swap_cnter==n && !doc->owning_task)
    checks|=16;
  doc->flags&=~DOCF_DONT_SWAP_OUT;
  n=Fs->swap_cnter;
  DocPutKey(doc,CH_CTRLQ,SCF_CTRL);
  if (Fs->swap_cnter==n+1 && !doc->owning_task)
    checks|=32;
  n=Fs->swap_cnter;
  DocPrintPartial(doc,"A\nB");
  dk_after=Fs->swap_cnter-n;
  if (dk_after==2 && !doc->owning_task)
    checks|=64;
  POPFD
  DocDel(doc);
  "Key swaps %X %d %d codes %X DONE\n",checks,dk_before,dk_after,DocKeyCodes;
}

DocKeySwapProbe;
