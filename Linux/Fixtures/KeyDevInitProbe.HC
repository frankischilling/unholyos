// Terry A. Davis's Kernel/KeyDev.HC. Restore the live list before returning.
I64 kd_late;

Bool KDLateKey(I64 ch,I64 sc)
{
  if (ch=='z' && sc==42) kd_late|=1;
  return TRUE;
}

Bool KDLateString(U8 *st)
{
  if (!StrCmp(st,"tail")) kd_late|=2;
  return TRUE;
}

U0 KeyDevInitProbe()
{
  CKeyDevGlbls saved;
  CKeyDevEntry *head=&keydev.put_key_head,*filter,*raw,*tail;
  CTask *last=Fs->last_input_filter_task;
  CDoc *doc=Fs->put_doc;
  I64 i,ch,sc,bits=0,flags=GetRFlags,display=Fs->display_flags;
  U8 *stk=GetRSP;
  Bool old;
  U0 (*init)();
  init=&KeyDevInit;
  CLI
  MemCpy(&saved,&keydev,sizeof(CKeyDevGlbls));
  keydev.ctrl_alt_in_irq_flags=-1;
  head->priority=1;
  head->flags=KDF_HAS_DESCS;
  (*init)();
  filter=head->next;
  raw=head->last;
  if (filter->next==raw && raw->last==filter && filter->last==head &&
      raw->next==head && !head->priority && !head->flags &&
      filter->priority==0x40000000 && raw->priority==0x60000000) bits|=1;
  if (filter->put_key==&KDInputFilterPutKey &&
      filter->put_s==&KDInputFilterPutS &&
      raw->put_key==&KDRawPutKey && raw->put_s==&KDRawPutS) bits|=2;
  if (keydev.ctrl_alt_in_irq_flags==0xA0200C &&
      !StrCmp(keydev.ctrl_alt_no_shift_descs[2],"Cmd /Break Execution") &&
      !StrCmp(keydev.ctrl_alt_no_shift_descs[19],"Cmd /Terminal Window") &&
      !keydev.ctrl_alt_shift_descs[2] && !keydev.fp_ctrl_alt_cbs[0]) bits|=4;
  old=LBtr(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  Fs->put_doc=NULL;
  LBts(&Fs->display_flags,DISPLAYf_NOT_RAW);
  LBtr(&Fs->display_flags,DISPLAYf_SILENT);
  if (!(*filter->put_key)('x',1) && !(*filter->put_s)("x") &&
      !(*raw->put_key)('x',1) && !(*raw->put_s)("x")) bits|=8;
  tail=KeyDevAdd(&KDLateKey,&KDLateString,0x70000000);
  kd_late=0;
  PutKey('z',42);
  PutS("tail");
  if (kd_late==3) bits|=16;
  KeyDevRem(tail);
  LBtr(&Fs->display_flags,DISPLAYf_NOT_RAW);
  if ((*raw->put_key)(0,0) && (*raw->put_s)("")) bits|=32;
  Fs->display_flags=display;
  Fs->put_doc=doc;
  Fs->last_input_filter_task=Fs;
  LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  if ((*filter->put_key)('q',0x4321) && (*filter->put_s)("AZ") &&
      ScanMsg(&ch,&sc,1<<MSG_KEY_DOWN)==MSG_KEY_DOWN && ch=='q' && sc==0x4321 &&
      ScanMsg(&ch,&sc,1<<MSG_KEY_DOWN)==MSG_KEY_DOWN && ch=='A' && !sc &&
      ScanMsg(&ch,&sc,1<<MSG_KEY_DOWN)==MSG_KEY_DOWN && ch=='Z' && !sc) bits|=64;
  LBEqu(&Fs->task_flags,TASKf_INPUT_FILTER_TASK,old);
  Fs->last_input_filter_task=last;
  KeyDevRem(raw);
  KeyDevRem(filter);
  for (i=0;i<26;i++) {
    Free(keydev.ctrl_alt_no_shift_descs[i]);
    Free(keydev.ctrl_alt_shift_descs[i]);
  }
  Free(keydev.fp_ctrl_alt_cbs);
  Free(keydev.ctrl_alt_no_shift_descs);
  Free(keydev.ctrl_alt_shift_descs);
  MemCpy(&keydev,&saved,sizeof(CKeyDevGlbls));
  if (GetRSP==stk && !(GetRFlags&0x200)) bits|=128;
  SetRFlags(flags);
  "Key devices %X DONE\n",bits;
}

KeyDevInitProbe;
