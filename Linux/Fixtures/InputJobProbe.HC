// Observe the compiler context inside Terry A. Davis's Kernel/Job.HC input path.
I64 input_bits;

Bool InputJobKey(I64,I64)
{
  return FALSE;
}

Bool InputJobText(U8 *st)
{
  if (!Bt(&Fs->task_flags,TASKf_INPUT_FILTER_TASK))
    return FALSE;
  if (!StrCmp(st,"before")) {
    if (Fs->last_cc->last==&Fs->next_cc)
      input_bits|=1;
    return TRUE;
  }
  if (!StrCmp(st,"inner 42%")) {
    input_bits|=2;
    if (Fs->last_cc->last!=&Fs->next_cc)
      input_bits|=4;
    return TRUE;
  }
  if (!StrCmp(st,"after")) {
    if (input_bits&2 && Fs->last_cc->last==&Fs->next_cc)
      input_bits|=8;
    return TRUE;
  }
  return FALSE;
}

U0 InputJobProbe()
{
  I64 ch,sc;
  CKeyDevEntry *entry=KeyDevAdd(&InputJobKey,&InputJobText,0x20000000);
  input_bits=0;
  InStr("\"before\";In(\"inner %%d%%%%\",42);\"after\";In(\"abc\");");
  while (Fs->next_input_filter_task!=Fs) Yield;
  KeyDevRem(entry);
  if (ScanKey(&ch,&sc) && ch=='a' && !sc &&
      ScanKey(&ch,&sc) && ch=='b' && !sc &&
      ScanKey(&ch,&sc) && ch=='c' && !sc && !ScanKey(&ch,&sc))
    input_bits|=16;
  if (Fs->last_input_filter_task==Fs && !Bt(&Fs->task_flags,TASKf_FILTER_INPUT))
    input_bits|=32;
  "Input jobs %X DONE\n",input_bits;
}

InputJobProbe;
