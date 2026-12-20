// Check the data and assembly labels exported by Terry A. Davis's kernel.
I64 KernelLabelVal(U8 *name)
{
  CHash *e=HashSingleTableFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (e) return HashVal(e);
  return 0;
}

Bool KernelLabelPair(U8 *name,U8 *label)
{
  I64 val=KernelLabelVal(name);
  return val && val==KernelLabelVal(label);
}

U64 KernelFontHash(U64 *font)
{
  U64 hash=1;
  I64 i;
  for (i=0;i<256;i++) hash=hash*131+font[i];
  return hash;
}

Bool KernelLabelExcept()
{
  U0 (*test)(),(*take)();
  CExcept *old=Fs->last_except;
  I64 marker=0,stk=GetRSP;
  test=KernelLabelVal("_TEST_EXCEPT");
  take=KernelLabelVal("_TAKE_EXCEPT");
  if (!test || !take) return FALSE;
  try {
    (*test)();
    if (marker==1) marker=2;
    (*take)();
    marker=-1;
  } catch {
    marker=1;
  }
  if (stk!=GetRSP) return FALSE;
  return marker==2 && old==Fs->last_except;
}

U0 KernelLabelProbe()
{
  U0 (*kernel)();
  CHashTable *table=HashTableNew(1024),*saved=Fs->hash_table;
  U0 (*save)(CExcept *);
  CExcept snap;
  I64 bits=0,stk=GetRSP,i,*reg,*bitmap;
  U32 *mp;
  U64 *font,*cyr;
  U8 **pos,**neg,**long_pos,**long_neg;
  F64 **pows;

  // Inspect the image before the public headers bind the lower-case names.
  kernel=&LoadKernel;
  table->next=saved;
  Fs->hash_table=table;
  (*kernel)();
  if (KernelLabelPair("c32_eax","C32_EAX") &&
      KernelLabelPair("c32_ebx","C32_EBX") &&
      KernelLabelPair("c32_ecx","C32_ECX") &&
      KernelLabelPair("c32_edi","C32_EDI") &&
      KernelLabelPair("c32_edx","C32_EDX") &&
      KernelLabelPair("c32_eflags","C32_EFLAGS") &&
      KernelLabelPair("c32_esi","C32_ESI") &&
      KernelLabelPair("ext","SYS_EXTERN_TABLE") &&
      KernelLabelPair("mem_boot_base","MEM_BOOT_BASE") &&
      KernelLabelPair("mem_heap_base","MEM_HEAP_BASE") &&
      KernelLabelPair("mem_heap_limit","MEM_HEAP_LIMIT") &&
      KernelLabelPair("mem_mapped_space","MEM_MAPPED_SPACE") &&
      KernelLabelPair("mem_page_size","MEM_PAGE_SIZE") &&
      KernelLabelPair("mem_physical_space","MEM_PHYSICAL_SPACE") &&
      KernelLabelPair("mp_cnt_initial","SYS_MP_CNT_INITIAL") &&
      KernelLabelPair("mp_cnt_lock","SYS_MP_CNT_LOCK") &&
      KernelLabelPair("sys_boot_blk","SYS_BOOT_BLK") &&
      KernelLabelPair("sys_boot_patch_table_base","SYS_BOOT_PATCH_TABLE_BASE") &&
      KernelLabelPair("sys_boot_src","SYS_BOOT_SRC") &&
      KernelLabelPair("sys_cache_line_width","SYS_CACHE_LINE_WIDTH") &&
      KernelLabelPair("sys_compile_time","SYS_COMPILE_TIME") &&
      KernelLabelPair("sys_ctrl_alt_flags","SYS_CTRL_ALT_FLAGS") &&
      KernelLabelPair("sys_gdt","SYS_GDT") &&
      KernelLabelPair("sys_heap_dbg","SYS_HEAP_DBG_FLAG") &&
      KernelLabelPair("sys_heap_init_flag","SYS_HEAP_INIT_FLAG") &&
      KernelLabelPair("sys_heap_init_val","SYS_HEAP_INIT_VAL") &&
      KernelLabelPair("sys_mem_init_flag","SYS_MEM_INIT_FLAG") &&
      KernelLabelPair("sys_mem_init_val","SYS_MEM_INIT_VAL") &&
      KernelLabelPair("sys_pci_busses","SYS_PCI_BUSES") &&
      KernelLabelPair("sys_pci_services","SYS_PCI_SERVICES") &&
      KernelLabelPair("sys_staff_mode_flag","SYS_STAFF_MODE_FLAG") &&
      KernelLabelPair("sys_var_init_flag","SYS_VAR_INIT_FLAG") &&
      KernelLabelPair("sys_var_init_val","SYS_VAR_INIT_VAL")) bits|=1;
  if (KernelLabelVal("CORE0_16BIT_INIT") && KernelLabelVal("CORE0_32BIT_INIT") &&
      KernelLabelVal("SYS_GDT_PTR") && KernelLabelVal("SYS_ENTER_LONG_MODE") &&
      KernelLabelVal("SYS_INIT_16MEG_SYS_CODE_BP") &&
      KernelLabelVal("SYS_INIT_PAGE_TABLES") && KernelLabelVal("SET_FS_BASE") &&
      KernelLabelVal("SET_GS_BASE") && KernelLabelVal("TASK_CONTEXT_SAVE") &&
      KernelLabelVal("SYS_FIND_PCIBIOS_SERVICE_DIR") &&
      KernelLabelVal("SYS_FIND_PCI_SERVICES") && KernelLabelVal("C32_ADD") &&
      KernelLabelVal("C32_RSP") && KernelLabelVal("SYS_PCIBIOS_SERVICE_CALL"))
    bits|=2;
  bitmap=KernelLabelVal("INT_FAULT_ERR_CODE_BITMAP");
  mp=KernelLabelVal("INT_MP_CRASH_ADDR");
  if (mp && *mp==KernelLabelVal("IntMPCrash") && *mp==IntEntryGet(I_MP_CRASH) &&
      IntEntryGet(I_WAKE)==KernelLabelVal("INT_WAKE") &&
      bitmap && *bitmap==0x27D00 && !bitmap[1] && !bitmap[2] && !bitmap[3] &&
      KernelLabelVal("INT_FAULT") && KernelLabelVal("IRQKbd") &&
      KernelLabelVal("IRQMsHard") && KernelLabelVal("IRQ_TIMER") &&
      KernelLabelVal("IntDivZero") && KernelLabelVal("IntNop")) bits|=4;
  font=KernelLabelVal("sys_font_std");
  cyr=KernelLabelVal("sys_font_cyrillic");
  if (font && cyr && font!=cyr &&
      KernelFontHash(font)==0x246954DCCB6F167D &&
      KernelFontHash(cyr)==0x3ADFC608C9140D68) bits|=8;
  pows=KernelLabelVal("pow10_I64");
  if (pows && *pows && (*pows)[309]==1.0 &&
      (*pows)[311](U64)==0x4058FFFFFFFFFFFE) bits|=16;
  pos=KernelLabelVal("sys_pos_pows_lets");
  neg=KernelLabelVal("sys_neg_pows_lets");
  long_pos=KernelLabelVal("sys_pos_pows_lst");
  long_neg=KernelLabelVal("sys_neg_pows_lst");
  if (pos && neg && long_pos && long_neg && !StrCmp(*pos," KMGTPEZY") &&
      (*neg)[2]==0xE6 && !StrCmp(*neg+3,"npfazy") &&
      !StrCmp(*long_pos+5,"mega") && !StrCmp(*long_neg+6,"micro")) bits|=32;
  save=KernelLabelVal("_SAVE_EXCEPT_REGS");
  if (save) {
    MemSet(&snap,0xA5,sizeof(CExcept));
    (*save)(&snap);
    reg=&snap.rsi;
    for (i=0;i<8 && reg[i]!=0xA5A5A5A5A5A5A5A5;i++);
    if (i==8 && snap.rflags==0xA5A5A5A5A5A5A5A5 && stk==GetRSP) bits|=64;
  }
  if (KernelLabelExcept) bits|=128;
  Fs->hash_table=saved;
  table->next=NULL;
  HashTableDel(table);
  "Kernel labels %X DONE\n",bits;
}

KernelLabelProbe;
