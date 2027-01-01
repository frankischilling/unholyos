// Exercise Terry A. Davis's Adam/AMem.HC with two private heap records.
Bool AHOutput(I64 ch,I64 sc)
{
  if (ch=='\n' || ch=='~') return 0x2D;
  return FALSE;
}

I64 AdamHeapProbe()
{
  I64 flags=GetRFlags,mask=0,before,r;
  CKeyDevEntry *hook;
  CTask *task=CAlloc(sizeof(CTask));
  CHeapCtrl *a=CAlloc(sizeof(CHeapCtrl)),*b=CAlloc(sizeof(CHeapCtrl));
  U8 *buf=CAlloc(2048),*p;
  CMemBlk *m=buf,*n=buf+1024;
  CMemUnused *u=buf+32,*v=buf+96,*w=buf+1056;

#if _CFG_HEAP_DBG
  a->next_um=a->last_um=(&a->next_um)(U8 *)-offset(CMemUsed.next);
  b->next_um=b->last_um=(&b->next_um)(U8 *)-offset(CMemUsed.next);
#endif
  task->code_heap=task->data_heap=a;
  a->alloced_u8s=1600;
  a->used_u8s=1000;
  b->alloced_u8s=3200;
  b->used_u8s=1500;
  if (!TaskMemAlloced(task) && !TaskMemUsed(task) &&
      TaskMemAlloced(task,TRUE)==1600 && TaskMemUsed(task,TRUE)==1000)
    mask|=1;
  task->addr=task;
  task->task_signature=Fs->task_signature;
  if (TaskMemAlloced(task)==1600 && TaskMemUsed(task)==1000) mask|=2;
  task->data_heap=b;
  if (TaskMemAlloced(task)==4800 && TaskMemUsed(task)==2500) mask|=4;

  a->next_mem_blk=m;
  b->next_mem_blk=n;
  m->next=&a->next_mem_blk;
  n->next=&b->next_mem_blk;
  m->pags=2;
  n->pags=1;
  if (IsInHeapCtrl(buf,a) && IsInHeapCtrl(buf+1023,a) &&
      !IsInHeapCtrl(buf+1024,a) && !IsInHeapCtrl(buf-1,a)) mask|=8;
  if (IsInHeap(buf,task) && IsInHeap(buf+1535,task,FALSE) &&
      !IsInHeap(buf+1536,task) && !IsInHeap(buf,INVALID_PTR)) mask|=16;

  u->size=40;
  v->size=40;
  w->size=40;
  u->next=v;
  a->heap_hash[5]=u;
  b->heap_hash[5]=w;
  if (HeapCtrlWalk(a) && HeapWalk(task)) mask|=32;
  v->next=w;
  if (!HeapCtrlWalk(a) && !HeapWalk(task) && !a->locked_flags) mask|=64;
  v->next=NULL;
  b->malloc_free_lst=u;
  if (!HeapWalk(task) && !b->locked_flags) mask|=128;
  b->malloc_free_lst=NULL;
  a->locked_flags=5;
  if (IsInHeapCtrl(u,a,FALSE) && !IsInHeapCtrl(w,a,FALSE) &&
      IsInHeap(u,task,FALSE) && a->locked_flags==5) mask|=256;
  a->locked_flags=4;
  PUSHFD
  CLI
  if (HeapWalk(task) && !(GetRFlags&0x200) && a->locked_flags==4) mask|=512;
  POPFD
  a->locked_flags=0;
  if (!HeapRep(NULL) && !HeapRep(Fs) && !HeapRep(INVALID_PTR)) mask|=1024;
  a->malloc_free_lst=buf+160;
  b->malloc_free_lst=buf+1120;
  a->malloc_free_lst->size=0x123;
  b->malloc_free_lst->size=0x456;
  r=HeapRep(task);
  if (r==&keydev.put_key_head) mask|=0x10000;
  hook=KeyDevAdd(&AHOutput,NULL,0x20000000);
  if (HeapRep(task)==0x2D) mask|=0x20000;
  PutChars('~~');
  r=GetRAX;
  if (r==0x2D) mask|=0x40000;
  PutKey('~');
  r=GetRAX;
  if (r==0x2D) mask|=0x80000;
  KeyDevRem(hook);
  '\n';
  SetRAX(37);
  PutChars(0);
  r=GetRAX;
  if (r==37) mask|=0x100000;
  SetRAX(39);
  PutKey(0,0);
  r=GetRAX;
  if (r==39) mask|=0x200000;
  Bts(&Fs->display_flags,DISPLAYf_SILENT);
  PutChars('~');
  r=GetRAX;
  Btr(&Fs->display_flags,DISPLAYf_SILENT);
  if (r==&Fs->display_flags) mask|=0x400000;
  if (offset(CTask.next_sibling_task)==0xA0 &&
      offset(CTask.next_child_task)==0xB0 &&
      offset(CTask.task_title)==0x1C8) mask|=0x800000;
  if (!a->locked_flags && !b->locked_flags && HeapWalk(task)) mask|=2048;
  if (!HeapWalk(INVALID_PTR) && !((GetRFlags^flags)&0x200)) mask|=4096;
  Free(buf);
  Free(a);
  Free(b);
  Free(task);

  before=TaskMemUsed;
  p=MAlloc(144);
  if (TaskMemUsed==before+MSize2(p) && IsInHeap(p)) mask|=8192;
  Free(p);
  if (TaskMemUsed==before && HeapWalk) mask|=16384;
  if (TaskMemAlloced>=TaskMemUsed && !((GetRFlags^flags)&0x200)) mask|=32768;
  return mask;
}
