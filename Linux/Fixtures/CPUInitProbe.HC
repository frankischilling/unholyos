// Use an unused descriptor pair for Terry A. Davis's MultiProc.HC helpers.
Bool TSSFirstStack(I64 n)
{
  CTSS *(*make)(I64),*t;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp),*data=Fs->data_heap;
  U8 *arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE);
  I64 noreg flags=GetRFlags;
  Bool noreg caught=FALSE;
  Bool good=FALSE;
  make=&TSSNew;
  // Room for CTSS but no interrupt stack.
  BlkPoolAdd(bp,arena,32);
  CLI
  try {
    Fs->data_heap=hc;
    (*make)(n);
    Fs->data_heap=data;
  } catch {
    Fs->data_heap=data;
    caught=Fs->except_ch=='OutMem';
    Fs->catch_except=TRUE;
  }
  SetRFlags(flags);
  if (caught && hc->used_u8s>=sizeof(CTSS) && hc->next_mem_blk==hc->last_mem_blk) {
    t=hc->next_mem_blk(U8 *)+sizeof(CMemBlk)+offset(CMemUsed.start);
    good=t->io_map_offset==104 && t->io_map[8191]==0xFF &&
      !t->st0 && !t->rsp0 && !t->tr && !t->tr_ring3;
  }
  HeapCtrlDel(hc);
  Free(bp);
  Free(arena);
  return good;
}

U0 CPUInitProbe()
{
  CCPU c,*(*init)(I64,CCPU *,CTask *),*old=cpu_structs,*res;
  CTSS *t;
  U0 (*del)(CTask *);
  U8 *stk=GetRSP,save[32],*p=&sys_gdt;
  I64 i,n=MP_PROCESSORS_NUM-1,tr=0x80+n*16,bits=0,count=mp_cnt;
  if (count>n) return;
  init=&CPUStructInit;
  del=&TaskDel;
  MemCpy(save,p+tr,16);
  MemCpy(save+16,p+tr+0x800,16);
  if (TSSFirstStack(n) && !MemCmp(save,p+tr,16) &&
      !MemCmp(save+16,p+tr+0x800,16)) bits|=128;
  MemSet(&c,0xA5,sizeof(CCPU));
  res=(*init)(n,&c,Fs);
  if (!res) {
    MemCpy(p+tr,save,16);
    MemCpy(p+tr+0x800,save+16,16);
    return;
  }
  if (res==&c && c.addr==&c && c.num==n && c.seth_task==Fs)
    bits|=1;
  if (!c.cpu_flags && !c.startup_rip && !c.total_jiffies && !c.start_stk[15] &&
      c.next_dying==&c.next_dying && c.last_dying==c.next_dying) bits|=2;
  if (c.idle_task && c.idle_task->parent_task==Fs &&
      Bt(&c.idle_task->task_flags,TASKf_IDLE) &&
      !StrCmp(c.idle_task->task_name,"Idle Task")) bits|=4;
  t=c.tss;
  if (t && t->tr==tr && t->tr_ring3==tr+0x800 && t->io_map_offset==104) {
    for (i=0;i<8192 && t->io_map[i]==0xFF;i++);
    if (i==8192) bits|=8;
    if (t->rsp0==t->st0(U8 *)+MSize(t->st0) &&
        t->rsp1==t->st1(U8 *)+MSize(t->st1) &&
        t->rsp2==t->st2(U8 *)+MSize(t->st2)) bits|=16;
    if (p[tr+5]==0x89 && p[tr+0x805]==0xE9 &&
        p[tr+2](U16)==(t&0xFFFF) && p[tr+0x802](U16)==(t&0xFFFF)) bits|=32;
  }
  MemCpy(p+tr,save,16);
  MemCpy(p+tr+0x800,save+16,16);
  if (t) {
    Free(t->st0);
    Free(t->st1);
    Free(t->st2);
    Free(t);
  }
  if (c.idle_task) (*del)(c.idle_task);
  if (GetRSP==stk && mp_cnt==count && cpu_structs==old) bits|=64;
  "CPU init %X DONE\n",bits;
}

CPUInitProbe;
