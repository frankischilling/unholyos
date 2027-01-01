_extern SYS_HEAP_DBG_FLAG U8 abi_heap_dbg;
_extern SYS_STAFF_MODE_FLAG U8 abi_staff_mode;
_extern MEM_HEAP_BASE U8 *abi_heap_base;
_extern MEM_HEAP_LIMIT U8 *abi_heap_limit;
_extern MEM_PHYSICAL_SPACE U8 *abi_physical_space;
_extern MEM_MAPPED_SPACE U8 *abi_mapped_space;
_extern MEM_PAGE_SIZE U64 abi_page_size;
_extern SYS_FOCUS_TASK CTask *abi_focus;
_extern SYS_CTRL_ALT_FLAGS U64 abi_ctrl_alt[1];
_extern SYS_GDT U64 abi_gdt[16];
_extern SYS_PCI_BUSES U16 abi_pci_buses;
_extern SYS_CACHE_LINE_WIDTH U64 abi_cache_line_width;
_extern SYS_MP_CNT I64 abi_cpu_count;
_extern SYS_MP_CNT_INITIAL I64 abi_cpu_count_initial;
_extern SYS_MP_CNT_LOCK U64 abi_cpu_count_lock;

class CKernelFieldRegs
{
  U64 rax,rbx,rcx,rdx;
};
_extern _CPUID U0 ABICpuId(U32 leaf,CKernelFieldRegs *regs);
_extern _SET_MSR U0 ABISetMsr(I64 reg,I64 value);
_extern _XCHG_I64 I64 ABIExchange64(I64 *dst,I64 value);
_extern _XCHG_U32 U32 ABIExchange32(U32 *dst,U32 value);
_extern _XCHG_U16 U16 ABIExchange16(U16 *dst,U16 value);
_extern _XCHG_U8 U8 ABIExchange8(U8 *dst,U8 value);
_extern _LXCHG_I64 I64 ABILockExchange64(I64 *dst,I64 value);
_extern _LXCHG_U32 U32 ABILockExchange32(U32 *dst,U32 value);
_extern _LXCHG_U16 U16 ABILockExchange16(U16 *dst,U16 value);
_extern _LXCHG_U8 U8 ABILockExchange8(U8 *dst,U8 value);

I64 KernelFieldProbe()
{
  I64 checks=0,flags;
  U64 ctrl_alt;
  CKernelFieldRegs regs;
  CTask *task=Fs;
  I64 q=0x0123456789ABCDEF;
  U32 d=0x12345678;
  U16 w=0x1234;
  U8 b=0x12;

  if (abi_heap_dbg==_CFG_HEAP_DBG && sizeof(CMemUsed)==16+32*abi_heap_dbg &&
      !abi_staff_mode)
    checks|=1;
  if (0<abi_heap_base<abi_heap_limit<abi_physical_space &&
        abi_mapped_space(U64)-abi_physical_space(U64)==0x100000000 &&
        abi_page_size==0x200000)
    checks|=2;
  if (abi_focus && TaskValidate(abi_focus) && 0<abi_pci_buses<=256 &&
        !abi_gdt[0] && !abi_gdt[1] && (abi_gdt[8]&0x0020000000000000) &&
        0<abi_cpu_count<=abi_cpu_count_initial && (abi_cpu_count_lock&1))
    checks|=4;
  flags=GetRFlags;
  CLI
  ctrl_alt=abi_ctrl_alt[0];
  abi_ctrl_alt[0]=ctrl_alt|0x8000000000000000;
  if (abi_ctrl_alt[0]==(ctrl_alt|0x8000000000000000))
    checks|=8;
  abi_ctrl_alt[0]=ctrl_alt;
  SetRFlags(flags);
  ABICpuId(1,&regs);
  if (regs.rax && !(regs.rax>>32) && !(regs.rbx>>32) &&
        !(regs.rcx>>32) && !(regs.rdx>>32) &&
        abi_cache_line_width==((regs.rbx>>8)&255)*8)
    checks|=16;
  if (ABIExchange64(&q,-64)==0x0123456789ABCDEF && q==-64 &&
        ABIExchange32(&d,0xFEDCBA98)==0x12345678 && d==0xFEDCBA98 &&
        ABIExchange16(&w,0xFEDC)==0x1234 && w==0xFEDC &&
        ABIExchange8(&b,0xFE)==0x12 && b==0xFE)
    checks|=32;
  if (ABILockExchange64(&q,64)==-64 && q==64 &&
        ABILockExchange32(&d,0x87654321)==0xFEDCBA98 && d==0x87654321 &&
        ABILockExchange16(&w,0x4321)==0xFEDC && w==0x4321 &&
        ABILockExchange8(&b,0x21)==0xFE && b==0x21)
    checks|=64;
  ABISetMsr(0xC0000100,task);
  if (Fs==task && HashFind("_SYS_HLT",Fs->hash_table,HTT_EXPORT_SYS_SYM))
    checks|=128;
  "Kernel field ABI %02X DONE\n",checks;
  return checks;
}

KernelFieldProbe;
