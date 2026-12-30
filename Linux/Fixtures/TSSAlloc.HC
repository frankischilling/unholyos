// Allocation order in Terry A. Davis's Kernel/MultiProc.HC.
// A worker keeps Adam's allocation heap available while its own heap is limited.
#assert sizeof(CTSS)>=MEM_HEAP_HASH_SIZE && MEM_INTERRUPT_STK>=MEM_HEAP_HASH_SIZE
I64 tssa_tss,tssa_cpu,tssa_error,tssa_frames;

Bool TSSCaller(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && off>0 && !StrCmp(h->str,name);
}

Bool TSSAllocCase(U8 *arena,I64 header_pags,I64 stack_pags,
	I64 header_bytes,I64 stack_bytes,I64 completed,Bool cpu)
{
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp),*data=Fs->data_heap;
  CTSS *(*make)(I64),*t=NULL;
  CCPU c,*(*init)(I64,CCPU *,CTask *);
  U0 (*del)(CTask *);
  CMemBlk *m,*head=&hc->next_mem_blk;
  CExcept *top=Fs->last_except;
  CTask *child=Fs->next_child_task,*last_child=Fs->last_child_task;
  U8 *gdt=&sys_gdt,save[32],**stacks;
  U8 noreg *sp,*after;
  I64 *ends,i,blocks=0,pags=0,n=MP_PROCESSORS_NUM-1,
	tr=offset(CGDT.tr)+n*16,ring3=offset(CGDT.tr_ring3)+n*16;
  I64 noreg flags=GetRFlags;
  Bool noreg caught=FALSE;
  Bool good;
  U8 *sites[5];
  make=&TSSNew;
  init=&CPUStructInit;
  del=&TaskDel;
  MemSet(&c,0,sizeof(CCPU));
  MemCpy(save,gdt+tr,16);
  MemCpy(save+16,gdt+ring3,16);
  if (completed) {
    pags=header_pags+(completed-1)*stack_pags;
    BlkPoolAdd(bp,arena,pags);
  }
  sp=GetRSP;
  CLI
  try {
    Fs->data_heap=hc;
    if (cpu)
      (*init)(n,&c,Fs);
    else
      (*make)(n);
    Fs->data_heap=data;
  } catch {
    Fs->data_heap=data;
    caught=Fs->except_ch=='OutMem';
    MemCpy(sites,Fs->except_callers,sizeof(sites));
    if (!caught) tssa_error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  after=GetRSP;
  good=caught && Fs->last_except==top && after==sp &&
    !(GetRFlags&0x200) && !MemCmp(save,gdt+tr,16) &&
    !MemCmp(save+16,gdt+ring3,16);
  MemCpy(gdt+tr,save,16);
  MemCpy(gdt+ring3,save+16,16);
  SetRFlags(flags);
  i=1;
  if (!completed) i++; // CAlloc is only on the first failure path.
  if (caught && TSSCaller(sites[0],"MAlloc") &&
      (completed || TSSCaller(sites[1],"CAlloc")) &&
      TSSCaller(sites[i],"TSSNew") &&
      (!cpu || TSSCaller(sites[i+1],"CPUStructInit")) &&
      TSSCaller(sites[i+1+cpu],"TSSAllocCase"))
    Bts(&tssa_frames,2*completed+cpu);
  for (m=hc->next_mem_blk;m!=head && blocks<5;m=m->next) blocks++;
  good=good && m==head && blocks==completed &&
    !Bt(&hc->locked_flags,HClf_LOCKED) &&
    !Bt(&bp->locked_flags,BPlf_LOCKED) &&
    hc->alloced_u8s==pags*MEM_PAG_SIZE && bp->used_u8s==hc->alloced_u8s;
  if (completed && blocks==completed) {
    // These requests all use MAlloc's big-allocation path.
    t=hc->next_mem_blk(U8 *)+sizeof(CMemBlk)+offset(CMemUsed.start);
    good=good && MHeapCtrl(t)==hc && MSize2(t)==header_bytes &&
      hc->used_u8s==header_bytes+(completed-1)*stack_bytes &&
      t->io_map_offset==offset(CTSS.io_map) && !t->tr && !t->tr_ring3;
    for (i=0;i<0x10000/8;i++)
      if (t->io_map[i]!=0xFF) good=FALSE;
    stacks=&t->st0;
    ends=&t->rsp0;
    for (i=0;i<3;i++) {
      if (i<completed-1) {
        if (!stacks[i] || MHeapCtrl(stacks[i])!=hc ||
	    MSize2(stacks[i])!=stack_bytes ||
	    ends[i]!=stacks[i]+MSize(stacks[i])) good=FALSE;
      } else if (stacks[i] || ends[i]) good=FALSE;
    }
  } else if (!completed && hc->used_u8s)
    good=FALSE;
  if (cpu) {
    good=good && c.addr==&c && c.num==n && !c.seth_task && !c.tss &&
      c.next_dying==&c.next_dying && c.last_dying==c.next_dying &&
      TaskValidate(c.idle_task) && c.idle_task->parent_task==Fs &&
      Bt(&c.idle_task->task_flags,TASKf_IDLE) &&
      !StrCmp(c.idle_task->task_name,"Idle Task") &&
      Fs->next_child_task==child && Fs->last_child_task==last_child;
    // Spawn's zero flags keep this idle task off both task queues.
    if (TaskValidate(c.idle_task)) (*del)(c.idle_task);
  }
  HeapCtrlDel(hc);
  good=good && !bp->used_u8s && Fs->data_heap==data;
  Free(bp);
  return good;
}

U0 TSSAllocWorker(U8 *)
{
  CHeapCtrl *data=Fs->data_heap,*hc;
  CBlkPool *bp;
  U8 *arena,*p,*q;
  I64 i,header_pags,stack_pags,header_bytes,stack_bytes,
	arena_pags=32+4*MEM_INTERRUPT_STK/MEM_PAG_SIZE;
  try {
    // Measure the allocator's actual page rounding, including hash2 overhead.
    arena=MAllocAligned(arena_pags*MEM_PAG_SIZE,MEM_PAG_SIZE);
    bp=CAlloc(sizeof(CBlkPool));
    hc=HeapCtrlInit(,Fs,bp);
    BlkPoolAdd(bp,arena,arena_pags);
    p=CAlloc(sizeof(CTSS),hc);
    header_pags=hc->last_mem_blk->pags;
    header_bytes=MSize2(p);
    q=MAlloc(MEM_INTERRUPT_STK,hc);
    stack_pags=hc->last_mem_blk->pags;
    stack_bytes=MSize2(q);
    if (hc->next_mem_blk==hc->last_mem_blk ||
	MHeapCtrl(p)!=hc || MHeapCtrl(q)!=hc ||
	header_pags+3*stack_pags>arena_pags)
      throw('TSSHeap',TRUE);
    HeapCtrlDel(hc);
    Free(bp);
    for (i=0;i<4;i++) {
      if (TSSAllocCase(arena,header_pags,stack_pags,header_bytes,stack_bytes,i,FALSE))
	tssa_tss|=1<<i;
      if (TSSAllocCase(arena,header_pags,stack_pags,header_bytes,stack_bytes,i,TRUE))
	tssa_cpu|=1<<i;
    }
    Free(arena);
  } catch {
    Fs->data_heap=data;
    tssa_error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
}

U0 TSSAlloc()
{
  CTask *task;
  tssa_tss=tssa_cpu=tssa_error=tssa_frames=0;
  if (mp_cnt>=MP_PROCESSORS_NUM || !Bt(&sys_run_level,RLf_16MEG_ADAM_HEAP_CTRL))
    tssa_error='TSSSetup';
  else {
    task=Spawn(&TSSAllocWorker,NULL,"TSS allocation",-1,Fs);
    if (task) DeathWait(&task);
    else tssa_error='TSSSpawn';
  }
  "TSS allocation %X %X %X %X DONE\n",tssa_tss,tssa_cpu,tssa_frames,tssa_error;
}

TSSAlloc;
