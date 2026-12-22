// Count releases on a separate heap from the failing allocations.
U0 SourceHeapProbe()
{
  CHeapCtrl *save=Fs->data_heap;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool)),*old_bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp),*old=HeapCtrlInit(,Fs,old_bp);
  U8 *arena=MAllocAligned(64*MEM_PAG_SIZE,MEM_PAG_SIZE),*big=CAlloc(65537);
  CCmpCtrl *cc=CAlloc(sizeof(CCmpCtrl));
  CLexFile *file=CAlloc(sizeof(CLexFile));
  CHashSrcSym *h=CAlloc(sizeof(CHashSrcSym));
  I64 bits=0,used;
  BlkPoolAdd(old_bp,arena,32);
  MemSet(big,'h',65536);
  cc->lex_include_stk=file;
  cc->opts=1<<OPTf_KEEP_PRIVATE;
  cc->cur_help_idx=big;
  file->full_name="T:/Demo/Test.HC";
  file->line_num=17;
  h->idx=StrNew("Before",old);
  used=old->used_u8s;
  h->src_link=StrNew("FL:Old.HC,1",old);
  try {
    Fs->data_heap=hc;
    HashSrcFileSet(cc,h);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && !hc->used_u8s) bits|=1;
    if (old->used_u8s==used && !h->type && !StrCmp(h->idx,"Before")) bits|=2;
    Fs->catch_except=TRUE;
  }
  // The original leaves the address of the freed string in the record.
  h->src_link=NULL;
  BlkPoolAdd(bp,arena+32*MEM_PAG_SIZE,32);
  try {
    Fs->data_heap=hc;
    HashSrcFileSet(cc,h,-99);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && !old->used_u8s) bits|=4;
    if (h->type==HTF_PRIVATE && h->src_link && MHeapCtrl(h->src_link)==hc &&
        !StrCmp(h->src_link,"FL:T:/Demo/Test.HC,1")) bits|=8;
    Fs->catch_except=TRUE;
  }
  h->idx=NULL;
  cc->opts=0;
  cc->cur_help_idx="Source/Retry";
  HashSrcFileSet(cc,h,3);
  if (!hc->used_u8s && h->type==HTF_PRIVATE && !StrCmp(h->src_link,"FL:T:/Demo/Test.HC,20") &&
      h->idx!=cc->cur_help_idx && !StrCmp(h->idx,cc->cur_help_idx)) bits|=16;
  cc->cur_help_idx="";
  HashSrcFileSet(cc,h);
  if (!h->idx && !StrCmp(h->src_link,"FL:T:/Demo/Test.HC,17")) bits|=32;
  Free(h->src_link);
  Free(h);
  Free(file);
  Free(cc);
  Free(big);
  HeapCtrlDel(old);
  HeapCtrlDel(hc);
  Free(old_bp);
  Free(bp);
  Free(arena);
  "Source heap %X DONE\n",bits;
}

SourceHeapProbe;
