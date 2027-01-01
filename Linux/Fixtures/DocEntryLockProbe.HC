// Force allocation failure inside each caller while it holds the document.
U0 DocEntryLockProbe()
{
  CDoc *doc=DocNew;
  CTask *owner=doc->mem_task;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  I64 bits=0,flags=0;

  doc->cur_entry=DocPrint(doc,"$$LK,\"Open\",A=\"FI:B:/Target.HC\"$$");
  doc->mem_task=hc;
  try {
    LinkChkDoc(doc,&flags);
  } catch {
    if (Fs->except_ch=='OutMem' && doc->locked_flags&1 && doc->owning_task==Fs)
      bits|=1;
    Fs->catch_except=TRUE;
  }
  DocUnlock(doc);
  try {
    DocPutKey(doc,0,SC_F5);
  } catch {
    if (Fs->except_ch=='OutMem' && doc->locked_flags&1 && doc->owning_task==Fs)
      bits|=2;
    Fs->catch_except=TRUE;
  }
  DocUnlock(doc);
  doc->mem_task=owner;
  if (!flags && DocLock(doc)) {
    DocUnlock(doc);
    bits|=4;
  }
  HeapCtrlDel(hc);
  Free(bp);
  DocDel(doc);
  "Entry locks %X DONE\n",bits;
}

DocEntryLockProbe;
