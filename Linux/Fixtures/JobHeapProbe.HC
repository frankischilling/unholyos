// TaskExe, TaskText and TaskMsg allocate job records in Adam's heap.
// Use an empty pool on a single CPU and restore Adam before enabling interrupts.
U0 JobHeapProbe()
{
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp),*save=adam_task->data_heap;
  U8 *arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE),*big=CAlloc(65537);
  I64 flags,used,bits=0,i;
  Bool single=SingleUser(TRUE);
  MemSet(big,'a',65536);
  for (i=0;i<15;i++) {
    if (i==12) BlkPoolAdd(bp,arena,32);
    used=hc->used_u8s;
    flags=GetRFlags;
    CLI
    try {
      adam_task->data_heap=hc;
      switch (i) {
        case 0: TaskExe(Fs,NULL,"1;",0); break;
        case 1: TaskText(Fs,NULL,"2;",0); break;
        case 2: TaskMsg(Fs,NULL,MSG_KEY_DOWN,'a',0,0); break;
        case 3: PostMsg(Fs,MSG_KEY_DOWN,'b',0); break;
        case 4: Msg(MSG_KEY_DOWN,'c',0); break;
        case 5: In("input"); break;
        case 6: InStr("3;"); break;
        case 7: XTalk(Fs,"text"); break;
        case 8: XTalkStr(Fs,"4;"); break;
        case 9: PostMsgWait(Fs,MSG_KEY_DOWN,'d',0); break;
        case 10: XTalkWait(Fs,"more"); break;
        case 11: XTalkStrWait(Fs,"5;"); break;
        case 12: TaskExe(Fs,NULL,big,0); break;
        case 13: TaskText(Fs,NULL,big,0); break;
        case 14:
          if (!TaskExe(Fs,NULL,NULL,0) && !TaskText(Fs,NULL,NULL,0) &&
              !TaskMsg(NULL,NULL,MSG_KEY_DOWN,'d',0,0) && hc->used_u8s==used)
            bits|=1<<i;
          break;
      }
      adam_task->data_heap=save;
    } catch {
      adam_task->data_heap=save;
      if (Fs->except_ch=='OutMem' && (i<12 && !hc->used_u8s ||
          12<=i<14 && hc->used_u8s==used+sizeof(CJob)+sizeof(CMemUsed)))
        bits|=1<<i;
      Fs->catch_except=TRUE;
    }
    SetRFlags(flags);
  }
  SingleUser(single);
  HeapCtrlDel(hc);
  Free(bp);
  Free(arena);
  Free(big);
  "Job heap %X DONE\n",bits;
}

JobHeapProbe;
