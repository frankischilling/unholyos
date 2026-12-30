CTask *heap_frame_owner;
I64 heap_frame_n,heap_frame_pc[16][6],heap_frame_args[16][4];
U8 *heap_frame_base[16];

// MAlloc receives the byte count before rounding. Its caller retains
// the original size or source pointer and any explicit task or alignment.
U0 HeapFrameLog(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs!=heap_frame_owner || heap_frame_n>=16) return;
  j=heap_frame_n++;
  heap_frame_base[j]=p;
  if (j==1 || j==2) MemSet(p,0x5A,MSize(p));
  for (i=0;i<6;i++) heap_frame_pc[j][i]=Caller(i);
  bp=*bp;
  if (ChkPtr(bp) && ChkPtr(*bp)) {
    heap_frame_args[j][0]=bp[2];
    heap_frame_args[j][1]=bp[3];
    bp=*bp;
    heap_frame_args[j][2]=bp[2];
    if (j) heap_frame_args[j][3]=bp[3];
  }
}

Bool HeapFrameSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(heap_frame_pc[j][i],&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

Bool HeapFrameRow(I64 j,U8 *p,I64 size,CTask *task,U8 *name,I64 arg,U8 *outer=NULL)
{
  if (j>=heap_frame_n || !p || heap_frame_base[j]!=p ||
      !HeapFrameSite(j,0,"HeapFrameLog") || !HeapFrameSite(j,1,"MAlloc") ||
      heap_frame_args[j][0]!=size || heap_frame_args[j][1]!=task ||
      !HeapFrameSite(j,2,name) || heap_frame_args[j][2]!=arg)
    return FALSE;
  if (j==5 || j==6) {
    if (heap_frame_args[j][3]!=64) return FALSE;
  } else if (j && heap_frame_args[j][3]!=task)
    return FALSE;
  if (outer)
    return HeapFrameSite(j,3,outer) && HeapFrameSite(j,4,"HeapFrames");
  return HeapFrameSite(j,3,"HeapFrames");
}

// The hook fills the whole chunk before CAlloc clears the requested bytes.
Bool HeapFrameCleared(U8 *p,I64 len)
{
  I64 i,fill=0x5A;
  if (Bt(&sys_heap_init_flag,0)) fill=sys_heap_init_val;
  if (!p || MSize(p)<=len) return FALSE;
  for (i=0;i<len;i++) if (p[i]) return FALSE;
  for (;i<MSize(p);i++) if (p[i]!=fill) return FALSE;
  return TRUE;
}

U0 HeapFrames()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp=GetRSP;
  U8 *src=StrNew("Some bytes"),*p[11],*a,*b;
  I64 bits=0,i;
  heap_frame_owner=Fs;
  heap_frame_n=0;
  MemSet(p,0,sizeof(p));
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&HeapFrameLog;
    ext[EXT_HEAPLOG_FREE]=NULL;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    p[0]=AMAlloc(47);
    p[1]=CAlloc(55,Fs);
    p[2]=ACAlloc(63);
    p[3]=MAllocIdent(src,Fs);
    p[4]=AMAllocIdent(src);
    p[5]=MAllocAligned(71,64,Fs,3);
    p[6]=CAllocAligned(79,64,Fs->data_heap,5);
    p[7]=StrNew(src,Fs);
    p[8]=AStrNew(src);
    p[9]=StrNew(NULL);
    p[10]=AStrNew(NULL);
    if (!MAllocIdent(NULL) && !AMAllocIdent(NULL)) bits|=1;
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  heap_frame_owner=NULL;
  if (heap_frame_n==11 && sp==GetRSP) bits|=2;
  if (HeapFrameRow(0,p[0],47,adam_task,"AMAlloc",47)) bits|=4;
  if (HeapFrameRow(1,p[1],55,Fs,"CAlloc",55)) bits|=8;
  if (HeapFrameRow(2,p[2],63,adam_task,"CAlloc",63,"ACAlloc")) bits|=16;
  if (HeapFrameRow(3,p[3],MSize(src),Fs,"MAllocIdent",src)) bits|=32;
  if (HeapFrameRow(4,p[4],MSize(src),adam_task,"MAllocIdent",src,"AMAllocIdent")) bits|=64;
  if (p[5] && p[6]) {
    a=p[5]+p[5](I64 *)[-1];
    b=p[6]+p[6](I64 *)[-1];
    if (HeapFrameRow(5,a,71+63+8+3,Fs,"MAllocAligned",71)) bits|=128;
    if (HeapFrameRow(6,b,79+63+8+5,Fs->data_heap,"CAllocAligned",79)) bits|=256;
  }
  if (HeapFrameRow(7,p[7],11,Fs,"StrNew",src)) bits|=512;
  if (HeapFrameRow(8,p[8],11,adam_task,"StrNew",src,"AStrNew")) bits|=1024;
  if (HeapFrameRow(9,p[9],1,NULL,"StrNew",NULL) && !*p[9]) bits|=2048;
  if (HeapFrameRow(10,p[10],1,adam_task,"StrNew",NULL,"AStrNew") && !*p[10]) bits|=4096;
  if (HeapFrameCleared(p[1],55)) bits|=0x2000;
  if (HeapFrameCleared(p[2],63)) bits|=0x4000;
  for (i=0;i<11;i++) Free(p[i]);
  Free(src);
  "Heap frames %X DONE\n",bits;
}
HeapFrames;
