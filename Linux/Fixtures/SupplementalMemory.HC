// Run Terry A. Davis's Sup1CodeScraps/Mem programs in their own directory.
// The reference DVD gets identical files on the B: RAM drive.
U0 CheckMemorySource(U8 *path,I64 size,U64 checksum)
{
  I64 i,n;
  U64 hash=14695981039346656037;
  U8 *data=FileRead(path,&n);
  if (!data || n!=size) throw('MemFile');
  for (i=0;i<n;i++) hash=(hash^data[i])*1099511628211;
  Free(data);
  if (hash!=checksum) throw('MemFile');
}

U8 *mem_saved_dir=DirCur,*mem_saved_irq=IntEntryGet(I_PAGE_FAULT);
if (FileFind("B:/Mem/Mem2Meg.HC.Z"))
  Cd("B:/Mem");
else
  Cd("::/Home/Supplemental/Sup1CodeScraps/Mem");
CheckMemorySource("Mem2Meg.HC.Z",4521,0x07B32C3CE296F33E);
CheckMemorySource("UncachedAlloc.HC.Z",1006,0x097BBC9F84A929BA);
CheckMemorySource("UncachedAlias.HC.Z",607,0xFBE83DF0054A081E);
CheckMemorySource("PageTableEntries.HC.Z",714,0x60F00DD362FB6215);
ExeFile2("UncachedAlloc.HC.Z");
ExeFile2("UncachedAlias.HC.Z");;

I64 CheckMemoryPages()
{
  I64 bits=0,pages=2,*pte,*pte2;
  U8 *p=Mem2MegWriteThruAlloc(&pages),*q,*obj;
  CBlkPool *bp;
  CHeapCtrl *hc;
  if (!p) return 0;
  pte=MemPageTable(p);
  pte2=MemPageTable(p+0x200000);
  if (pages==2 && mem_page_size==0x200000 && !(p(U64)&0x1FFFFF) &&
      pte2==pte+1 && (*pte&0x18)==8 && (*pte2&0x18)==8) bits|=1;
  Mem2MegFree(p,pages);
  if (!(*pte&0x18) && !(*pte2&0x18)) bits|=2;
  pages=1;
  bp=Mem2MegUncachedAlloc(&pages);
  if (!bp) return bits;
  if (pages==1 && bp==p+0x200000 && (*pte2&0x18)==0x10) bits|=4;
  hc=HeapCtrlBPInit(bp,pages<<(21-MEM_PAG_BITS));
  obj=MAlloc(55,hc);
  if (MHeapCtrl(obj)==hc && hc->bp==bp && bp->alloced_u8s==0x200000 &&
      hc->alloced_u8s==bp->used_u8s && MSize(obj)==56) bits|=8;
  Free(obj);
  if (!hc->used_u8s && !Bt(&bp->locked_flags,BPlf_LOCKED)) bits|=16;
  Mem2MegFree(bp,pages);
  q=Mem2MegAlloc(&pages);
  if (q==bp && !(*pte2&0x18)) bits|=32;
  Mem2MegFree(q,pages);
  q=MAlloc(sizeof(I64),Fs->code_heap);
  *q(I64 *)=42;
  if (*(dev.uncached_alias+q)(I64 *)==42) bits|=64;
  *(dev.uncached_alias+q)(I64 *)=123;
  if (*q(I64 *)==123) bits|=128;
  Free(q);
  return bits;
}

I64 mem_pages_result=CheckMemoryPages;
VGAFlush;
ExeFile2("PageTableEntries.HC.Z");;

// A static early boot screen can leave the demo's page untouched.
// Repeat its entry point with a pending full VGA write.
*pte_addr|=1;
InvlPg(addr);
VGAFlush;
PageTableDemo;
I64 mem_fault_result=0;
if (err_code==2) mem_fault_result|=1;
if (addr==text.vga_alias && addr<=reported_fault_addr<text.vga_alias+640*480/8)
  mem_fault_result|=2;
if (pte_addr==MemPageTable(text.vga_alias) && *pte_addr&1) mem_fault_result|=4;
if (IntEntryGet(I_PAGE_FAULT)==mem_saved_irq) mem_fault_result|=8;
*pte_addr|=1;
InvlPg(addr);
Cd(mem_saved_dir);
Free(mem_saved_dir);
"Supplemental memory %X %X DONE\n",mem_pages_result,mem_fault_result;
