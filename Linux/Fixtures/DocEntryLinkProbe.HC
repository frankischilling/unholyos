// DocLink.HC selects the string by its flags. StrNew(NULL) makes a
// writable empty string on the document's heap.
U0 DocEntryLinkProbe()
{
  CDoc *doc=DocNew;
  CDocEntry e;
  CTask *owner=doc->mem_task;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  U8 *st;
  I64 bits=0;

  e.tag="FI:Tag.HC";
  e.aux_str="FI:Aux.HC";
  e.de_flags=DOCEF_TAG|DOCEF_AUX_STR;
  if (!DocEntryLink(doc,&e)) bits|=1;
  e.de_flags=DOCEF_LINK;
  if (!DocEntryLink(doc,&e)) bits|=2;
  e.de_flags|=DOCEF_TAG;
  st=DocEntryLink(doc,&e);
  if (st && st!=e.tag && !StrCmp(st,e.tag)) bits|=4;
  Free(st);
  e.de_flags|=DOCEF_AUX_STR;
  st=DocEntryLink(doc,&e);
  if (st && st!=e.aux_str && !StrCmp(st,e.aux_str)) bits|=8;
  Free(st);
  e.aux_str=NULL;
  st=DocEntryLink(doc,&e);
  if (st && !*st && MHeapCtrl(st)==Fs->data_heap) bits|=16;
  Free(st);
  e.de_flags=DOCEF_LINK|DOCEF_TAG;
  e.tag=NULL;
  st=DocEntryLink(doc,&e);
  if (st && !*st) bits|=32;
  Free(st);
  doc->mem_task=hc;
  try {
    st=DocEntryLink(doc,&e);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=64;
    Fs->catch_except=TRUE;
  }
  e.de_flags|=DOCEF_AUX_STR;
  e.aux_str="FI:Aux.HC";
  try {
    st=DocEntryLink(doc,&e);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=128;
    Fs->catch_except=TRUE;
  }
  doc->mem_task=owner;
  if (!hc->used_u8s && !Bt(&hc->locked_flags,HClf_LOCKED) &&
      !Bt(&bp->locked_flags,BPlf_LOCKED)) bits|=256;
  HeapCtrlDel(hc);
  Free(bp);
  DocDel(doc);
  "Entry links %X DONE\n",bits;
}

DocEntryLinkProbe;
