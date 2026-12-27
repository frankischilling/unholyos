// Adam/DolDoc/DocNew.HC::DocLock and Kernel/KExcept.HC::BreakLock
// by Terry A. Davis.
U0 DocLockOwnerProbe()
{
  CDoc *doc=DocNew;
  I64 bits=0;
  Bool old=BreakUnlock;

  doc->flags|=DOCF_NO_CURSOR;
  doc->locked_flags=8;
  if (DocLock(doc) && doc->owning_task==Fs && doc->locked_flags==9 &&
      Bt(&Fs->task_flags,TASKf_BREAK_LOCKED) && doc->flags&DOCF_BREAK_UNLOCKED)
    bits|=1;
  if (!DocLock(doc) && DocUnlock(doc) && !doc->owning_task &&
      !Bt(&Fs->task_flags,TASKf_BREAK_LOCKED) && doc->locked_flags==8)
    bits|=2;

  // A clear lock bit can coexist with a saved owner. Keep the saved
  // break state in this case, including the decision to unlock on exit.
  doc->flags&=~DOCF_BREAK_UNLOCKED;
  doc->owning_task=Fs;
  if (DocLock(doc) && !(doc->flags&DOCF_BREAK_UNLOCKED) &&
      !Bt(&Fs->task_flags,TASKf_BREAK_LOCKED))
    bits|=4;
  if (DocUnlock(doc) && !DocUnlock(doc) && !doc->owning_task &&
      !Bt(&Fs->task_flags,TASKf_BREAK_LOCKED))
    bits|=8;
  BreakLock;
  doc->owning_task=Fs;
  doc->flags|=DOCF_BREAK_UNLOCKED;
  if (DocLock(doc) && doc->flags&DOCF_BREAK_UNLOCKED &&
      Bt(&Fs->task_flags,TASKf_BREAK_LOCKED))
    bits|=16;
  if (DocUnlock(doc) && !Bt(&Fs->task_flags,TASKf_BREAK_LOCKED))
    bits|=32;
  BreakUnlock;

  BreakLock;
  if (DocLock(doc) && !(doc->flags&DOCF_BREAK_UNLOCKED) && DocUnlock(doc) &&
      Bt(&Fs->task_flags,TASKf_BREAK_LOCKED))
    bits|=64;
  BreakUnlock;
  if (doc->flags&DOCF_NO_CURSOR && doc->locked_flags==8 && !doc->owning_task)
    bits|=128;
  doc->locked_flags=0;
  DocDel(doc);
  if (old)
    BreakLock;
  "Doc lock owner %X DONE\n",bits;
}

DocLockOwnerProbe;
