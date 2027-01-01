// Exercise the raw task entries in Terry A. Davis's Kernel/KTask.HC.
U0 TaskHeapProbe()
{
  I64 (*init)(CTask *task,I64 stk_size),i,mask=0,flags;
  CTaskStk *(*stack)(I64 stk_size,CTask *task),*stk;
  CTask *t=CAlloc(sizeof(CTask),adam_task->code_heap);
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc;
  CDrv dv;
  U8 *arena=MAllocAligned(64*MEM_PAG_SIZE,MEM_PAG_SIZE),*p,*q;
  Bool caught,good;
  init=&TaskInit;
  stack=&TaskStkNew;
  for (i=0;i<8;i++) {
    MemSet(t,0,sizeof(CTask));
    MemSet(bp,0,sizeof(CBlkPool));
    t->task_signature=Fs->task_signature;
    t->gs=Gs;
    t->code_heap=t->data_heap=hc=HeapCtrlInit(,t,bp);
    t->fpu_mmx=Fs->fpu_mmx;
    t->hash_table=Fs->hash_table;
    t->stk=Fs->stk;
    t->cur_dir=Fs->cur_dir;
    dv.drv_let=*blkdev.home_dir;
    t->cur_dv=&dv;
    // Fail the FPU image, table header, buckets, stack and home path in order.
    if (i==1 || i==4) {
      BlkPoolAdd(bp,arena,17);
      p=MAlloc(sizeof(CFPU)+23,hc);
      if (i==4) {
        q=MAlloc(sizeof(CHashTable),hc);
        Free(q);
        BlkPoolAdd(bp,arena+17*MEM_PAG_SIZE,30);
      }
      Free(p);
      hc->malloc_free_lst=NULL;
    }
    if (i==2) BlkPoolAdd(bp,arena,17);
    if (i==3) BlkPoolAdd(bp,arena,34);
    if (i==5 || i==7) BlkPoolAdd(bp,arena,64);
    caught=FALSE;
    good=TRUE;
    flags=GetRFlags;
    CLI
    try {
      if (i<6)
        good=(*init)(t,0x1800)==t;
      else {
        stk=(*stack)(0x1800,t);
        good=stk && stk->stk_size>=0x1800 && MHeapCtrl(stk)==hc;
      }
    } catch {
      caught=Fs->except_ch=='OutMem';
      Fs->catch_except=TRUE;
    }
    SetRFlags(flags);
    good=good && caught==(i<5 || i==6) && !Bt(&hc->locked_flags,HClf_LOCKED) &&
         !Bt(&bp->locked_flags,BPlf_LOCKED);
    if (i<6) {
      good=good && t->addr==t && t->next_task==t;
      if (!i) good=good && t->fpu_mmx==Fs->fpu_mmx && !hc->used_u8s;
      else good=good && t->fpu_mmx && t->fpu_mmx!=Fs->fpu_mmx && !(t->fpu_mmx&15);
      if (i==1) good=good && hc->used_u8s==sizeof(CFPU)+24+sizeof(CMemUsed);
      if (i==2) good=good && hc->used_u8s==sizeof(CFPU)+24+sizeof(CHashTable)+2*sizeof(CMemUsed);
      if (i<3) good=good && t->hash_table==Fs->hash_table;
      else good=good && t->hash_table && t->hash_table->mask==TASK_HASH_TABLE_SIZE-1 &&
                  MHeapCtrl(t->hash_table)==hc && MHeapCtrl(t->hash_table->body)==hc;
      if (i<4) good=good && t->stk==Fs->stk && !t->rsp;
      else good=good && t->stk && MHeapCtrl(t->stk)==hc &&
                 t->rsp==(&t->stk->stk_base)(U8 *)+t->stk->stk_size &&
                 t->cur_dv==blkdev.let_to_drv[*blkdev.home_dir-'A'];
      if (i<5) good=good && t->cur_dir==Fs->cur_dir;
      else good=good && MHeapCtrl(t->cur_dir)==hc && !StrCmp(t->cur_dir,blkdev.home_dir+2);
    }
    if (good) mask|=1<<i;
    HeapCtrlDel(hc);
  }
  Free(arena);
  Free(bp);
  Free(t);
  "Task heap %X DONE\n",mask;
}

TaskHeapProbe;
