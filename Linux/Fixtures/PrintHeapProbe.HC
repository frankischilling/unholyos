U0 PrintHeapProbe()
{
  CHeapCtrl *save=Fs->data_heap;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  U8 *arena=MAllocAligned(32*MEM_PAG_SIZE,MEM_PAG_SIZE);
  U8 *s=CAlloc(601),*p;
  I64 bits=0,used;
  Bool single;
  MemSet(s,'Q',600);
  p=StrPrint(NULL,"%s",s);
  if (StrLen(p)==600 && MSize(p)==3*MEM_PAG_SIZE-sizeof(CMemBlk)-sizeof(CMemUsed) && !StrCmp(p,s)) bits|=1;
  Free(p);
  p=StrPrint(NULL,"%500s","a");
  if (StrLen(p)==500 && MSize(p)==600 && p[498]==' ' && p[499]=='a') bits|=2;
  Free(p);
  p=StrPrint(NULL,"%144s","z");
  if (MSize(p)==296 && p[143]=='z' && !p[144]) bits|=4;
  Free(p);
  p=StrPrint(NULL,"%143s","x");
  if (MSize(p)==144 && p[142]=='x' && !p[143]) bits|=8;
  Free(p);
  try {
    Fs->data_heap=hc;
    StrPrint(NULL,"");
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && !hc->used_u8s) bits|=128;
    Fs->catch_except=TRUE;
  }
  try {
    Fs->data_heap=hc;
    DefinePrint("PRINT_HEAP_FAILED","%d",42);
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && !HashFind("PRINT_HEAP_FAILED",Fs->hash_table,HTT_DEFINE_STR))
      bits|=256;
    Fs->catch_except=TRUE;
  }
  BlkPoolAdd(bp,arena,32);
  // Keep desktop jobs off the private heap during logged exceptions.
  single=SingleUser(TRUE);
  try {
    Fs->data_heap=hc;
    StrPrint(NULL,"%d");
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='StrPrint' && hc->used_u8s==144+sizeof(CMemUsed)) bits|=16;
    Fs->catch_except=TRUE;
  }
  used=hc->used_u8s;
  try {
    Fs->data_heap=hc;
    StrPrint(NULL,"%*s");
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='StrPrint' && hc->used_u8s==used+144+sizeof(CMemUsed)) bits|=32;
    Fs->catch_except=TRUE;
  }
  used=hc->used_u8s;
  try {
    Fs->data_heap=hc;
    StreamPrint("%d");
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='StrPrint' && hc->used_u8s==used+144+sizeof(CMemUsed)) bits|=512;
    Fs->catch_except=TRUE;
  }
  used=hc->used_u8s;
  try {
    Fs->data_heap=hc;
    StrPrint(NULL,"%65536s","a");
    Fs->data_heap=save;
  } catch {
    Fs->data_heap=save;
    if (Fs->except_ch=='OutMem' && hc->used_u8s==used+3048) bits|=64;
    Fs->catch_except=TRUE;
  }
  SingleUser(single);
  HeapCtrlDel(hc);
  Free(bp);
  Free(arena);
  Free(s);
  "Print heap %X DONE\n",bits;
}

PrintHeapProbe;
