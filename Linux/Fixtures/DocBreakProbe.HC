U0 DocBreakProbe()
{
  CDoc *doc=DocNew;
  I64 checks=0;
  try {
    if (DocLock(doc) && !DocLock(doc))
      checks|=1;
    "Doc break locked\n";
    while (!(Fs->task_flags & 1<<TASKf_PENDING_BREAK))
      Sleep(10);
    DocUnlock(doc);
  } catch {
    if (Fs->except_ch=='Break')
      checks|=2;
    Fs->catch_except=TRUE;
  }
  if (!doc->owning_task && !(doc->locked_flags & 1) &&
      !(Fs->task_flags & (1<<TASKf_BREAK_LOCKED|1<<TASKf_PENDING_BREAK)))
    checks|=4;
  if (DocLock(doc) && DocUnlock(doc))
    checks|=8;
  if (BreakLock) {
    if (DocLock(doc) && DocUnlock(doc) &&
        Fs->task_flags & 1<<TASKf_BREAK_LOCKED)
      checks|=16;
    BreakUnlock;
  }
  DocDel(doc);
  "Doc break %X DONE\n",checks;
}

DocBreakProbe;
