// Kernel/MultiProc.HC checks the CPU before allocating the Seth job.
// Keep the private heaps local to this single-CPU test.
U0 SpawnHeapChild(U8 *)
{
  while (TRUE) Yield;
}

I64 SpawnHeapValue(U8 *value)
{
  return value;
}

U0 SpawnHeapProbe()
{
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp),*save=adam_task->data_heap,
            *code=adam_task->code_heap;
  U8 *arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE),*big=CAlloc(65537);
  I64 flags,used,bits=0,i;
  CJob *job;
  CTask *child;
  U8 name[TASK_NAME_LEN];
  Bool single=SingleUser(TRUE);
  MemSet(big,'a',65536);
  for (i=0;i<6;i++) {
    if (i==4) BlkPoolAdd(bp,arena,32);
    used=hc->used_u8s;
    flags=GetRFlags;
    CLI
    try {
      if (i==3)
        adam_task->code_heap=hc;
      else
        adam_task->data_heap=hc;
      switch (i) {
        case 0: JobQue(&SpawnHeapValue,0,mp_cnt,0); break;
        case 1: JobQue(&SpawnHeapValue,0,0,0); break;
        case 2: Spawn(&SpawnHeapChild,0,"heap",0,Fs); break;
        case 3: Spawn(&SpawnHeapChild,0,"heap",-1,Fs); break;
        case 4: JobQue(&SpawnHeapValue,0,0,0,JOBT_CALL,big); break;
        case 5: Spawn(&SpawnHeapChild,0,big,0,Fs); break;
      }
      adam_task->data_heap=save;
      adam_task->code_heap=code;
    } catch {
      adam_task->data_heap=save;
      adam_task->code_heap=code;
      if (!i && Fs->except_ch=='MultCore' && !hc->used_u8s ||
          i && Fs->except_ch=='OutMem' && (i<4 && !hc->used_u8s ||
          i>=4 && hc->used_u8s==used+sizeof(CJob)+sizeof(CMemUsed)))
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
  job=JobQue(&SpawnHeapValue,42,0,0,JOBT_CALL,"after",11,22);
  if (job && job->aux1==11 && job->aux2==22 && !StrCmp(job->aux_str,"after") &&
      MHeapCtrl(job)==save && MHeapCtrl(job->aux_str)==save)
    bits|=64;
  if (job && JobResGet(job)==42) bits|=128;
  // Spawn copies the entire fixed field. The title stops at the first zero.
  MemSet(name,0x5A,TASK_NAME_LEN);
  StrCpy(name,"Short");
  child=Spawn(&SpawnHeapChild,0,name,-1,Fs);
  if (child) {
    if (!MemCmp(child->task_name,name,TASK_NAME_LEN)) bits|=256;
    if (!StrCmp(child->task_title,"Short") && !child->task_title[6] &&
        child->title_src==TTS_TASK_NAME) bits|=512;
    Kill(child);
  }
  MemSet(name,'Q',TASK_NAME_LEN);
  child=Spawn(&SpawnHeapChild,0,name,-1,Fs);
  if (child) {
    if (!MemCmp(child->task_name,name,TASK_NAME_LEN) &&
        !MemCmp(child->task_title,name,TASK_NAME_LEN) &&
        !child->task_title[TASK_NAME_LEN]) bits|=1024;
    Kill(child);
  }
  "Spawn heap %X DONE\n",bits;
}

SpawnHeapProbe;
