// Compare the same key stream in the two guests. Printing a sample adds
// text to the stock terminal, so measure the heap again after each line.
U0 MacroTime()
{
  CJob head,*jobs=CAlloc(128*sizeof(CJob)),*key;
  I64 i,j,t,used;
  U8 *st,*expected;
  QueInit(&head);
  for (i=0;i<128;i++) {
    key=&jobs[i];
    key->job_code=JOBT_MSG;
    if (i&1) key->msg_code=MSG_KEY_UP;
    else key->msg_code=MSG_KEY_DOWN;
    key->aux1=' '+(i%95);
    key->aux2=0x12340000+i;
    QueIns(key,head.last);
  }
  expected=SysMacro2Str(&head);
  for (i=0;i<9;i++) {
    used=Fs->data_heap->used_u8s;
    t=GetTSC;
    for (j=0;j<32;j++) {
      st=SysMacro2Str(&head);
      if (StrCmp(st,expected)) {
        "Macro output changed\n";
        Free(st);
        goto done;
      }
      Free(st);
    }
    t=GetTSC-t;
    if (Fs->data_heap->used_u8s!=used) {
      "Macro heap changed by %d\n",Fs->data_heap->used_u8s-used;
      break;
    }
    "Macro clocks %d %d\n",i,t;
  }
done:
  Free(expected);
  Free(jobs);
}

MacroTime;
