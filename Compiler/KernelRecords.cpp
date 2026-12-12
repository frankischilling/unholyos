#include "../Kernel/Compress.hpp"
#include "../Kernel/BlkDev/DskAddDev.hpp"
#include "../Kernel/KStart16.hpp"
#include "../Kernel/KernelB.hpp"
#include "../Adam/DolDoc/DolDoc.hpp"
#include "../Adam/DolDoc/DocWidgetWiz.hpp"
#include "../Adam/Opt/Utils/Find.hpp"
#include "CompilerA.hpp"
#include "CompilerB.hpp"
#include "RuntimeHeaders.hpp"

static constexpr auto type_mask = HTT_INTERNAL_TYPE | HTT_CLASS;

bool CmpMemberFormat(CMemberLst &member, const char *format, CHeapCtrl *heap)
{
  auto *meta = reinterpret_cast<CMemberLstMeta *>(CAlloc(sizeof(CMemberLstMeta), heap));
  if (!meta)
    return false;
  member.meta = meta;
  meta->str = StrNew("format", heap);
  meta->flags = MLMF_IS_STR;
  meta->user_data = reinterpret_cast<uintptr_t>(StrNew(format, heap));
  return meta->str && meta->user_data;
}

CHashClass *FindType(const char *name, CHashTable *table)
{
  return reinterpret_cast<CHashClass *>(HashFind(name, table, type_mask));
}

bool CmpKernelGlobal(CHashTable *table, const char *name, CHashClass *cls,
                     void *addr, size_t count, CHashFun *fun_ptr,
                     const char *import_name, bool is_public)
{
  auto *heap = CurrentTask()->data_heap;
  auto *var =
      reinterpret_cast<CHashGlblVar *>(CAlloc(sizeof(CHashGlblVar), heap));
  if (!var)
    return false;
  var->sym.hash.type = HTT_GLBL_VAR | (is_public ? HTF_PUBLIC : 0);
  var->sym.hash.str = StrNew(name, heap);
  var->sym.import_name = StrNew(import_name ? import_name : name, heap);
  if (!var->sym.hash.str || !var->sym.import_name) {
    HashDel(&var->sym.hash);
    return false;
  }
  var->size = cls->size;
  var->flags = GVF_IMPORT | GVF_ALIAS;
  var->var_class = cls;
  var->dim.cnt = 1;
  var->dim.total_cnt = count ? count : 1;
  if (count) {
    auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim),heap));
    if (!axis) {
      HashDel(&var->sym.hash);
      return false;
    }
    axis->cnt = count;
    axis->total_cnt = 1;
    var->dim.next = axis;
    var->size = cls->size * count;
  }
  var->data_addr = reinterpret_cast<uint8_t *>(addr);
  if (fun_ptr) {
    var->flags |= GVF_FUN;
    var->fun_ptr = fun_ptr;
  }
  HashAdd(&var->sym.hash, table);
  return true;
}

static bool CmpRuntimeData(CHashTable *table)
{
  auto *heap = CurrentTask()->data_heap;
  auto *cls = PrsClassNew();
  if (!cls)
    return false;
  cls->sym.hash.type |= HTF_PUBLIC;
  cls->sym.hash.str = StrNew("CCntsGlbls", heap);
  cls->size = offsetof(CCntsGlbls, time_stamp_calibrated) + 1;
  if (!cls->sym.hash.str) {
    HashDel(&cls->sym.hash);
    return false;
  }
  HashAdd(&cls->sym.hash, table);

  auto *i64 = FindType("I64", table);
  auto *boolean = FindType("Bool", table);
  constexpr const char *members[]{
      "jiffies",
      "timer",
      "time_stamp_freq",
      "time_stamp_kHz_freq",
      "time_stamp_freq_initial",
      "HPET_freq",
      "HPET_kHz_freq",
      "HPET_initial",
      "time_stamp_calibrated",
  };
  static_assert(offsetof(CCntsGlbls, time_stamp_freq) == 16 &&
                offsetof(CCntsGlbls, time_stamp_calibrated) == 64);
  for (unsigned i = 0; i < sizeof(members) / sizeof(*members); ++i) {
    auto *name = StrNew(members[i], heap);
    if (!name || !MemberAdd(*cls, name, *(i == 8 ? boolean : i64), 8 * i)) {
      Free(name);
      return false;
    }
  }

  auto *u8_ptr = FindType("U8", table) + 1;
  auto *u32=FindType("U32",table);
  static constexpr struct { const char *name,*symbol; } u32_globals[]{
      {"c32_eax","C32_EAX"}, {"c32_ebx","C32_EBX"}, {"c32_ecx","C32_ECX"},
      {"c32_edi","C32_EDI"}, {"c32_edx","C32_EDX"}, {"c32_eflags","C32_EFLAGS"},
      {"c32_esi","C32_ESI"}, {"sys_PCIBIOS_service_dir","SYS_PCIBIOS_SERVICE_DIR"},
      {"sys_pci_services","SYS_PCI_SERVICES"},
      {"mem_boot_base","MEM_BOOT_BASE"},
      {"sys_boot_blk","SYS_BOOT_BLK"},
      {"sys_boot_patch_table_base","SYS_BOOT_PATCH_TABLE_BASE"},
      {"sys_boot_src","SYS_BOOT_SRC"},
      {"sys_run_level","SYS_RUN_LEVEL"}};
  for (const auto &entry:u32_globals) {
    auto *addr=reinterpret_cast<void *>(CmpSysExport(entry.symbol));
    if (!addr || !CmpKernelGlobal(table,entry.name,u32,addr,0,nullptr,entry.symbol))
      return false;
  }
  CPrsDeclarator decl;
  decl.fun_ptr=PrsFunPtrNew(*i64,2,0);
  auto *ext_addr=reinterpret_cast<void *>(CmpSysExport("SYS_EXTERN_TABLE"));
  if (!ext_addr || !decl.fun_ptr || !PrsDotDotDot(table,*FunPtrBase(decl.fun_ptr)) ||
      !CmpKernelGlobal(table,"ext",FindType("U0",table)+2,ext_addr,0,
                       decl.fun_ptr,"SYS_EXTERN_TABLE"))
    return false;
  decl.TakeFun();
  auto *ctrl_alt=reinterpret_cast<void *>(CmpSysExport("SYS_CTRL_ALT_FLAGS"));
  return CmpKernelGlobal(table,"sys_pci_busses",FindType("U16",table),
                         reinterpret_cast<void *>(CmpSysExport("SYS_PCI_BUSES")),
                         0,nullptr,"SYS_PCI_BUSES") &&
         CmpKernelGlobal(table,"sys_cache_line_width",i64,
                         reinterpret_cast<void *>(CmpSysExport("SYS_CACHE_LINE_WIDTH")),
                         0,nullptr,"SYS_CACHE_LINE_WIDTH") &&
         CmpKernelGlobal(table,"sys_staff_mode_flag",FindType("U8",table),
                         reinterpret_cast<void *>(CmpSysExport("SYS_STAFF_MODE_FLAG")),
                         0,nullptr,"SYS_STAFF_MODE_FLAG") &&
         CmpKernelGlobal(table, "cnts", cls, &cnts) &&
         ctrl_alt && CmpKernelGlobal(table,"sys_ctrl_alt_flags",i64,ctrl_alt,1,
                                     nullptr,"SYS_CTRL_ALT_FLAGS") &&
         CmpKernelGlobal(table, "rev_bits_table", u8_ptr,
                         reinterpret_cast<void *>(CmpSysExport("rev_bits_table"))) &&
         CmpKernelGlobal(table, "set_bits_table", u8_ptr,
                         reinterpret_cast<void *>(CmpSysExport("set_bits_table")));
}

CHashClass *CmpKernelClass(CHashTable *table, const char *name, size_t size,
                          bool is_public)
{
  auto *cls = PrsClassNew();
  if (!cls)
    return nullptr;
  if (is_public)
    cls->sym.hash.type |= HTF_PUBLIC;
  cls->sym.hash.str = StrNew(name, CurrentTask()->data_heap);
  if (!cls->sym.hash.str) {
    HashDel(&cls->sym.hash);
    return nullptr;
  }
  cls->size = size;
  HashAdd(&cls->sym.hash, table);
  return cls;
}

static_assert(offsetof(CHashExport,val)==64 &&
              offsetof(CHashImport,module_base)==64 &&
              offsetof(CHashImport,module_header_entry)==72);

static bool CmpMemberData(CHashTable *table)
{
  auto *regs=CmpKernelClass(table,"CRAXRBCRCXRDX",sizeof(CRAXRBCRCXRDX));
  auto *hash = CmpKernelClass(table, "CHash", sizeof(CHash));
  auto *generic = CmpKernelClass(table, "CHashGeneric", sizeof(CHashGeneric));
  auto *dbg_info = CmpKernelClass(table, "CDbgInfo", sizeof(CDbgInfo));
  auto *sym = CmpKernelClass(table, "CHashSrcSym", sizeof(CHashSrcSym));
  auto *export_sym = CmpKernelClass(table, "CHashExport", sizeof(CHashExport));
  auto *import_sym = CmpKernelClass(table, "CHashImport", sizeof(CHashImport));
  auto *define = CmpKernelClass(table, "CHashDefineStr", sizeof(CHashDefineStr));
  auto *ht = CmpKernelClass(table, "CHashTable", sizeof(CHashTable));
  auto *dim = CmpKernelClass(table, "CArrayDim", sizeof(CArrayDim));
  auto *meta = CmpKernelClass(table, "CMemberLstMeta", sizeof(CMemberLstMeta));
  auto *member = CmpKernelClass(table, "CMemberLst", sizeof(CMemberLst));
  auto *cls = CmpKernelClass(table, "CHashClass", sizeof(CHashClass));
  auto *fun = CmpKernelClass(table, "CHashFun", sizeof(CHashFun));
  auto *glbl=CmpKernelClass(table,"CHashGlblVar",sizeof(CHashGlblVar));
  auto *heap_ref=CmpKernelClass(table,"CAOTHeapGlblRef",sizeof(CAOTHeapGlblRef),false);
  auto *heap_glbl=CmpKernelClass(table,"CAOTHeapGlbl",sizeof(CAOTHeapGlbl),false);
  auto *e820 = CmpKernelClass(table, "CMemE820", sizeof(CMemE820));
  auto *pci = CmpKernelClass(table, "CPCIDev", sizeof(CPCIDev));
  auto *range = CmpKernelClass(table, "CMemRange", sizeof(CMemRange));
  auto *dev = CmpKernelClass(table, "CDevGlbls", sizeof(CDevGlbls));
  if (!regs || !hash || !generic || !dbg_info || !sym || !export_sym ||
      !import_sym || !define || !ht || !dim ||
      !meta || !member || !cls || !fun || !glbl || !heap_ref || !heap_glbl ||
      !e820 || !pci || !range || !dev)
    return false;
  generic->base_class = hash;
  sym->base_class = hash;
  export_sym->base_class = sym;
  import_sym->base_class = sym;
  define->base_class = sym;
  cls->base_class = sym;
  fun->base_class = cls;
  glbl->base_class=sym;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *u8 = FindType("U8", table);
  auto *u32 = FindType("U32", table);
  auto *u16 = FindType("U16", table);
  auto *i8 = FindType("I8", table);
  auto *ptr = u8 + 1;
  const struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset, count = 0;
  } members[]{
      {"rax", regs, i64, offsetof(CRAXRBCRCXRDX,rax)},
      {"rbx", regs, i64, offsetof(CRAXRBCRCXRDX,rbx)},
      {"rcx", regs, i64, offsetof(CRAXRBCRCXRDX,rcx)},
      {"rdx", regs, i64, offsetof(CRAXRBCRCXRDX,rdx)},
      {"base", e820, ptr, offsetof(CMemE820, base)},
      {"len", e820, i64, offsetof(CMemE820, len)},
      {"type", e820, u8, offsetof(CMemE820, type)},
      {"pad", e820, u8, offsetof(CMemE820, pad), 3},
      {"next", pci, pci + 1, offsetof(CPCIDev, next)},
      {"last", pci, pci + 1, offsetof(CPCIDev, last)},
      {"vendor", pci, u16, offsetof(CPCIDev, vendor)},
      {"dev_id", pci, u16, offsetof(CPCIDev, dev_id)},
      {"bus", pci, u8, offsetof(CPCIDev, bus)},
      {"dev", pci, u8, offsetof(CPCIDev, dev)},
      {"fun", pci, u8, offsetof(CPCIDev, fun)},
      {"pad", pci, u8, offsetof(CPCIDev, pad)},
      {"sub_code", pci, u8, offsetof(CPCIDev, sub_code)},
      {"base_code", pci, u8, offsetof(CPCIDev, base_code)},
      {"pad", pci, u8, offsetof(CPCIDev, reserved), 6},
      {"vendor_str", pci, ptr, offsetof(CPCIDev, vendor_str)},
      {"dev_id_str", pci, ptr, offsetof(CPCIDev, dev_id_str)},
      {"next", range, range + 1, offsetof(CMemRange, next)},
      {"last", range, range + 1, offsetof(CMemRange, last)},
      {"type", range, u32, offsetof(CMemRange, type)},
      {"flags", range, u32, offsetof(CMemRange, flags)},
      {"base", range, ptr, offsetof(CMemRange, base)},
      {"size", range, i64, offsetof(CMemRange, size)},
      {"idt", dev, i64 + 1, offsetof(CDevGlbls, idt)},
      {"mem64_ptr", dev, ptr, offsetof(CDevGlbls, mem64_ptr)},
      {"uncached_alias", dev, ptr, offsetof(CDevGlbls, uncached_alias)},
      {"mp_apic_ids", dev, u8, offsetof(CDevGlbls, mp_apic_ids), MP_PROCESSORS_NUM},
      {"mem32_head", dev, range, offsetof(CDevGlbls, mem32_head)},
      {"pci_head", dev, pci, offsetof(CDevGlbls, pci_head)},
      {"next", hash, hash + 1, offsetof(CHash, next)},
      {"str", hash, ptr, offsetof(CHash, str)},
      {"type", hash, u32, offsetof(CHash, type)},
      {"use_cnt", hash, u32, offsetof(CHash, use_cnt)},
      {"user_data0", generic, i64, offsetof(CHashGeneric, user_data0)},
      {"user_data1", generic, i64, offsetof(CHashGeneric, user_data1)},
      {"user_data2", generic, i64, offsetof(CHashGeneric, user_data2)},
      {"src_link", sym, ptr, offsetof(CHashSrcSym, src_link)},
      {"idx", sym, ptr, offsetof(CHashSrcSym, idx)},
      {"dbg_info", sym, dbg_info + 1, offsetof(CHashSrcSym, dbg_info)},
      {"import_name", sym, ptr, offsetof(CHashSrcSym, import_name)},
      {"ie_lst", sym, ptr, offsetof(CHashSrcSym, ie_lst)},
      {"val", export_sym, i64, offsetof(CHashExport, val)},
      {"module_base", import_sym, ptr, offsetof(CHashImport, module_base)},
      {"module_header_entry", import_sym, ptr, offsetof(CHashImport, module_header_entry)},
      {"min_line", dbg_info, u32, offsetof(CDbgInfo, min_line)},
      {"max_line", dbg_info, u32, offsetof(CDbgInfo, max_line)},
      {"body", dbg_info, u32, offsetof(CDbgInfo, body), 1},
      {"data", define, ptr, offsetof(CHashDefineStr, data)},
      {"sub_idx", define, u8 + 2, offsetof(CHashDefineStr, sub_idx)},
      {"cnt", define, i64, offsetof(CHashDefineStr, cnt)},
      {"next", ht, ht + 1, offsetof(CHashTable, next)},
      {"mask", ht, i64, offsetof(CHashTable, mask)},
      {"locked_flags", ht, i64, offsetof(CHashTable, locked_flags)},
      {"body", ht, hash + 2, offsetof(CHashTable, body)},
      {"next", dim, dim + 1, offsetof(CArrayDim, next)},
      {"cnt", dim, i64, offsetof(CArrayDim, cnt)},
      {"total_cnt", dim, i64, offsetof(CArrayDim, total_cnt)},
      {"next", meta, meta + 1, offsetof(CMemberLstMeta, next)},
      {"str", meta, ptr, offsetof(CMemberLstMeta, str)},
      {"flags", meta, i64, offsetof(CMemberLstMeta, flags)},
      {"user_data", meta, i64, offsetof(CMemberLstMeta, user_data)},
      {"next", member, member + 1, offsetof(CMemberLst, next)},
      {"left", member, member + 1, offsetof(CMemberLst, left)},
      {"right", member, member + 1, offsetof(CMemberLst, right)},
      {"left_class_base", member, member + 1, offsetof(CMemberLst, left_class_base)},
      {"right_class_base", member, member + 1, offsetof(CMemberLst, right_class_base)},
      {"str", member, ptr, offsetof(CMemberLst, str)},
      {"member_class", member, cls + 1, offsetof(CMemberLst, member_class)},
      {"member_class_base", member, cls + 1, offsetof(CMemberLst, member_class_base)},
      {"meta", member, meta + 1, offsetof(CMemberLst, meta)},
      {"use_cnt", member, u32, offsetof(CMemberLst, use_cnt)},
      {"flags", member, u16, offsetof(CMemberLst, flags)},
      {"reg", member, i8, offsetof(CMemberLst, reg)},
      {"pad", member, i8, offsetof(CMemberLst, pad)},
      {"offset", member, i64, offsetof(CMemberLst, offset)},
      {"size", member, i64, offsetof(CMemberLst, size)},
      {"dim", member, dim, offsetof(CMemberLst, dim)},
      {"static_data", member, ptr, offsetof(CMemberLst, static_data)},
      {"static_data_rip", member, i64, offsetof(CMemberLst, static_data_rip)},
      {"dft_val", member, i64, offsetof(CMemberLst, dft_val)},
      {"fun_ptr", member, fun + 1, offsetof(CMemberLst, fun_ptr)},
      {"size", cls, i64, offsetof(CHashClass, size)},
      {"neg_offset", cls, i64, offsetof(CHashClass, neg_offset)},
      {"member_cnt", cls, u32, offsetof(CHashClass, member_cnt)},
      {"ptr_stars_cnt", cls, u8, offsetof(CHashClass, ptr_stars_cnt)},
      {"raw_type", cls, u8, offsetof(CHashClass, raw_type)},
      {"flags", cls, u16, offsetof(CHashClass, flags)},
      {"member_lst_and_root", cls, member + 1, offsetof(CHashClass, member_lst_and_root)},
      {"member_class_base_root", cls, member + 1, offsetof(CHashClass, member_class_base_root)},
      {"last_in_member_lst", cls, member + 1, offsetof(CHashClass, last_in_member_lst)},
      {"base_class", cls, cls + 1, offsetof(CHashClass, base_class)},
      {"fwd_class", cls, cls + 1, offsetof(CHashClass, fwd_class)},
      {"return_class", fun, cls + 1, offsetof(CHashFun, return_class)},
      {"arg_cnt", fun, u32, offsetof(CHashFun, arg_cnt)},
      {"pad", fun, u32, offsetof(CHashFun, pad)},
      {"used_reg_mask", fun, u32, offsetof(CHashFun, used_reg_mask)},
      {"clobbered_reg_mask", fun, u32, offsetof(CHashFun, clobbered_reg_mask)},
      {"exe_addr", fun, ptr, offsetof(CHashFun, exe_addr)},
      {"ext_lst", fun, ptr, offsetof(CHashFun, ext_lst)},
      {"size",glbl,i64,offsetof(CHashGlblVar,size)},
      {"flags",glbl,i64,offsetof(CHashGlblVar,flags)},
      {"var_class",glbl,cls+1,offsetof(CHashGlblVar,var_class)},
      {"fun_ptr",glbl,fun+1,offsetof(CHashGlblVar,fun_ptr)},
      {"dim",glbl,dim,offsetof(CHashGlblVar,dim)},
      {"data_addr",glbl,ptr,offsetof(CHashGlblVar,data_addr)},
      {"data_addr_rip",glbl,i64,offsetof(CHashGlblVar,data_addr_rip)},
      {"heap_glbl",glbl,heap_glbl+1,offsetof(CHashGlblVar,heap_glbl)},
      {"next",heap_ref,heap_ref+1,offsetof(CAOTHeapGlblRef,next)},
      {"rip",heap_ref,i64,offsetof(CAOTHeapGlblRef,rip)},
      {"next",heap_glbl,heap_glbl+1,offsetof(CAOTHeapGlbl,next)},
      {"str",heap_glbl,ptr,offsetof(CAOTHeapGlbl,str)},
      {"size",heap_glbl,i64,offsetof(CAOTHeapGlbl,size)},
      {"references",heap_glbl,heap_ref+1,offsetof(CAOTHeapGlbl,references)},
  };
  for (const auto &field : members) {
    auto *name = StrNew(field.name, heap);
    auto *m = name ? MemberAdd(*field.record, name, *field.type, field.offset) : nullptr;
    if (!m) {
      Free(name);
      return false;
    }
    if (field.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = field.count;
      axis->total_cnt = 1;
      m->dim.next = axis;
      m->dim.total_cnt = field.count;
      m->size = field.count * field.type->size;
    }
  }
  const struct { const char *name, *symbol; CHashClass *type; } globals[]{
      {"mem_heap_base", "MEM_HEAP_BASE", ptr},
      {"mem_heap_limit", "MEM_HEAP_LIMIT", ptr},
      {"mem_mapped_space", "MEM_MAPPED_SPACE", ptr},
      {"mem_physical_space", "MEM_PHYSICAL_SPACE", ptr},
      {"mem_page_size", "MEM_PAGE_SIZE", FindType("U64", table)},
      {"sys_heap_dbg", "SYS_HEAP_DBG_FLAG", u8},
      {"sys_heap_init_flag", "SYS_HEAP_INIT_FLAG", u8},
      {"sys_heap_init_val", "SYS_HEAP_INIT_VAL", u8},
      {"sys_mem_init_flag", "SYS_MEM_INIT_FLAG", u8},
      {"sys_mem_init_val", "SYS_MEM_INIT_VAL", u8},
      {"sys_var_init_flag", "SYS_VAR_INIT_FLAG", u8},
      {"sys_var_init_val", "SYS_VAR_INIT_VAL", u8},
      {"dev", "dev", dev}};
  for (const auto &g : globals) {
    auto *addr = reinterpret_cast<void *>(CmpSysExport(g.symbol));
    if (!addr || !CmpKernelGlobal(table, g.name, g.type, addr, 0, nullptr, g.symbol))
      return false;
  }
  return true;
}

static bool CmpJobData(CHashTable *table, CHashClass *task)
{
  auto *job = CmpKernelClass(table, "CJob", sizeof(CJob));
  auto *ctrl = CmpKernelClass(table, "CJobCtrl", sizeof(CJobCtrl));
  if (!job || !ctrl)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *u8 = FindType("U8", table);
  const struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
  } members[]{
      {"next", job, job + 1, offsetof(CJob, next)},
      {"last", job, job + 1, offsetof(CJob, last)},
      {"ctrl", job, ctrl + 1, offsetof(CJob, ctrl)},
      {"job_code", job, i64, offsetof(CJob, job_code)},
      {"flags", job, i64, offsetof(CJob, flags)},
      {"msg_code", job, i64, offsetof(CJob, msg_code)},
      {"fun_arg", job, u8 + 1, offsetof(CJob, fun_arg)},
      {"aux_str", job, u8 + 1, offsetof(CJob, aux_str)},
      {"aux1", job, i64, offsetof(CJob, aux1)},
      {"aux2", job, i64, offsetof(CJob, aux2)},
      {"res", job, i64, offsetof(CJob, res)},
      {"spawned_task", job, task + 1, offsetof(CJob, spawned_task)},
      {"master_task", job, task + 1, offsetof(CJob, master_task)},
      {"next_waiting", ctrl, job + 1, offsetof(CJobCtrl, next_waiting)},
      {"last_waiting", ctrl, job + 1, offsetof(CJobCtrl, last_waiting)},
      {"next_done", ctrl, job + 1, offsetof(CJobCtrl, next_done)},
      {"last_done", ctrl, job + 1, offsetof(CJobCtrl, last_done)},
      {"flags", ctrl, i64, offsetof(CJobCtrl, flags)},
      {"srv_ctrl", task, ctrl, offsetof(CTask, srv_ctrl)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    if (!name || !MemberAdd(*member.record, name, *member.type, member.offset)) {
      Free(name);
      return false;
    }
  }
  return CmpKernelGlobal(table, "sys_macro_head", job,
                         reinterpret_cast<void *>(CmpSysExport("sys_macro_head"))) &&
         CmpKernelGlobal(table, "sys_macro_task", task + 1,
                         reinterpret_cast<void *>(CmpSysExport("sys_macro_task"))) &&
         CmpKernelGlobal(table, "captured_macro_name", u8,
                         reinterpret_cast<void *>(CmpSysExport("captured_macro_name")),
                         STR_LEN) &&
         CmpKernelGlobal(table, "sys_macro_repeat_n", i64,
                         reinterpret_cast<void *>(CmpSysExport("sys_macro_repeat_n")));
}

static bool CmpCallbackArgs(CHashFun &signature, unsigned argc,
                             const char *const *names, CHashClass *const *types,
                             bool zero_default = false)
{
  auto *heap = CurrentTask()->data_heap;
  for (unsigned i = 0; i < argc; i++) {
    auto *name = StrNew(names[i], heap);
    auto *arg = name ? MemberAdd(signature.cls, name, *types[i], 16 + 8 * i)
                     : nullptr;
    if (!arg) {
      Free(name);
      return false;
    }
    if (zero_default)
      arg->flags |= MLF_DFT_AVAILABLE;
    ++signature.arg_cnt;
  }
  return true;
}

bool CmpKernelCallback(CHashTable *table, CHashClass &record,
                       const char *member, size_t offset,
                       CHashClass &result, unsigned argc,
                       const char *const *names,
                       CHashClass *const *types,bool variadic,unsigned stars)
{
  auto *heap = CurrentTask()->data_heap;
  CPrsDeclarator decl;
  decl.name = StrNew(member, heap);
  decl.fun_ptr = PrsFunPtrNew(result, stars, variadic ? 0 : FF_RET1);
  if (!decl.name || !decl.fun_ptr)
    return false;
  auto &signature=*FunPtrBase(decl.fun_ptr);
  if (!CmpCallbackArgs(signature,argc,names,types) ||
      (variadic && !PrsDotDotDot(table,signature)))
    return false;
  auto *storage = FindType("U0", table) + stars;
  auto *entry = MemberAdd(record, decl.name, *storage, offset);
  if (!entry)
    return false;
  decl.Bind(*entry);
  return true;
}

static bool CmpKernelFunctionPointer(CHashTable *table,const char *name,
                                     CHashClass &result,const char *arg=nullptr,
                                     CHashClass *type=nullptr)
{
  auto *addr = reinterpret_cast<void *>(CmpSysExport(name));
  CPrsDeclarator decl;
  decl.fun_ptr = PrsFunPtrNew(result, 1, FF_RET1);
  if (!addr || !decl.fun_ptr ||
      (arg && !CmpCallbackArgs(*FunPtrBase(decl.fun_ptr),1,&arg,&type,true)) ||
      !CmpKernelGlobal(table, name, FindType("U0", table) + 1, addr, 0,
                       decl.fun_ptr))
    return false;
  decl.TakeFun();
  return true;
}

struct CKernelMember
{
  const char *name;
  CHashClass *type;
  size_t offset,count=0;
  const char *format=nullptr;
};

template <size_t N>
static bool CmpKernelMembers(CHashClass &cls,const CKernelMember (&fields)[N])
{
  auto *heap=CurrentTask()->data_heap;
  for (const auto &field : fields) {
    auto *name=StrNew(field.name,heap);
    auto *m=name?MemberAdd(cls,name,*field.type,field.offset):nullptr;
    if (!m) {
      Free(name);
      return false;
    }
    if (field.count) {
      auto *axis=reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim),heap));
      if (!axis)
        return false;
      axis->cnt=field.count;
      axis->total_cnt=1;
      m->dim.next=axis;
      m->dim.total_cnt=field.count;
      m->size=field.count*field.type->size;
    }
    if (field.format && !CmpMemberFormat(*m,field.format,heap))
      return false;
  }
  return true;
}

static bool CmpDocWidgetWizData(CHashTable *table)
{
  constexpr char tag[]="$DA-P,A=\"Tag Text      :%s\"$\n";
  constexpr char file[]="$DA-P,A=\"File          :%s\"$\n";
  constexpr char html[]="$DA-P,A=\"Html Link     :%s\"$\n";
  constexpr char popup[]="$CB,\"PopUp\"$\n", quote[]="$CB,\"Quote\"$\n";
  constexpr char hide[]="$CB,\"Hide\"$\n";
  constexpr char anchor[]="$DA-P,A=\"Anchor Label  :%s\"$\n";
  constexpr char line_num[]="$DA-TRM,A=\"Line Num      :%04d\"$\n";
  const struct {
    const char *name,*file,*book,*aux,*num,*popup,*hide;
  } forms[]{
    {"CEdFileLink",file,nullptr,nullptr,nullptr,popup,nullptr},
    {"CEdFileAnchorLink",file,nullptr,anchor,nullptr,popup,nullptr},
    {"CEdFileFindLink",file,nullptr,"$DA-P,A=\"Str        :%s\"$\n",
     "$DA-TRM,A=\"Occurrence Num:%04d\"$\n",popup,nullptr},
    {"CEdFileLineLink",file,nullptr,nullptr,line_num,popup,nullptr},
    {"CEdManPageLink",nullptr,nullptr,"$DA-P,A=\"Label         :%s\"$\n",
     nullptr,popup,nullptr},
    {"CEdAddrLink",nullptr,nullptr,"$DA-P,A=\"Addr Exp   :%s\"$\n",
     "$DA-TRM,A=\"Bin Size      :%04d\"$\n",popup,nullptr},
    {"CEdPlaceAnchor",nullptr,nullptr,anchor,nullptr,nullptr,hide},
    {"CEdBibleLink",nullptr,"$LS,D=\"ST_BIBLE_BOOKS\"$\n",
     "$DA-P,A=\"Chapter Verse :%s\"$\n",nullptr,popup,nullptr},
    {"CEdDefLink",nullptr,nullptr,"$DA-P,A=\"Word          :%s\"$\n",
     "$DA-TRM,A=\"Def Num       :%4d\"$\n",popup,nullptr},
  };
  auto *u8=FindType("U8",table),*i64=FindType("I64",table),*boolean=FindType("Bool",table);
  for (const auto &form : forms) {
    auto *cls=CmpKernelClass(table,form.name,sizeof(CEdFileLink));
    if (!cls)
      return false;
    const CKernelMember fields[]{
      {"tag",u8,offsetof(CEdFileLink,tag),512,tag},
      {"file",u8,offsetof(CEdFileLink,file),512,form.file},
      {"book",i64,offsetof(CEdFileLink,book),0,form.book},
      {"aux",u8,offsetof(CEdFileLink,aux),512,form.aux},
      {"num",i64,offsetof(CEdFileLink,num),0,form.num},
      {"html_link",u8,offsetof(CEdFileLink,html_link),512,html},
      {"pop_up",boolean,offsetof(CEdFileLink,pop_up),0,form.popup},
      {"quote",boolean,offsetof(CEdFileLink,quote),0,quote},
      {"hide",boolean,offsetof(CEdFileLink,hide),0,form.hide},
    };
    if (!CmpKernelMembers(*cls,fields))
      return false;
  }
  auto *text=CmpKernelClass(table,"CEdText",sizeof(CEdText));
  auto *song=CmpKernelClass(table,"CEdSong",sizeof(CEdSong));
  auto *html_code=CmpKernelClass(table,"CEdHtmlCode",sizeof(CEdHtmlCode));
  auto *tree=CmpKernelClass(table,"CEdTree",sizeof(CEdTree));
  auto *page=CmpKernelClass(table,"CEdPageSetting1",sizeof(CEdPageSetting1));
  auto *page_win=CmpKernelClass(table,"CEdPageSetting2",sizeof(CEdPageSetting1));
  auto *cursor=CmpKernelClass(table,"CEdCursorMovement",sizeof(CEdCursorMovement));
  auto *macro=CmpKernelClass(table,"CEdMacroMenu",sizeof(CEdMacroMenu));
  auto *button=CmpKernelClass(table,"CEdBttn",sizeof(CEdBttn));
  auto *check=CmpKernelClass(table,"CEdCheckBox",sizeof(CEdCheckBox));
  auto *list=CmpKernelClass(table,"CEdLst",sizeof(CEdLst));
  auto *hex=CmpKernelClass(table,"CEdHexEd",sizeof(CEdHexEd));
  auto *number=CmpKernelClass(table,"CEdDataNum",sizeof(CEdDataNum));
  auto *string=CmpKernelClass(table,"CEdDataStr",sizeof(CEdDataNum));
  auto *bin=CmpKernelClass(table,"CEdBin",sizeof(CEdBin));
  auto *macro_sprite=CmpKernelClass(table,"CEdMacroSprite",sizeof(CEdMacroSprite));
  auto *menu_sprite=CmpKernelClass(table,"CEdMenuSprite",sizeof(CEdMacroSprite));
  if (!text || !song || !html_code || !tree || !page || !page_win || !cursor ||
      !macro || !button || !check || !list || !hex || !number || !string ||
      !bin || !macro_sprite || !menu_sprite)
    return false;
  const CKernelMember text_fields[]{
    {"tag",u8,offsetof(CEdText,tag),512,tag},
    {"left_x",boolean,offsetof(CEdText,left_x),0,"$CB,\"Left X\"$\n"},
    {"center_x",boolean,offsetof(CEdText,center_x),0,"$CB,\"Center X\"$\n"},
    {"right_x",boolean,offsetof(CEdText,right_x),0,"$CB,\"Right X\"$\n"},
    {"margin_rel",boolean,offsetof(CEdText,margin_rel),0,"$CB,\"Margin Rel X\"$\n"},
    {"blink",boolean,offsetof(CEdText,blink),0,"$CB,\"Blink\"$\n"},
    {"invert",boolean,offsetof(CEdText,invert),0,"$CB,\"Invert\"$\n"},
    {"underline",boolean,offsetof(CEdText,underline),0,"$CB,\"Underline\"$\n"},
    {"tree",boolean,offsetof(CEdText,tree),0,"$CB,\"Tree\"$\n"},
    {"collapsed",boolean,offsetof(CEdText,collapsed),0,"$CB,\"Collapsed\"$\n"},
    {"scroll_x",u8,offsetof(CEdText,scroll_x),512,"$DA-P,A=\"Scroll X Length Expression:%s\"$\n"},
    {"shift_x",u8,offsetof(CEdText,shift_x),512,"$DA-P,A=\"X Offset Expression       :%s\"$\n"},
    {"shift_y",u8,offsetof(CEdText,shift_y),512,"$DA-P,A=\"Y Offset Expression       :%s\"$\n"},
    {"define_str",u8,offsetof(CEdText,define_str),512,"$DA-P,A=\"Define Str                :%s\"$\n"},
    {"html_link",u8,offsetof(CEdText,html_link),512,"$DA-P,A=\"Html Link                 :%s\"$\n"},
  };
  const CKernelMember song_fields[]{
    {"tag",u8,offsetof(CEdSong,tag),512,tag},
    {"song",u8,offsetof(CEdSong,song),512,"$DA-P,A=\"Song          :%s\"$\n"},
  };
  const CKernelMember html_fields[]{
    {"tag",u8,offsetof(CEdHtmlCode,tag),512,"$DA-P,A=\"Html Code:%s\"$\n"},
  };
  const CKernelMember tree_fields[]{
    {"tag",u8,offsetof(CEdTree,tag),512,tag},
    {"indent",i64,offsetof(CEdTree,indent),0,"$DA,A=\"Indention:%d\"$\n"},
    {"collapsed",boolean,offsetof(CEdTree,collapsed),0,"$CB,\"Collapsed\"$\n"},
  };
  constexpr char setting[]="$DA-P,A=\"Setting Val:%s\"$\n";
  const CKernelMember page_fields[]{
    {"val",u8,offsetof(CEdPageSetting1,val),512,setting},
    {"winrel",boolean,offsetof(CEdPageSetting1,winrel),0,nullptr},
  };
  const CKernelMember page_win_fields[]{
    page_fields[0],
    {"winrel",boolean,offsetof(CEdPageSetting1,winrel),0,"$CB,\"Win Relative\"$\n"},
  };
  const CKernelMember cursor_fields[]{
    {"left_exp",u8,offsetof(CEdCursorMovement,left_exp),512,"$DA-P,A=\"X Expression (LE):%s\"$\n"},
    {"right_exp",u8,offsetof(CEdCursorMovement,right_exp),512,"$DA-P,A=\"Y Expression (RE):%s\"$\n"},
    {"left_x",boolean,offsetof(CEdCursorMovement,left_x),0,"$CB,\"Left   X \"$\n"},
    {"center_x",boolean,offsetof(CEdCursorMovement,center_x),0,"$CB,\"Center X \"$\n"},
    {"right_x",boolean,offsetof(CEdCursorMovement,right_x),0,"$CB,\"Right  X \"$\n"},
    {"margin_rel",boolean,offsetof(CEdCursorMovement,margin_rel),0,"$CB,\"Margin Rel X\"$\n"},
    {"top_y",boolean,offsetof(CEdCursorMovement,top_y),0,"$CB,\"Top    Y \"$\n"},
    {"center_y",boolean,offsetof(CEdCursorMovement,center_y),0,"$CB,\"Center Y \"$\n"},
    {"bottom_y",boolean,offsetof(CEdCursorMovement,bottom_y),0,"$CB,\"Bottom Y \"$\n"},
    {"page_rel",boolean,offsetof(CEdCursorMovement,page_rel),0,"$CB,\"Page Rel Y\"$\n"},
    {"quote",boolean,offsetof(CEdCursorMovement,quote),0,"$CB,\"Quote\"$\n"},
  };
  const CKernelMember macro_fields[]{
    {"tag",u8,offsetof(CEdMacroMenu,tag),512,"$DA-P,A=\"Tag Text                  :%s\"$\n"},
    {"left_macro",u8,offsetof(CEdMacroMenu,left_macro),512,"$DA-P,A=\"Left Click Macro          :%s\"$\n"},
    {"left_exp",u8,offsetof(CEdMacroMenu,left_exp),512,"$DA-P,A=\"Left Click Expression     :%s\"$\n"},
    {"popup",boolean,offsetof(CEdMacroMenu,popup),0,popup},
    {"left_is_in_str",boolean,offsetof(CEdMacroMenu,left_is_in_str),0,"$CB,\"Left is InStr\"$\n"},
    {"left_x",boolean,offsetof(CEdMacroMenu,left_x),0,"$CB,\"Left X \"$\n"},
    {"center_x",boolean,offsetof(CEdMacroMenu,center_x),0,"$CB,\"Center X \"$\n"},
    {"right_x",boolean,offsetof(CEdMacroMenu,right_x),0,"$CB,\"Right X \"$\n"},
    {"margin_rel",boolean,offsetof(CEdMacroMenu,margin_rel),0,"$CB,\"Margin Rel X\"$\n"},
    {"blink",boolean,offsetof(CEdMacroMenu,blink),0,"$CB,\"Blink\"$\n"},
    {"invert",boolean,offsetof(CEdMacroMenu,invert),0,"$CB,\"Invert\"$\n"},
    {"underline",boolean,offsetof(CEdMacroMenu,underline),0,"$CB,\"Underline\"$\n"},
    {"escape",boolean,offsetof(CEdMacroMenu,escape),0,"$CB,\"Escape\"$\n"},
    {"scroll_x",u8,offsetof(CEdMacroMenu,scroll_x),512,"$DA-P,A=\"Scroll X Length Expression:%s\"$\n"},
    {"shift_x",u8,offsetof(CEdMacroMenu,shift_x),512,"$DA-P,A=\"X Offset Expression       :%s\"$\n"},
    {"shift_y",u8,offsetof(CEdMacroMenu,shift_y),512,"$DA-P,A=\"Y Offset Expression       :%s\"$\n"},
  };
  const CKernelMember button_fields[]{
    {"tag",u8,offsetof(CEdBttn,tag),512,tag},
    {"popup",boolean,offsetof(CEdBttn,popup),0,popup},
    {"left_x",boolean,offsetof(CEdBttn,left_x),0,"$CB,\"Left X \"$\n"},
    {"center_x",boolean,offsetof(CEdBttn,center_x),0,"$CB,\"Center X \"$\n"},
    {"right_x",boolean,offsetof(CEdBttn,right_x),0,"$CB,\"Right X \"$\n"},
    {"margin_rel",boolean,offsetof(CEdBttn,margin_rel),0,"$CB,\"Margin Rel X\"$\n"},
    {"escape",boolean,offsetof(CEdBttn,escape),0,"$CB,\"Escape\"$\n"},
    {"left_macro",u8,offsetof(CEdBttn,left_macro),512,"$DA-P,A=\"Left Click Macro:%s\"$\n"},
    {"left_is_in_str",boolean,offsetof(CEdBttn,left_is_in_str),0,"$CB,\"Left is InStr\"$\n"},
    {"left_exp",u8,offsetof(CEdBttn,left_exp),512,"$DA-P,A=\"Left Click Expression:%s\"$\n"},
    {"quote",boolean,offsetof(CEdBttn,quote),0,quote},
  };
  constexpr char refresh[]="$CB,\"Refresh Data\"$\n";
  constexpr char int_size[]="$LS,D=\"ST_INT_SIZE_TYPES\"$\n";
  const CKernelMember check_fields[]{
    {"tag",u8,offsetof(CEdCheckBox,tag),512,tag},
    {"refresh",boolean,offsetof(CEdCheckBox,refresh),0,refresh},
    {"type",i64,offsetof(CEdCheckBox,type),0,int_size},
  };
  const CKernelMember list_fields[]{
    {"tag",u8,offsetof(CEdLst,tag),512,"$DA-P,A=\"Dft Sel    :%s\"$\n"},
    {"define_str",u8,offsetof(CEdLst,define_str),512,"$DA-P,A=\"Define Str    :%s\"$\n"},
    {"refresh",boolean,offsetof(CEdLst,refresh),0,refresh},
    {"type",i64,offsetof(CEdLst,type),0,int_size},
  };
  const CKernelMember hex_fields[]{
    {"cnt",i64,offsetof(CEdHexEd,cnt),0,"$DA,A=\"Count:%d\"$\n"},
    {"cols",i64,offsetof(CEdHexEd,cols),0,"$DA,A=\"Columns:%d\"$\n"},
    {"zero",boolean,offsetof(CEdHexEd,zero),0,"$CB,\"Zero Based\"$\n"},
    {"refresh",boolean,offsetof(CEdHexEd,refresh),0,refresh},
  };
  constexpr char update[]="$CB,\"Update Data\"$\n";
  const CKernelMember number_fields[]{
    {"fmt_str",u8,offsetof(CEdDataNum,fmt_str),512,"$DA-P,A=\"Format Str:%s\"$\n"},
    {"len",i64,offsetof(CEdDataNum,len),0,nullptr},
    {"term",boolean,offsetof(CEdDataNum,term),0,"$CB,\"Form Field Terminator\"$\n"},
    {"remalloc",boolean,offsetof(CEdDataNum,remalloc),0,nullptr},
    {"refresh",boolean,offsetof(CEdDataNum,refresh),0,refresh},
    {"update",boolean,offsetof(CEdDataNum,update),0,update},
  };
  const CKernelMember string_fields[]{
    number_fields[0],
    {"len",i64,offsetof(CEdDataNum,len),0,"$DA,A=\"Length:%d\"$\n"},
    {"term",boolean,offsetof(CEdDataNum,term),0,"$CB,\"Zero Terminator\"$\n"},
    {"remalloc",boolean,offsetof(CEdDataNum,remalloc),0,"$CB,\"Remalloc for Unlimited Length\"$\n"},
    number_fields[4],
    number_fields[5],
  };
  const CKernelMember bin_fields[]{
    {"tag",u8,offsetof(CEdBin,tag),512,tag},
    {"bin_num",i64,offsetof(CEdBin,bin_num),0,"$DA,A=\"Bin Num:%d\"$\n"},
    {"bin_ptr_link_file",u8,offsetof(CEdBin,bin_ptr_link_file),512,"$DA-P,A=\"File:%s\"$\n"},
    {"bin_ptr_link_bin_num",i64,offsetof(CEdBin,bin_ptr_link_bin_num),0,"$DA,A=\"File Bin Num:%d\"$\n"},
    {"bin_ptr_link_tag",u8,offsetof(CEdBin,bin_ptr_link_tag),512,"$DA-P,A=\"File Bin Tag:%s\"$\n"},
  };
  const CKernelMember macro_sprite_fields[]{
    {"tag",u8,offsetof(CEdMacroSprite,tag),512,"$DA-P,A=\"Tag Text       :%s\"$\n"},
    {"exp",u8,offsetof(CEdMacroSprite,exp),512,"$DA-P,A=\"Macro          :%s\"$\n"},
    {"escape",boolean,offsetof(CEdMacroSprite,escape),0,"$CB,\"Escape\"$\n"},
    {"popup",boolean,offsetof(CEdMacroSprite,popup),0,popup},
    {"is_in_str",boolean,offsetof(CEdMacroSprite,is_in_str),0,"$CB,\"InStr\"$\n"},
  };
  const CKernelMember menu_sprite_fields[]{
    macro_sprite_fields[0],
    {"exp",u8,offsetof(CEdMacroSprite,exp),512,"$DA-P,A=\"Expression     :%s\"$\n"},
    macro_sprite_fields[2],
    {"popup",boolean,offsetof(CEdMacroSprite,popup),0,nullptr},
    {"is_in_str",boolean,offsetof(CEdMacroSprite,is_in_str),0,nullptr},
  };
  return CmpKernelMembers(*text,text_fields) &&
         CmpKernelMembers(*song,song_fields) &&
         CmpKernelMembers(*html_code,html_fields) &&
         CmpKernelMembers(*tree,tree_fields) &&
         CmpKernelMembers(*page,page_fields) &&
         CmpKernelMembers(*page_win,page_win_fields) &&
         CmpKernelMembers(*cursor,cursor_fields) &&
         CmpKernelMembers(*macro,macro_fields) &&
         CmpKernelMembers(*button,button_fields) &&
         CmpKernelMembers(*check,check_fields) &&
         CmpKernelMembers(*list,list_fields) &&
         CmpKernelMembers(*hex,hex_fields) &&
         CmpKernelMembers(*number,number_fields) &&
         CmpKernelMembers(*string,string_fields) &&
         CmpKernelMembers(*bin,bin_fields) &&
         CmpKernelMembers(*macro_sprite,macro_sprite_fields) &&
         CmpKernelMembers(*menu_sprite,menu_sprite_fields);
}

static bool CmpFindWizData(CHashTable *table)
{
  auto *cls=CmpKernelClass(table,"CFind",sizeof(CFind),false);
  auto *u8=FindType("U8",table),*boolean=FindType("Bool",table);
  const CKernelMember fields[]{
    {"find_text",u8,offsetof(CFind,find_text),STR_LEN,"$DA-P,A=\"FIND        :%s\"$\n"},
    {"replace_text",u8,offsetof(CFind,replace_text),STR_LEN,"$DA-P,A=\"REPLACE     :%s\"$\n"},
    {"replace",boolean,offsetof(CFind,replace),0,"$CB,\"REPLACE\"$\n"},
    {"match_case",boolean,offsetof(CFind,match_case),0,"$CB,\"MATCH CASE\"$\n"},
    {"whole_labels",boolean,offsetof(CFind,whole_labels),0,"$CB,\"WHOLE LABELS\"$\n"},
    {"filemask",u8,offsetof(CFind,filemask),STR_LEN,"$DA-P,A=\"FILE MASK   :%s\"$\n"},
    {"recurse",boolean,offsetof(CFind,recurse),0,"$CB,\"RECURSE\"$\n"},
  };
  return cls && CmpKernelMembers(*cls,fields);
}

static bool CmpDolDocGlobals(CHashTable *table)
{
  auto *cls=CmpKernelClass(table,"CDolDocGlbls",sizeof(CDolDocGlbls));
  auto *i32=FindType("I32",table),*i64=FindType("I64",table);
  const CKernelMember fields[]{
    {"hash", FindType("CHashTable",table)+1, offsetof(CDolDocGlbls,hash)},
    {"dft_de_flags", i64, offsetof(CDolDocGlbls,dft_de_flags), DOCT_TYPES_NUM},
    {"type_flags_nontag_invis", i64, offsetof(CDolDocGlbls,type_flags_nontag_invis), 1},
    {"type_flags_form", i64, offsetof(CDolDocGlbls,type_flags_form), 1},
    {"type_flags_data", i64, offsetof(CDolDocGlbls,type_flags_data), 1},
    {"type_flags_chk_dup", i64, offsetof(CDolDocGlbls,type_flags_chk_dup), 1},
    {"clean_scan_codes", i64, offsetof(CDolDocGlbls,clean_scan_codes), 4},
    {"dft_type_flags", i32, offsetof(CDolDocGlbls,dft_type_flags), DOCT_TYPES_NUM},
  };
  return cls && CmpKernelMembers(*cls,fields) &&
         CmpKernelGlobal(table,"doldoc",cls,&doldoc);
}

static bool CmpDocData(CHashTable *table, CHashClass &task)
{
  static_assert(offsetof(CDocEntryBase,user_data)==80);
  static_assert(offsetof(CDocEntry,define_str)==128 &&
                offsetof(CDocEntry,my_fmt_data)==160 &&
                offsetof(CDocEntry,hex_ed_width)==168);
  static_assert(offsetof(CDoc,parent_doc)==616 && offsetof(CDoc,desc)==624);
  static_assert(offsetof(CDoc,cur_bin_num)==276);
  auto *doc = CmpKernelClass(table, "CDoc", sizeof(CDoc));
  auto *base = CmpKernelClass(table, "CDocEntryBase", sizeof(CDocEntryBase));
  auto *entry = CmpKernelClass(table, "CDocEntry", sizeof(CDocEntry));
  auto *settings = CmpKernelClass(table, "CDocSettings", sizeof(CDocSettings));
  auto *bin = CmpKernelClass(table, "CDocBin", sizeof(CDocBin));
  auto *filename = CmpKernelClass(table, "CEdFileName", sizeof(CEdFileName));
  auto *find = CmpKernelClass(table, "CEdFindText", sizeof(CEdFindText));
  auto *gtl = CmpKernelClass(table, "CEdLineGoTo", sizeof(CEdLineGoTo));
  auto *undo = CmpKernelClass(table, "CDocUndo", sizeof(CDocUndo));
  if (!doc || !base || !entry || !settings || !bin || !filename || !find || !gtl || !undo)
    return false;
  auto *i8 = FindType("I8", table);
  auto *i16 = FindType("I16", table);
  auto *u16 = FindType("U16", table);
  auto *i32 = FindType("I32", table);
  auto *i64 = FindType("I64", table);
  auto *u64 = FindType("U64", table);
  auto *u8 = FindType("U8", table);
  auto *u8ptr = u8 + 1;
  auto *boolean = FindType("Bool", table);
  auto *u32 = FindType("U32", table);
  auto *heap = CurrentTask()->data_heap;
  const struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset, count = 0;
    const char *format = nullptr;
  } members[]{
      {"head", doc, base, offsetof(CDoc, head)},
      {"flags", doc, u64, offsetof(CDoc, flags)},
      {"locked_flags", doc, u64, offsetof(CDoc, locked_flags)},
      {"cur_entry", doc, entry + 1, offsetof(CDoc, cur_entry)},
      {"old_cur_entry", doc, entry + 1, offsetof(CDoc, old_cur_entry)},
      {"cur_col", doc, i32, offsetof(CDoc, cur_col)},
      {"old_cur_col", doc, i32, offsetof(CDoc, old_cur_col)},
      {"line_start_col", doc, i32, offsetof(CDoc, line_start_col)},
      {"top_line_num", doc, i32, offsetof(CDoc, top_line_num)},
      {"dollar_buf_size", doc, i32, offsetof(CDoc, dollar_buf_size)},
      {"dollar_buf_ptr", doc, i32, offsetof(CDoc, dollar_buf_ptr)},
      {"dollar_buf", doc, u8ptr, offsetof(CDoc, dollar_buf)},
      {"win_task", doc, &task + 1, offsetof(CDoc, win_task)},
      {"mem_task", doc, &task + 1, offsetof(CDoc, mem_task)},
      {"owning_task", doc, &task + 1, offsetof(CDoc, owning_task)},
      {"undo_cnt", doc, i32, offsetof(CDoc, undo_cnt)},
      {"page_line_num", doc, i32, offsetof(CDoc, page_line_num)},
      {"x", doc, i32, offsetof(CDoc, x)},
      {"y", doc, i32, offsetof(CDoc, y)},
      {"min_x", doc, i32, offsetof(CDoc, min_x)},
      {"max_x", doc, i32, offsetof(CDoc, max_x)},
      {"min_y", doc, i32, offsetof(CDoc, min_y)},
      {"max_y", doc, i32, offsetof(CDoc, max_y)},
      {"line", doc, i64, offsetof(CDoc, line)},
      {"col", doc, i64, offsetof(CDoc, col)},
      {"best_d", doc, i64, offsetof(CDoc, best_d)},
      {"old_win_top", doc, i64, offsetof(CDoc, old_win_top)},
      {"old_win_bottom", doc, i64, offsetof(CDoc, old_win_bottom)},
      {"old_win_left", doc, i64, offsetof(CDoc, old_win_left)},
      {"old_win_right", doc, i64, offsetof(CDoc, old_win_right)},
      {"cmd_U8", doc, i64, offsetof(CDoc, cmd_U8)},
      {"updates_cnt", doc, i64, offsetof(CDoc, updates_cnt)},
      {"max_entries", doc, i64, offsetof(CDoc, max_entries)},
      {"find_replace", doc, find + 1, offsetof(CDoc, find_replace)},
      {"filename", doc, filename, offsetof(CDoc, filename)},
      {"file_attr", doc, i64, offsetof(CDoc, file_attr)},
      {"doc_signature", doc, u32, offsetof(CDoc, doc_signature)},
      {"cur_bin_num", doc, u32, offsetof(CDoc, cur_bin_num)},
      {"user_put_data", doc, u8ptr, offsetof(CDoc, user_put_data)},
      {"parent_doc", doc, doc + 1, offsetof(CDoc, parent_doc)},
      {"desc", doc, u64, offsetof(CDoc, desc)},
      {"bin_head", doc, bin, offsetof(CDoc, bin_head)},
      {"undo_head", doc, undo, offsetof(CDoc, undo_head)},
      {"settings_head", doc, settings, offsetof(CDoc, settings_head)},
      {"user_data", doc, i64, offsetof(CDoc, user_data)},
      {"next", base, base + 1, offsetof(CDocEntryBase, next)},
      {"last", base, base + 1, offsetof(CDocEntryBase, last)},
      {"tag", base, u8ptr, offsetof(CDocEntryBase, tag)},
      {"type_u8", base, u8, offsetof(CDocEntryBase, type)},
      {"type", base, u32, offsetof(CDocEntryBase, type)},
      {"page_line_num", base, i32, offsetof(CDocEntryBase, page_line_num)},
      {"de_flags", base, i64, offsetof(CDocEntryBase, de_flags)},
      {"x", base, i32, offsetof(CDocEntryBase, x)},
      {"y", base, i32, offsetof(CDocEntryBase, y)},
      {"min_col", base, u32, offsetof(CDocEntryBase, min_col)},
      {"max_col", base, u32, offsetof(CDocEntryBase, max_col)},
      {"settings", base, settings, offsetof(CDocEntryBase, settings)},
      {"user_data", base, i64, offsetof(CDocEntryBase, user_data)},
      {"de_flags", entry, u64,
       offsetof(CDocEntry, base) + offsetof(CDocEntryBase, de_flags)},
      {"tag", entry, u8ptr,
       offsetof(CDocEntry, base) + offsetof(CDocEntryBase, tag)},
      {"last", entry, entry + 1,
       offsetof(CDocEntry, base) + offsetof(CDocEntryBase, last)},
      {"next", entry, entry + 1, offsetof(CDocEntry, base) + offsetof(CDocEntryBase, next)},
      {"type_u8", entry, u8, offsetof(CDocEntry, base) + offsetof(CDocEntryBase, type)},
      {"type", entry, u32, offsetof(CDocEntry, base) + offsetof(CDocEntryBase, type)},
      {"page_line_num", entry, i32,
       offsetof(CDocEntry, base) + offsetof(CDocEntryBase, page_line_num)},
      {"x", entry, i32, offsetof(CDocEntry, base) + offsetof(CDocEntryBase, x)},
      {"y", entry, i32, offsetof(CDocEntry, base) + offsetof(CDocEntryBase, y)},
      {"min_col", entry, FindType("U32", table), offsetof(CDocEntry, base) + offsetof(CDocEntryBase, min_col)},
      {"max_col", entry, FindType("U32", table), offsetof(CDocEntry, base) + offsetof(CDocEntryBase, max_col)},
      {"settings", entry, settings, offsetof(CDocEntry, base) + offsetof(CDocEntryBase, settings)},
      {"user_data", entry, i64,
       offsetof(CDocEntry, base) + offsetof(CDocEntryBase, user_data)},
      {"attr", entry, i64, offsetof(CDocEntry, attr)},
      {"cursor_x_offset", entry, i64, offsetof(CDocEntry, cursor_x_offset)},
      {"left_exp", entry, i64, offsetof(CDocEntry, left_exp)},
      {"left_macro", entry, u8ptr, offsetof(CDocEntry, left_macro)},
      {"cursor_y_offset", entry, i64, offsetof(CDocEntry, cursor_y_offset)},
      {"right_exp", entry, i64, offsetof(CDocEntry, right_exp)},
      {"right_macro", entry, u8ptr, offsetof(CDocEntry, right_macro)},
      {"define_str", entry, u8ptr, offsetof(CDocEntry, define_str)},
      {"aux_str", entry, u8ptr, offsetof(CDocEntry, aux_str)},
      {"bin_ptr_link", entry, u8ptr, offsetof(CDocEntry, bin_ptr_link)},
      {"html_link", entry, u8ptr, offsetof(CDocEntry, html_link)},
      {"my_fmt_data", entry, u8ptr, offsetof(CDocEntry, my_fmt_data)},
      {"hex_ed_width", entry, i64, offsetof(CDocEntry, hex_ed_width)},
      {"scroll_len", entry, i32, offsetof(CDocEntry, scroll_len)},
      {"len", entry, i32, offsetof(CDocEntry, len)},
      {"bin_num", entry, i32, offsetof(CDocEntry, bin_num)},
      {"raw_type", entry, u8, offsetof(CDocEntry, raw_type)},
      {"pad", entry, u8, offsetof(CDocEntry, pad), sizeof(CDocEntry::pad)},
      {"bin_data", entry, bin + 1, offsetof(CDocEntry, bin_data)},
      {"data", entry, u8ptr, offsetof(CDocEntry, data)},
      {"final_u32_attr", settings, u32, offsetof(CDocSettings, final_u32_attr)},
      {"left_margin", settings, i16, offsetof(CDocSettings, left_margin)},
      {"right_margin", settings, i16, offsetof(CDocSettings, right_margin)},
      {"indent", settings, i16, offsetof(CDocSettings, indent)},
      {"page_len", settings, u16, offsetof(CDocSettings, page_len)},
      {"header", settings, u16, offsetof(CDocSettings, header)},
      {"footer", settings, u16, offsetof(CDocSettings, footer)},
      {"shifted_x", settings, i8, offsetof(CDocSettings, shifted_x)},
      {"shifted_y", settings, i8, offsetof(CDocSettings, shifted_y)},
      {"state", settings, u8, offsetof(CDocSettings, state)},
      {"comment_depth", settings, u8, offsetof(CDocSettings, comment_depth)},
      {"paren_depth", settings, u8, offsetof(CDocSettings, paren_depth)},
      {"brace_depth", settings, u8, offsetof(CDocSettings, brace_depth)},
      {"cur_text_attr", settings, u8, offsetof(CDocSettings, cur_text_attr)},
      {"dft_text_attr", settings, u8, offsetof(CDocSettings, dft_text_attr)},
      {"next", bin, bin + 1, offsetof(CDocBin, next)},
      {"last", bin, bin + 1, offsetof(CDocBin, last)},
      {"tmp_use_cnt", bin, i32, offsetof(CDocBin, tmp_use_cnt)},
      {"renum_num", bin, i32, offsetof(CDocBin, renum_num)},
      {"tag", bin, u8ptr, offsetof(CDocBin, tag)},
      {"start", bin, FindType("U0", table), offsetof(CDocBin, num)},
      {"num", bin, FindType("U32", table), offsetof(CDocBin, num)},
      {"flags", bin, FindType("U32", table), offsetof(CDocBin, flags)},
      {"size", bin, FindType("U32", table), offsetof(CDocBin, size)},
      {"use_cnt", bin, FindType("U32", table), offsetof(CDocBin, use_cnt)},
      {"end", bin, FindType("U0", table), offsetof(CDocBin, data)},
      {"data", bin, u8ptr, offsetof(CDocBin, data)},
      {"dirc", filename, FindType("CDirContext", table) + 1,
       offsetof(CEdFileName, dirc)},
      {"name", filename, u8, offsetof(CEdFileName, name),
       sizeof(CEdFileName::name), "$DA-P,LEN=255,A=\"FileName:%s\"$"},
      {"find_text", find, u8, offsetof(CEdFindText, find_text), sizeof(CEdFindText::find_text),
       "$DA-P,A=\"Find        :%s\"$\n"},
      {"replace_text", find, u8, offsetof(CEdFindText, replace_text), sizeof(CEdFindText::replace_text),
       "$DA-P,A=\"Replace     :%s\"$\n"},
      {"replace", find, boolean, offsetof(CEdFindText, replace), 0, "$CB,\"Replace\"$\n"},
      {"scan_fwd", find, boolean, offsetof(CEdFindText, scan_fwd), 0, "$CB,\"Fwd\"$\n"},
      {"scan_sel_text", find, boolean, offsetof(CEdFindText, scan_sel_text), 0, "$CB,\"Selection\"$\n"},
      {"match_case", find, boolean, offsetof(CEdFindText, match_case), 0, "$CB,\"Match Case\"$\n"},
      {"whole_labels", find, boolean, offsetof(CEdFindText, whole_labels), 0, "$CB,\"Whole Labels\"$\n"},
      {"local_var", find, boolean, offsetof(CEdFindText, local_var), 0, "$CB,\"Rename Local Var\"$\n"},
      {"pmt", find, boolean, offsetof(CEdFindText, pmt)},
      {"pad", find, boolean, offsetof(CEdFindText, pad)},
      {"filter_lines", find, i64, offsetof(CEdFindText, filter_lines), 0,
       "$DA,A=\"Filter Lines:%d\"$\n"},
      {"line", gtl, i64, offsetof(CEdLineGoTo, line), 0, "$DA,A=\"Go to Line:%d\"$"},
      {"next", undo, undo + 1, offsetof(CDocUndo, next)},
      {"last", undo, undo + 1, offsetof(CDocUndo, last)},
      {"size", undo, i64, offsetof(CDocUndo, size)},
      {"doc_flags", undo, i64, offsetof(CDocUndo, doc_flags)},
      {"time_stamp", undo, i64, offsetof(CDocUndo, time_stamp)},
      {"body", undo, u8ptr, offsetof(CDocUndo, body)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *m = name ? MemberAdd(*member.record, name, *member.type, member.offset)
                   : nullptr;
    if (!m) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      m->dim.next = axis;
      m->dim.total_cnt = member.count;
      m->size = member.count * member.type->size;
    }
    if (member.format && !CmpMemberFormat(*m, member.format, heap))
      return false;
  }

  const char *args[]{"doc", "doc_e", "mem_task"};
  CHashClass *types[]{doc + 1, entry + 1, &task + 1};
  const char *key_args[]{"doc", "data", "ch", "sc"};
  CHashClass *key_types[]{doc + 1, u8ptr, i64, i64};
  const char *str_args[]{"doc", "data", "st"};
  CHashClass *str_types[]{doc + 1, u8ptr, u8ptr};
  auto *f64 = FindType("F64", table);
  return CmpDocWidgetWizData(table) && CmpFindWizData(table) &&
         CmpKernelCallback(table, *entry, "left_cb",
                           offsetof(CDocEntry, left_cb), *i64, 2, args,
                           types) &&
         CmpKernelCallback(table, *entry, "right_cb",
                           offsetof(CDocEntry, right_cb), *i64, 2, args,
                           types) &&
         CmpKernelCallback(table, *entry, "tag_cb", offsetof(CDocEntry, tag_cb),
                           *u8ptr, 3, args, types) &&
         CmpKernelCallback(table, *doc, "left_click_link",
                           offsetof(CDoc, left_click_link), *i64, 2, args,
                           types) &&
         CmpKernelCallback(table, *doc, "right_click_link",
                           offsetof(CDoc, right_click_link), *i64, 2, args,
                           types) &&
         CmpKernelCallback(table, *doc, "user_put_key",
                           offsetof(CDoc, user_put_key),
                           *FindType("Bool", table), 4, key_args, key_types) &&
         CmpKernelCallback(table, *doc, "user_put_s",
                           offsetof(CDoc, user_put_s),
                           *FindType("Bool", table), 3, str_args, str_types) &&
         CmpKernelGlobal(table, "sys_registry_doc", doc + 1,
                         reinterpret_cast<void *>(CmpSysExport("sys_registry_doc"))) &&
         CmpKernelGlobal(table, "sys_clip_doc", doc + 1,
                         reinterpret_cast<void *>(CmpSysExport("sys_clip_doc"))) &&
         CmpKernelFunctionPointer(table,"fp_getstr2",*u8ptr,"flags",i64) &&
         CmpKernelFunctionPointer(table,"fp_doc_put",doc[1],"task",&task+1) &&
         CmpKernelGlobal(table, "sys_msg_flags", i64,
                         reinterpret_cast<void *>(CmpSysExport("sys_msg_flags")), 1) &&
         CmpKernelGlobal(table, "registry_version", f64,
                         reinterpret_cast<void *>(CmpSysExport("registry_version"))) &&
         CmpKernelGlobal(table, "sys_os_version", f64,
                         reinterpret_cast<void *>(CmpSysExport("sys_os_version")));
}

static bool CmpQueData(CHashTable *table)
{
  auto *que=CmpKernelClass(table,"CQue",sizeof(CQue));
  auto *vec=CmpKernelClass(table,"CQueVectU8",sizeof(CQueVectU8));
  if (!que || !vec)
    return false;
  auto *i64=FindType("I64",table);
  auto *u8=FindType("U8",table);
  const CKernelMember que_fields[]{
    {"next",que+1,offsetof(CQue,next)},
    {"last",que+1,offsetof(CQue,last)},
  };
  const CKernelMember vec_fields[]{
    {"next",vec+1,offsetof(CQueVectU8,next)},
    {"last",vec+1,offsetof(CQueVectU8,last)},
    {"total_cnt",i64,offsetof(CQueVectU8,total_cnt)},
    {"node_cnt",i64,offsetof(CQueVectU8,node_cnt)},
    {"min_idx",i64,offsetof(CQueVectU8,min_idx)},
    {"body",u8,offsetof(CQueVectU8,body),QUE_VECT_U8_CNT},
  };
  return CmpKernelMembers(*que,que_fields) && CmpKernelMembers(*vec,vec_fields);
}

static bool CmpComplexData(CHashTable *table)
{
  auto *i_pt=CmpKernelClass(table,"CD2I64",sizeof(CD2I64));
  auto *f_pt=CmpKernelClass(table,"CD2",sizeof(CD2));
  auto *cls=CmpKernelClass(table,"Complex",sizeof(Complex));
  auto *i64=FindType("I64",table);
  auto *f64=FindType("F64",table);
  if (!i_pt || !f_pt || !cls || !i64 || !f64)
    return false;
  const CKernelMember i_fields[]{
    {"x",i64,offsetof(CD2I64,x)}, {"y",i64,offsetof(CD2I64,y)},
  };
  const CKernelMember f_fields[]{
    {"x",f64,offsetof(CD2,x)}, {"y",f64,offsetof(CD2,y)},
  };
  const CKernelMember complex_fields[]{
    {"x",f64,offsetof(Complex,x)}, {"y",f64,offsetof(Complex,y)},
  };
  return CmpKernelMembers(*i_pt,i_fields) && CmpKernelMembers(*f_pt,f_fields) &&
         CmpKernelMembers(*cls,complex_fields);
}

static bool CmpFifoData(CHashTable *table)
{
  auto *u8 = CmpKernelClass(table, "CFifoU8", sizeof(CFifoU8));
  auto *i64 = CmpKernelClass(table, "CFifoI64", sizeof(CFifoI64));
  if (!u8 || !i64)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *integer = FindType("I64", table);
  const struct {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
  } members[]{
      {"buf", u8, FindType("U8", table) + 1, offsetof(CFifoU8, buf)},
      {"mask", u8, integer, offsetof(CFifoU8, mask)},
      {"in_ptr", u8, integer, offsetof(CFifoU8, in_ptr)},
      {"out_ptr", u8, integer, offsetof(CFifoU8, out_ptr)},
      {"buf", i64, integer + 1, offsetof(CFifoI64, buf)},
      {"mask", i64, integer, offsetof(CFifoI64, mask)},
      {"in_ptr", i64, integer, offsetof(CFifoI64, in_ptr)},
      {"out_ptr", i64, integer, offsetof(CFifoI64, out_ptr)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    if (!name || !MemberAdd(*member.record, name, *member.type, member.offset)) {
      Free(name);
      return false;
    }
  }
  return true;
}

static bool CmpDateData(CHashTable *table)
{
  auto *date = CmpKernelClass(table, "CDate", sizeof(CDate));
  auto *ds = CmpKernelClass(table, "CDateStruct", sizeof(CDateStruct));
  if (!date || !ds)
    return false;
  date->raw_type = RT_I64;
  date->fwd_class = FindType("I64i", table);
  auto *heap = CurrentTask()->data_heap;
  auto *time = StrNew("time", heap);
  if (!time ||
      !MemberAdd(*date, time, *FindType("U32", table), offsetof(CDate, time))) {
    Free(time);
    return false;
  }
  auto *day = StrNew("date", heap);
  if (!day ||
      !MemberAdd(*date, day, *FindType("I32", table), offsetof(CDate, date))) {
    Free(day);
    return false;
  }
  const struct {
    const char *name;
    size_t offset;
  } fields[]{
      {"sec10000", offsetof(CDateStruct, sec10000)},
      {"sec100", offsetof(CDateStruct, sec100)},
      {"sec", offsetof(CDateStruct, sec)},
      {"min", offsetof(CDateStruct, min)},
      {"hour", offsetof(CDateStruct, hour)},
      {"day_of_week", offsetof(CDateStruct, day_of_week)},
      {"day_of_mon", offsetof(CDateStruct, day_of_mon)},
      {"mon", offsetof(CDateStruct, mon)},
      {"year", offsetof(CDateStruct, year)},
  };
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    auto *type = FindType(field.offset == offsetof(CDateStruct, year) ? "I32" : "U8", table);
    if (!name || !MemberAdd(*ds, name, *type, field.offset)) {
      Free(name);
      return false;
    }
  }
  auto *u16 = FindType("U16", table);
  auto *compile_time=reinterpret_cast<void *>(CmpSysExport("SYS_COMPILE_TIME"));
  return compile_time &&
         CmpKernelGlobal(table,"sys_compile_time",date,compile_time,0,nullptr,
                         "SYS_COMPILE_TIME") &&
         CmpKernelGlobal(table, "local_time_offset", date, &local_time_offset) &&
         CmpKernelGlobal(table, "mon_start_days1", u16, mon_start_days1, 12) &&
         CmpKernelGlobal(table, "mon_start_days2", u16, mon_start_days2, 12);
}

static bool CmpBinData(CHashTable *table)
{
  static_assert(sizeof(CBinFile) == 32 && offsetof(CBinFile, jmp) == 0 &&
                offsetof(CBinFile, module_align_bits) == 2 &&
                offsetof(CBinFile, reserved) == 3 &&
                offsetof(CBinFile, bin_signature) == 4 &&
                offsetof(CBinFile, org) == 8 &&
                offsetof(CBinFile, patch_table_offset) == 16 &&
                offsetof(CBinFile, file_size) == 24);
  auto *bin = CmpKernelClass(table, "CBinFile", sizeof(CBinFile));
  if (!bin)
    return false;
  auto *heap = CurrentTask()->data_heap;
  const struct
  {
    const char *name, *type;
    size_t offset;
  } members[]{
      {"jmp", "U16", offsetof(CBinFile, jmp)},
      {"module_align_bits", "U8", offsetof(CBinFile, module_align_bits)},
      {"reserved", "U8", offsetof(CBinFile, reserved)},
      {"bin_signature", "U32", offsetof(CBinFile, bin_signature)},
      {"org", "I64", offsetof(CBinFile, org)},
      {"patch_table_offset", "I64", offsetof(CBinFile, patch_table_offset)},
      {"file_size", "I64", offsetof(CBinFile, file_size)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    if (!name ||
        !MemberAdd(*bin, name, *FindType(member.type, table), member.offset)) {
      Free(name);
      return false;
    }
  }
  return true;
}

#include "KernelBootRecords.inc"

static bool CmpArcData(CHashTable *table)
{
  auto *entry = CmpKernelClass(table, "CArcEntry", sizeof(CArcEntry));
  auto *ctrl = CmpKernelClass(table, "CArcCtrl", sizeof(CArcCtrl));
  if (!entry || !ctrl)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *u8 = FindType("U8", table);
  struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset, count = 0;
  } fields[]{
      {"next", entry, entry + 1, offsetof(CArcEntry, next)},
      {"basecode", entry, FindType("U16", table), offsetof(CArcEntry, basecode)},
      {"ch", entry, u8, offsetof(CArcEntry, ch)},
      {"pad", entry, u8, offsetof(CArcEntry, pad)},
      {"src_pos", ctrl, i64, offsetof(CArcCtrl, src_pos)},
      {"src_size", ctrl, i64, offsetof(CArcCtrl, src_size)},
      {"dst_pos", ctrl, i64, offsetof(CArcCtrl, dst_pos)},
      {"dst_size", ctrl, i64, offsetof(CArcCtrl, dst_size)},
      {"src_buf", ctrl, u8 + 1, offsetof(CArcCtrl, src_buf)},
      {"dst_buf", ctrl, u8 + 1, offsetof(CArcCtrl, dst_buf)},
      {"min_bits", ctrl, i64, offsetof(CArcCtrl, min_bits)},
      {"min_table_entry", ctrl, i64, offsetof(CArcCtrl, min_table_entry)},
      {"cur_entry", ctrl, entry + 1, offsetof(CArcCtrl, cur_entry)},
      {"next_entry", ctrl, entry + 1, offsetof(CArcCtrl, next_entry)},
      {"cur_bits_in_use", ctrl, i64, offsetof(CArcCtrl, cur_bits_in_use)},
      {"next_bits_in_use", ctrl, i64, offsetof(CArcCtrl, next_bits_in_use)},
      {"stk_ptr", ctrl, u8 + 1, offsetof(CArcCtrl, stk_ptr)},
      {"stk_base", ctrl, u8 + 1, offsetof(CArcCtrl, stk_base)},
      {"free_idx", ctrl, i64, offsetof(CArcCtrl, free_idx)},
      {"free_limit", ctrl, i64, offsetof(CArcCtrl, free_limit)},
      {"saved_basecode", ctrl, i64, offsetof(CArcCtrl, saved_basecode)},
      {"entry_used", ctrl, i64, offsetof(CArcCtrl, entry_used)},
      {"last_ch", ctrl, i64, offsetof(CArcCtrl, last_ch)},
      {"compress", ctrl, entry, offsetof(CArcCtrl, compress), ARC_TABLE_SIZE},
      {"hash", ctrl, entry + 1, offsetof(CArcCtrl, hash), ARC_TABLE_SIZE},
  };
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    auto *member = name ? MemberAdd(*field.record, name, *field.type, field.offset)
                        : nullptr;
    if (!member) {
      Free(name);
      return false;
    }
    if (field.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = field.count;
      axis->total_cnt = 1;
      member->dim.next = axis;
      member->dim.total_cnt = field.count;
      member->size = field.type->size * field.count;
    }
  }
  return true;
}

static bool CmpDirData(CHashTable *table)
{
  auto *entry = CmpKernelClass(table, "CDirEntry", sizeof(CDirEntry));
  auto *context = CmpKernelClass(table, "CDirContext", sizeof(CDirContext));
  auto *drive = CmpKernelClass(table, "CDrv", sizeof(CDrv));
  auto *fis = CmpKernelClass(table,"CFAT32FileInfoSect",sizeof(CFAT32FileInfoSect),false);
  auto *bd = CmpKernelClass(table, "CBlkDev", sizeof(CBlkDev));
  auto *file = CmpKernelClass(table, "CFile", sizeof(CFile));
  auto *glbls = CmpKernelClass(table, "CBlkDevGlbls", sizeof(CBlkDevGlbls));
  auto *cache = CmpKernelClass(table, "CCacheBlk", sizeof(CCacheBlk));
  auto *free_lst = CmpKernelClass(table,"CFreeLst",sizeof(CFreeLst));
  auto *arc = CmpKernelClass(table, "CArcCompress", sizeof(CArcCompress));
  auto *prt = CmpKernelClass(table, "CMBRPrt", sizeof(CMBRPrt));
  auto *mbr = CmpKernelClass(table, "CMasterBoot", sizeof(CMasterBoot));
  auto *ata_rep = CmpKernelClass(table, "CATARep", sizeof(CATARep));
  auto *pal16 = CmpKernelClass(table, "CPalindromeU16", sizeof(CPalindromeU16));
  auto *pal32 = CmpKernelClass(table, "CPalindromeU32", sizeof(CPalindromeU32));
  auto *iso_entry = CmpKernelClass(table, "CISODirEntry", sizeof(CISODirEntry));
  auto *iso_desc = CmpKernelClass(table, "CISOPriDesc", sizeof(CISOPriDesc));
  if (!cache || !free_lst || !arc || !prt || !mbr || !ata_rep ||
      !pal16 || !pal32 || !iso_entry || !iso_desc)
    return false;
  if (!entry || !context || !drive || !fis || !bd || !file || !glbls)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *u8 = FindType("U8", table);
  auto *u16 = FindType("U16", table), *u32 = FindType("U32", table);
  const struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
      size_t count = 0;
  } members[]{
      {"little", pal16, u16, offsetof(CPalindromeU16, little)},
      {"big", pal16, u16, offsetof(CPalindromeU16, big)},
      {"little", pal32, u32, offsetof(CPalindromeU32, little)},
      {"big", pal32, u32, offsetof(CPalindromeU32, big)},
      {"pad", iso_entry, u8, offsetof(CISODirEntry, pad0), sizeof(CISODirEntry::pad0)},
      {"loc", iso_entry, pal32, offsetof(CISODirEntry, loc)},
      {"pad", iso_entry, u8, offsetof(CISODirEntry, pad1), sizeof(CISODirEntry::pad1)},
      {"type", iso_desc, u8, offsetof(CISOPriDesc, type)},
      {"id", iso_desc, u8, offsetof(CISOPriDesc, id), sizeof(CISOPriDesc::id)},
      {"version", iso_desc, u8, offsetof(CISOPriDesc, version)},
      {"pad", iso_desc, u8, offsetof(CISOPriDesc, pad0), sizeof(CISOPriDesc::pad0)},
      {"vol_space_size", iso_desc, pal32, offsetof(CISOPriDesc, vol_space_size)},
      {"pad", iso_desc, u8, offsetof(CISOPriDesc, pad1), sizeof(CISOPriDesc::pad1)},
      {"vol_set_size", iso_desc, pal16, offsetof(CISOPriDesc, vol_set_size)},
      {"vol_seq_num", iso_desc, pal16, offsetof(CISOPriDesc, vol_seq_num)},
      {"log_block_size", iso_desc, pal16, offsetof(CISOPriDesc, log_block_size)},
      {"pad", iso_desc, u8, offsetof(CISOPriDesc, pad2), sizeof(CISOPriDesc::pad2)},
      {"root_dir_record", iso_desc, iso_entry, offsetof(CISOPriDesc, root_dir_record)},
      {"pad", iso_desc, u8, offsetof(CISOPriDesc, pad3), sizeof(CISOPriDesc::pad3)},
      {"publisher_id", iso_desc, u8, offsetof(CISOPriDesc, publisher_id),
       sizeof(CISOPriDesc::publisher_id)},
      {"pad", iso_desc, u8, offsetof(CISOPriDesc, pad4), sizeof(CISOPriDesc::pad4)},
      {"file_structure_version", iso_desc, u8, offsetof(CISOPriDesc, file_structure_version)},
      {"pad", iso_desc, u8, offsetof(CISOPriDesc, pad5), sizeof(CISOPriDesc::pad5)},
      {"active", prt, u8, offsetof(CMBRPrt, active)},
      {"start_head", prt, u8, offsetof(CMBRPrt, start_head)},
      {"start_cyl", prt, u16, offsetof(CMBRPrt, start_cyl)},
      {"type", prt, u8, offsetof(CMBRPrt, type)},
      {"end_head", prt, u8, offsetof(CMBRPrt, end_head)},
      {"end_cyl", prt, u16, offsetof(CMBRPrt, end_cyl)},
      {"offset", prt, u32, offsetof(CMBRPrt, offset)},
      {"size", prt, u32, offsetof(CMBRPrt, size)},
      {"code", mbr, u8, offsetof(CMasterBoot, code), sizeof(CMasterBoot::code)},
      {"media_id", mbr, u32, offsetof(CMasterBoot, media_id)},
      {"zero", mbr, u16, offsetof(CMasterBoot, zero)},
      {"p", mbr, prt, offsetof(CMasterBoot, p), 4},
      {"signature", mbr, u16, offsetof(CMasterBoot, signature)},
      {"next", ata_rep, ata_rep + 1, offsetof(CATARep, next)},
      {"num", ata_rep, i64, offsetof(CATARep, num)},
      {"type", ata_rep, i64, offsetof(CATARep, type)},
      {"base0", ata_rep, i64, offsetof(CATARep, base0)},
      {"base1", ata_rep, i64, offsetof(CATARep, base1)},
      {"unit", ata_rep, i64, offsetof(CATARep, unit)},
      {"irq", ata_rep, i64, offsetof(CATARep, irq)},
      {"next", entry, entry + 1, offsetof(CDirEntry, next)},
      {"parent", entry, entry + 1, offsetof(CDirEntry, parent)},
      {"sub", entry, entry + 1, offsetof(CDirEntry, sub)},
      {"full_name", entry, u8 + 1, offsetof(CDirEntry, full_name)},
      {"user_data", entry, i64, offsetof(CDirEntry, user_data)},
      {"user_data2", entry, i64, offsetof(CDirEntry, user_data2)},
      {"start", entry, FindType("U0", table), offsetof(CDirEntry, attr)},
      {"attr", entry, FindType("U16", table), offsetof(CDirEntry, attr)},
      {"name", entry, u8, offsetof(CDirEntry, name), CDIR_FILENAME_LEN},
      {"clus", entry, i64, offsetof(CDirEntry, clus)},
      {"size", entry, i64, offsetof(CDirEntry, size)},
      {"datetime", entry, FindType("CDate", table), offsetof(CDirEntry, datetime)},
      {"compressed_size", arc, i64, offsetof(CArcCompress, compressed_size)},
      {"expanded_size", arc, i64, offsetof(CArcCompress, expanded_size)},
      {"compression_type", arc, u8, offsetof(CArcCompress, compression_type)},
      {"body", arc, FindType("U0", table), sizeof(CArcCompress)},
      {"old_dv", context, drive + 1, offsetof(CDirContext, old_dv)},
      {"dv", context, drive + 1, offsetof(CDirContext, dv)},
      {"old_dir", context, u8 + 1, offsetof(CDirContext, old_dir)},
      {"mask", context, u8 + 1, offsetof(CDirContext, mask)},
      {"locked_flags", drive, i64, offsetof(CDrv, locked_flags)},
      {"dv_signature", drive, FindType("U32", table), offsetof(CDrv, dv_signature)},
      {"drv_let", drive, u8, offsetof(CDrv, drv_let)},
      {"pad", drive, u8, offsetof(CDrv, pad)},
      {"fs_type", drive, FindType("U16", table), offsetof(CDrv, fs_type)},
      {"drv_offset", drive, i64, offsetof(CDrv, drv_offset)},
      {"size", drive, i64, offsetof(CDrv, size)},
      {"prt_num", drive, i64, offsetof(CDrv, prt_num)},
      {"file_system_info_sect", drive, i64, offsetof(CDrv, file_system_info_sect)},
      {"fat1", drive, i64, offsetof(CDrv, fat1)},
      {"fat2", drive, i64, offsetof(CDrv, fat2)},
      {"root_clus", drive, i64, offsetof(CDrv, root_clus)},
      {"data_area", drive, i64, offsetof(CDrv, data_area)},
      {"spc", drive, i64, offsetof(CDrv, spc)},
      {"fat32_local_time_offset", drive, FindType("CDate", table), offsetof(CDrv, fat32_local_time_offset)},
      {"owning_task", drive, FindType("CTask", table) + 1, offsetof(CDrv, owning_task)},
      {"bd", drive, bd + 1, offsetof(CDrv, bd)},
      {"fis", drive, fis+1, offsetof(CDrv,fis)},
      {"fat_blk_dirty", drive, i64, offsetof(CDrv, fat_blk_dirty)},
      {"cur_fat_blk_num", drive, i64, offsetof(CDrv, cur_fat_blk_num)},
      {"cur_fat_blk", drive, FindType("U32", table) + 1, offsetof(CDrv, cur_fat_blk)},
      {"next_free", drive, free_lst+1, offsetof(CDrv,next_free)},
      {"last_free", drive, free_lst+1, offsetof(CDrv,last_free)},
      {"signature1", fis, u32, offsetof(CFAT32FileInfoSect,signature1)},
      {"unknown", fis, u8, offsetof(CFAT32FileInfoSect,unknown), sizeof(CFAT32FileInfoSect::unknown)},
      {"signature2", fis, u32, offsetof(CFAT32FileInfoSect,signature2)},
      {"free_clus", fis, u32, offsetof(CFAT32FileInfoSect,free_clus)},
      {"most_recently_alloced", fis, u32, offsetof(CFAT32FileInfoSect,most_recently_alloced)},
      {"reserved", fis, u8, offsetof(CFAT32FileInfoSect,reserved), sizeof(CFAT32FileInfoSect::reserved)},
      {"signature3", fis, u32, offsetof(CFAT32FileInfoSect,signature3)},
      {"next", free_lst, free_lst+1, offsetof(CFreeLst,next)},
      {"last", free_lst, free_lst+1, offsetof(CFreeLst,last)},
      {"start", free_lst, i64, offsetof(CFreeLst,start)},
      {"size", free_lst, i64, offsetof(CFreeLst,size)},
      {"lock_fwding", bd, bd + 1, offsetof(CBlkDev, lock_fwding)},
      {"locked_flags", bd, i64, offsetof(CBlkDev, locked_flags)},
      {"bd_signature", bd, FindType("U32", table), offsetof(CBlkDev, bd_signature)},
      {"type", bd, FindType("U32", table), offsetof(CBlkDev, type)},
      {"flags", bd, FindType("U32", table), offsetof(CBlkDev, flags)},
      {"first_drv_let", bd, u8, offsetof(CBlkDev, first_drv_let)},
      {"unit", bd, u8, offsetof(CBlkDev, unit)},
      {"pad", bd, u8, offsetof(CBlkDev, pad), 2},
      {"base0", bd, FindType("U32", table), offsetof(CBlkDev, base0)},
      {"base1", bd, FindType("U32", table), offsetof(CBlkDev, base1)},
      {"blk_size", bd, FindType("U32", table), offsetof(CBlkDev, blk_size)},
      {"drv_offset", bd, i64, offsetof(CBlkDev, drv_offset)},
      {"init_root_dir_blks", bd, i64, offsetof(CBlkDev, init_root_dir_blks)},
      {"max_blk", bd, i64, offsetof(CBlkDev, max_blk)},
      {"dev_id_record", bd, FindType("U16", table) + 1, offsetof(CBlkDev, dev_id_record)},
      {"RAM_dsk", bd, u8 + 1, offsetof(CBlkDev, RAM_dsk)},
      {"file_dsk_name", bd, u8 + 1, offsetof(CBlkDev, file_dsk_name)},
      {"file_dsk", bd, file + 1, offsetof(CBlkDev, file_dsk)},
      {"owning_task", bd, FindType("CTask", table) + 1, offsetof(CBlkDev, owning_task)},
      {"last_time", bd, FindType("F64", table), offsetof(CBlkDev, last_time)},
      {"max_reads", bd, FindType("U32", table), offsetof(CBlkDev, max_reads)},
      {"max_writes", bd, FindType("U32", table), offsetof(CBlkDev, max_writes)},
      {"flags", file, i64, offsetof(CFile, flags)},
      {"de", file, entry, offsetof(CFile, de)},
      {"dv", file, drive + 1, offsetof(CFile, dv)},
      {"fblk_num", file, i64, offsetof(CFile, fblk_num)},
      {"clus", file, i64, offsetof(CFile, clus)},
      {"file_clus_num", file, i64, offsetof(CFile, file_clus_num)},
      {"max_blk", file, i64, offsetof(CFile, max_blk)},
      {"clus_buf", file, u8 + 1, offsetof(CFile, clus_buf)},
      {"next_lru", cache, cache + 1, offsetof(CCacheBlk, next_lru)},
      {"last_lru", cache, cache + 1, offsetof(CCacheBlk, last_lru)},
      {"next_hash", cache, cache + 1, offsetof(CCacheBlk, next_hash)},
      {"last_hash", cache, cache + 1, offsetof(CCacheBlk, last_hash)},
      {"dv", cache, drive + 1, offsetof(CCacheBlk, dv)},
      {"blk", cache, i64, offsetof(CCacheBlk, blk)},
      {"body", cache, u8, offsetof(CCacheBlk, body), BLK_SIZE},
      {"blkdevs", glbls, bd + 1, offsetof(CBlkDevGlbls, blkdevs)},
      {"dft_iso_filename", glbls, u8 + 1, offsetof(CBlkDevGlbls, dft_iso_filename)},
      {"dft_iso_c_filename", glbls, u8 + 1, offsetof(CBlkDevGlbls, dft_iso_c_filename)},
      {"tmp_filename", glbls, u8 + 1, offsetof(CBlkDevGlbls, tmp_filename)},
      {"home_dir", glbls, u8 + 1, offsetof(CBlkDevGlbls, home_dir)},
      {"cache_base", glbls, cache + 1, offsetof(CBlkDevGlbls, cache_base)},
      {"cache_ctrl", glbls, cache + 1, offsetof(CBlkDevGlbls, cache_ctrl)},
      {"cache_hash_table", glbls, cache + 2, offsetof(CBlkDevGlbls, cache_hash_table)},
      {"cache_size", glbls, i64, offsetof(CBlkDevGlbls, cache_size)},
      {"read_cnt", glbls, i64, offsetof(CBlkDevGlbls, read_cnt)},
      {"write_cnt", glbls, i64, offsetof(CBlkDevGlbls, write_cnt)},
      {"drvs", glbls, drive + 1, offsetof(CBlkDevGlbls, drvs)},
      {"let_to_drv", glbls, drive + 1, offsetof(CBlkDevGlbls, let_to_drv), 32},
      {"mount_ide_auto_cnt", glbls, i64, offsetof(CBlkDevGlbls, mount_ide_auto_cnt)},
      {"ins_base0", glbls, i64, offsetof(CBlkDevGlbls, ins_base0)},
      {"ins_base1", glbls, i64, offsetof(CBlkDevGlbls, ins_base1)},
      {"boot_drv_let", glbls, u8, offsetof(CBlkDevGlbls, boot_drv_let)},
      {"first_hd_drv_let", glbls, u8, offsetof(CBlkDevGlbls, first_hd_drv_let)},
      {"first_dvd_drv_let", glbls, u8, offsetof(CBlkDevGlbls, first_dvd_drv_let)},
      {"dvd_boot_is_good", glbls, FindType("Bool", table), offsetof(CBlkDevGlbls, dvd_boot_is_good)},
      {"ins_unit", glbls, FindType("Bool", table), offsetof(CBlkDevGlbls, ins_unit)},
      {"pad", glbls, FindType("Bool", table), offsetof(CBlkDevGlbls, pad), 3},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *m = name ? MemberAdd(*member.record, name, *member.type, member.offset)
                   : nullptr;
    if (!m) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis =
          reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      m->dim.next = axis;
      m->dim.total_cnt = member.count;
      m->size = member.count * member.type->size;
    }
  }
  return CmpKernelGlobal(table, "blkdev", glbls, &blkdev) &&
         CmpKernelGlobal(table, "blkdev_text_attr", u8, blkdev_text_attr, 6) &&
         CmpKernelGlobal(table, "drv_text_attr", u8, drv_text_attr, 3);
}

static CHashClass *CmpExceptData(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CExcept", sizeof(CExcept));
  if (!cls)
    return nullptr;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  const struct
  {
    const char *name;
    CHashClass *type;
    size_t offset;
  } members[]{
      {"next", cls + 1, offsetof(CExcept, next)},
      {"last", cls + 1, offsetof(CExcept, last)},
      {"hndlr_catch", i64, offsetof(CExcept, hndlr_catch)},
      {"hndlr_untry", i64, offsetof(CExcept, hndlr_untry)},
      {"rsp", i64, offsetof(CExcept, rsp)},
      {"rbp", i64, offsetof(CExcept, rbp)},
      {"rflags", i64, offsetof(CExcept, rflags)},
      {"rsi", i64, offsetof(CExcept, rsi)},
      {"rdi", i64, offsetof(CExcept, rdi)},
      {"r10", i64, offsetof(CExcept, r10)},
      {"r11", i64, offsetof(CExcept, r11)},
      {"r12", i64, offsetof(CExcept, r12)},
      {"r13", i64, offsetof(CExcept, r13)},
      {"r14", i64, offsetof(CExcept, r14)},
      {"r15", i64, offsetof(CExcept, r15)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    if (!name || !MemberAdd(*cls, name, *member.type, member.offset)) {
      Free(name);
      return nullptr;
    }
  }
  return cls;
}

static CHashClass *CmpHeapData(CHashTable *table, CHashClass *task)
{
  auto *cls = CmpKernelClass(table, "CHeapCtrl", sizeof(CHeapCtrl));
  auto *unused = CmpKernelClass(table, "CMemUnused", sizeof(CMemUnused));
  auto *used = CmpKernelClass(table, "CMemUsed", sizeof(CMemUsed));
  auto *block = CmpKernelClass(table, "CMemBlk", sizeof(CMemBlk));
  auto *pool = CmpKernelClass(table, "CBlkPool", sizeof(CBlkPool));
  if (!cls || !unused || !used || !block || !pool)
    return nullptr;
  auto *heap = CurrentTask()->data_heap;
  auto *u32 = FindType("U32", table);
  auto *i64 = FindType("I64", table);
  auto *u0 = FindType("U0", table);
  static_assert(sizeof(CHeapCtrl) == 0x460 &&
                offsetof(CHeapCtrl, hc_signature) == 8 &&
                offsetof(CHeapCtrl, locked_flags) == 0x10 &&
                offsetof(CHeapCtrl, alloced_u8s) == 0x18 &&
                offsetof(CHeapCtrl, used_u8s) == 0x20 &&
                offsetof(CHeapCtrl, mem_task) == 0x28);
  const struct
  {
    const char *name;
    CHashClass *record;
    CHashClass *type;
    size_t offset;
    size_t count = 0;
  } members[]{
      // The non-debug heap layout retains zero-width reference members.
      {"hc", unused, u0, 0},
      {"caller1", unused, u0, 0},
      {"caller2", unused, u0, 0},
      {"next", unused, unused + 1, offsetof(CMemUnused, next)},
      {"size", unused, i64, offsetof(CMemUnused, size)},
      {"hc", used, cls + 1, offsetof(CMemUsed, hc)},
      {"caller1", used, u0, 8},
      {"caller2", used, u0, 8},
      {"next", used, u0, 8},
      {"last", used, u0, 8},
      {"size", used, i64, offsetof(CMemUsed, size)},
      {"start", used, u0, sizeof(CMemUsed)},
      {"next", block, block + 1, offsetof(CMemBlk, next)},
      {"last", block, block + 1, offsetof(CMemBlk, last)},
      {"mb_signature", block, u32, offsetof(CMemBlk, mb_signature)},
      {"pags", block, u32, offsetof(CMemBlk, pags)},
      {"locked_flags", pool, i64, offsetof(CBlkPool, locked_flags)},
      {"alloced_u8s", pool, i64, offsetof(CBlkPool, alloced_u8s)},
      {"used_u8s", pool, i64, offsetof(CBlkPool, used_u8s)},
      {"mem_free_lst", pool, block + 1, offsetof(CBlkPool, mem_free_lst)},
      {"mem_free_2meg_lst", pool, block + 1, offsetof(CBlkPool, mem_free_2meg_lst)},
      {"free_pag_hash", pool, block + 1, offsetof(CBlkPool, free_pag_hash), MEM_FREE_PAG_HASH_SIZE},
      {"free_pag_hash2", pool, block + 1, offsetof(CBlkPool, free_pag_hash2), 64 - MEM_PAG_BITS},
      {"bp", cls, pool + 1, offsetof(CHeapCtrl, bp)},
      {"hc_signature", cls, u32, offsetof(CHeapCtrl, hc_signature)},
      {"pad", cls, u32, offsetof(CHeapCtrl, pad)},
      {"locked_flags", cls, i64, offsetof(CHeapCtrl, locked_flags)},
      {"alloced_u8s", cls, i64, offsetof(CHeapCtrl, alloced_u8s)},
      {"used_u8s", cls, i64, offsetof(CHeapCtrl, used_u8s)},
      {"mem_task", cls, task + 1, offsetof(CHeapCtrl, mem_task)},
      {"next_mem_blk", cls, block + 1, offsetof(CHeapCtrl, next_mem_blk)},
      {"last_mem_blk", cls, block + 1, offsetof(CHeapCtrl, last_mem_blk)},
      {"last_mergable", cls, block + 1, offsetof(CHeapCtrl, last_mergable)},
      {"malloc_free_lst", cls, unused + 1, offsetof(CHeapCtrl, malloc_free_lst)},
      {"next_um", cls, used + 1, offsetof(CHeapCtrl, next_um)},
      {"last_um", cls, used + 1, offsetof(CHeapCtrl, last_um)},
      {"heap_hash", cls, unused + 1, offsetof(CHeapCtrl, heap_hash), MEM_HEAP_HASH_SIZE / sizeof(void *)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *entry = name ? MemberAdd(*member.record, name, *member.type, member.offset) : nullptr;
    if (!entry) {
      Free(name);
      return nullptr;
    }
    if (member.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return nullptr;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      entry->dim.next = axis;
      entry->dim.total_cnt = member.count;
      entry->size = member.count * member.type->size;
    }
  }
  if (!CmpKernelGlobal(table, "sys_code_bp", pool + 1, &SYS_CODE_BP) ||
      !CmpKernelGlobal(table, "sys_data_bp", pool + 1, &SYS_DATA_BP))
    return nullptr;
  return cls;
}

static CHashClass *CmpTaskStkData(CHashTable *table)
{
  auto *cls=CmpKernelClass(table,"CTaskStk",sizeof(CTaskStk));
  if (!cls)
    return nullptr;
  auto *i64=FindType("I64",table);
  const struct {
    const char *name;
    CHashClass *type;
    size_t offset;
  } fields[]{
      {"next_stk",cls+1,offsetof(CTaskStk,next_stk)},
      {"stk_size",i64,offsetof(CTaskStk,stk_size)},
      {"stk_ptr",i64,offsetof(CTaskStk,stk_ptr)},
      {"stk_base",FindType("U0",table),sizeof(CTaskStk)},
  };
  auto *heap=CurrentTask()->data_heap;
  for (const auto &field:fields) {
    auto *name=StrNew(field.name,heap);
    if (!name || !MemberAdd(*cls,name,*field.type,field.offset)) {
      Free(name);
      return nullptr;
    }
  }
  return cls;
}

static bool CmpTaskData(CHashTable *table, CHashClass *cls)
{
  auto *except = CmpExceptData(table);
  auto *stk = CmpTaskStkData(table);
  if (!except || !stk)
    return false;
  auto *hc = CmpHeapData(table, cls);
  if (!hc)
    return false;
  static_assert(offsetof(CTask, code_heap) == 0x20 &&
                offsetof(CTask, data_heap) == 0x28);
  auto *heap = CurrentTask()->data_heap;
  auto *u32 = FindType("U32", table);
  auto *i64 = FindType("I64", table);
  auto *u8 = FindType("U8", table);
  struct
  {
    const char *name;
    CHashClass *type;
    size_t offset;
    size_t count = 0;
  } members[]{
      {"addr", cls + 1, offsetof(CTask, addr)},
      {"task_signature", u32, offsetof(CTask, task_signature)},
      {"win_inhibit", u32, offsetof(CTask, win_inhibit)},
      {"pix_left", i64, offsetof(CTask, pix_left)},
      {"pix_top", i64, offsetof(CTask, pix_top)},
      {"pix_right", i64, offsetof(CTask, pix_right)},
      {"pix_bottom", i64, offsetof(CTask, pix_bottom)},
      {"pix_width", i64, offsetof(CTask, pix_width)},
      {"pix_height", i64, offsetof(CTask, pix_height)},
      {"rand_seed", i64, offsetof(CTask, rand_seed)},
      {"win_z_num", FindType("U16", table), offsetof(CTask, win_z_num)},
      {"scroll_x", i64, offsetof(CTask, scroll_x)},
      {"scroll_y", i64, offsetof(CTask, scroll_y)},
      {"scroll_z", i64, offsetof(CTask, scroll_z)},
      {"wake_jiffy", i64, offsetof(CTask, wake_jiffy)},
      {"task_flags", u32, offsetof(CTask, task_flags)},
      {"display_flags", u32, offsetof(CTask, display_flags)},
      {"code_heap", hc + 1, offsetof(CTask, code_heap)},
      {"data_heap", hc + 1, offsetof(CTask, data_heap)},
      {"text_attr", u8, offsetof(CTask, text_attr)},
      {"border_attr", u8, offsetof(CTask, border_attr)},
      {"border_src", u8, offsetof(CTask, border_src)},
      {"title_src", u8, offsetof(CTask, title_src)},
      {"task_title", u8, offsetof(CTask, task_title),
       sizeof(CTask::task_title)},
      {"song_task", cls + 1, offsetof(CTask, song_task)},
      {"animate_task", cls + 1, offsetof(CTask, animate_task)},
      {"put_doc", FindType("CDoc", table) + 1, offsetof(CTask, put_doc)},
      {"display_doc", FindType("CDoc", table) + 1,
       offsetof(CTask, display_doc)},
      {"border_doc", FindType("CDoc", table) + 1, offsetof(CTask, border_doc)},
      {"win_left", i64, offsetof(CTask, win_left)},
      {"win_right", i64, offsetof(CTask, win_right)},
      {"win_top", i64, offsetof(CTask, win_top)},
      {"win_bottom", i64, offsetof(CTask, win_bottom)},
      {"win_width", i64, offsetof(CTask, win_width)},
      {"win_height", i64, offsetof(CTask, win_height)},
      {"cur_dir", u8 + 1, offsetof(CTask, cur_dir)},
      {"cur_dv", FindType("CDrv", table) + 1, offsetof(CTask, cur_dv)},
      {"hash_table", FindType("CHashTable", table) + 1, offsetof(CTask, hash_table)},
      {"parent_task", cls + 1, offsetof(CTask, parent_task)},
      {"next_task", cls + 1, offsetof(CTask, next_task)},
      {"last_task", cls + 1, offsetof(CTask, last_task)},
      {"next_child_task", cls + 1, offsetof(CTask, next_child_task)},
      {"last_child_task", cls + 1, offsetof(CTask, last_child_task)},
      {"swap_cnter", i64, offsetof(CTask, swap_cnter)},
      {"stk", stk + 1, offsetof(CTask, stk)},
      {"next_except", except + 1, offsetof(CTask, next_except)},
      {"last_except", except + 1, offsetof(CTask, last_except)},
      {"except_rbp", i64, offsetof(CTask, except_rbp)},
      {"except_ch", i64, offsetof(CTask, except_ch)},
      {"except_callers", u8 + 1, offsetof(CTask, except_callers),
       sizeof(CTask::except_callers) / sizeof(uint8_t *)},
      {"catch_except", FindType("Bool", table), offsetof(CTask, catch_except)},
      {"task_num", i64, offsetof(CTask, task_num)},
      {"user_data", i64, offsetof(CTask, user_data)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *entry =
        name ? MemberAdd(*cls, name, *member.type, member.offset) : nullptr;
    if (!entry) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis =
          reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      entry->dim.next = axis;
      entry->dim.total_cnt = member.count;
      entry->size = member.count * member.type->size;
    }
  }
  return CmpKernelGlobal(table, "adam_task", cls + 1, &adam_task) &&
         CmpKernelGlobal(table, "sys_winmgr_task", cls + 1, &sys_winmgr_task) &&
         CmpKernelGlobal(table, "sys_focus_task", cls + 1, &sys_focus_task) &&
         CmpKernelGlobal(table, "sys_task_being_scrn_updated", cls + 1,
                         &sys_task_being_scrn_updated) &&
         CmpKernelFunctionPointer(table,"fp_update_ctrls",*FindType("U0",table),
                                  "task",cls+1) &&
         CmpKernelFunctionPointer(table,"fp_set_std_palette",*FindType("U0",table)) &&
         CmpJobData(table, cls);
}

static bool CmpDbgData(CHashTable *table, CHashClass *task)
{
  auto *cache=CmpKernelClass(table,"CFunSegCache",sizeof(CFunSegCache));
  auto *crash=CmpKernelClass(table,"CMPCrash",sizeof(CMPCrash));
  auto *glbls=CmpKernelClass(table,"CDbgGlbls",sizeof(CDbgGlbls));
  auto *bpt=CmpKernelClass(table,"CBpt",sizeof(CBpt));
  if (!cache || !crash || !glbls || !bpt)
    return false;
  auto *i64=FindType("I64",table),*u8=FindType("U8",table);
  auto *f64=FindType("F64",table),*boolean=FindType("Bool",table);
  const struct {
    CHashClass *record;
    const char *name;
    CHashClass *type;
    size_t offset;
  } fields[]{
      {cache,"base",i64,offsetof(CFunSegCache,base)},
      {cache,"limit",i64,offsetof(CFunSegCache,limit)},
      {cache,"time_stamp",f64,offsetof(CFunSegCache,time_stamp)},
      {crash,"cpu_num",i64,offsetof(CMPCrash,cpu_num)},
      {crash,"task",task+1,offsetof(CMPCrash,task)},
      {crash,"rip",i64,offsetof(CMPCrash,rip)},
      {crash,"msg",u8+1,offsetof(CMPCrash,msg)},
      {crash,"msg_num",i64,offsetof(CMPCrash,msg_num)},
      {glbls,"focus_task",task+1,offsetof(CDbgGlbls,focus_task)},
      {glbls,"msg",u8+1,offsetof(CDbgGlbls,msg)},
      {glbls,"msg_num",i64,offsetof(CDbgGlbls,msg_num)},
      {glbls,"mp_crash",crash+1,offsetof(CDbgGlbls,mp_crash)},
      {glbls,"int_fault_code",u8+1,offsetof(CDbgGlbls,int_fault_code)},
      {glbls,"fix_file_line",u8+1,offsetof(CDbgGlbls,fix_file_line)},
      {glbls,"fun_seg_cache",cache+1,offsetof(CDbgGlbls,fun_seg_cache)},
      {glbls,"fun_seg_cache_index",i64,offsetof(CDbgGlbls,fun_seg_cache_index)},
      {glbls,"panic",boolean,offsetof(CDbgGlbls,panic)},
      {bpt,"next",bpt+1,offsetof(CBpt,next)},
      {bpt,"addr",u8+1,offsetof(CBpt,addr)},
      {bpt,"val",u8,offsetof(CBpt,val)},
      {task,"bpt_lst",bpt+1,offsetof(CTask,bpt_lst)},
  };
  auto *heap=CurrentTask()->data_heap;
  for (const auto &field:fields) {
    auto *name=StrNew(field.name,heap);
    if (!name || !MemberAdd(*field.record,name,*field.type,field.offset)) {
      Free(name);
      return false;
    }
  }
  // HolyC declares one character followed by the record's reserved bytes.
  auto *name=StrNew("str",heap);
  auto *str=name?MemberAdd(*cache,name,*u8,offsetof(CFunSegCache,str)):nullptr;
  if (!str) {
    Free(name);
    return false;
  }
  auto *dim=reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim),heap));
  if (!dim)
    return false;
  dim->cnt=dim->total_cnt=1;
  str->dim.next=dim;
  str->dim.total_cnt=str->size=1;
  return CmpKernelGlobal(table,"dbg",glbls,
                         reinterpret_cast<void *>(CmpSysExport("dbg")));
}

static bool CmpKbdData(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CKbdStateGlbls", sizeof(CKbdStateGlbls));
  if (!cls)
    return false;
  auto *i64 = FindType("I64", table);
  auto *u32 = FindType("U32", table);
  auto *boolean = FindType("Bool", table);
  const CKernelMember members[]{
      {"scan_code", i64, offsetof(CKbdStateGlbls, scan_code)},
      {"last_down_scan_code", i64,
       offsetof(CKbdStateGlbls, last_down_scan_code)},
      {"cnt", i64, offsetof(CKbdStateGlbls, cnt)},
      {"timestamp", i64, offsetof(CKbdStateGlbls, timestamp)},
      {"new_key_timestamp", i64, offsetof(CKbdStateGlbls, new_key_timestamp)},
      {"fifo", FindType("CFifoU8", table) + 1, offsetof(CKbdStateGlbls, fifo)},
      {"fifo2", FindType("CFifoU8", table) + 1,
       offsetof(CKbdStateGlbls, fifo2)},
      {"scan_code_fifo", FindType("CFifoI64", table) + 1,
       offsetof(CKbdStateGlbls, scan_code_fifo)},
      {"down_bitmap", u32, offsetof(CKbdStateGlbls, down_bitmap), 8},
      {"down_bitmap2", u32, offsetof(CKbdStateGlbls, down_bitmap2), 8},
      {"rst", boolean, offsetof(CKbdStateGlbls, rst)},
      {"irqs_working", boolean, offsetof(CKbdStateGlbls, irqs_working)},
  };
  return CmpKernelMembers(*cls, members) &&
         CmpKernelGlobal(table, "kbd", cls, &kbd);
}

static bool CmpSemaData(CHashTable *table)
{
  auto *sema = CmpKernelClass(table, "CSema", sizeof(CSema));
  auto *boolean = FindType("Bool", table);
  auto *heap = CurrentTask()->data_heap;
  auto *val = StrNew("val", heap);
  if (!sema || !val || !MemberAdd(*sema, val, *boolean, 0)) {
    Free(val);
    return false;
  }
  auto *name = StrNew("pad", heap);
  auto *pad = name ? MemberAdd(*sema, name, *boolean, 1) : nullptr;
  if (!pad) {
    Free(name);
    return false;
  }
  auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
  if (!axis)
    return false;
  axis->cnt = sizeof(CSema) - 1;
  axis->total_cnt = 1;
  pad->dim.next = axis;
  pad->dim.total_cnt = pad->size = axis->cnt;
  auto *shared = reinterpret_cast<void *>(CmpSysExport("sys_semas"));
  return shared &&
      CmpKernelGlobal(table, "sys_semas", sema, shared, SEMA_SEMAS_NUM);
}

static bool CmpKeyDevData(CHashTable *table)
{
  static_assert(offsetof(CKeyDevGlbls, fp_ctrl_alt_cbs) == 48);
  auto *entry = CmpKernelClass(table, "CKeyDevEntry", sizeof(CKeyDevEntry));
  auto *glbls = CmpKernelClass(table, "CKeyDevGlbls", sizeof(CKeyDevGlbls));
  if (!entry || !glbls)
    return false;
  auto *i64 = FindType("I64", table), *u8 = FindType("U8", table);
  auto *boolean = FindType("Bool", table);
  const CKernelMember entry_fields[]{
    {"next",entry+1,offsetof(CKeyDevEntry,next)},
    {"last",entry+1,offsetof(CKeyDevEntry,last)},
    {"priority",i64,offsetof(CKeyDevEntry,priority)},
    {"flags",i64,offsetof(CKeyDevEntry,flags)},
  };
  const CKernelMember head[]{
    {"put_key_head",entry,offsetof(CKeyDevGlbls,put_key_head)},
  };
  const CKernelMember state_fields[]{
    {"ctrl_alt_in_irq_flags",i64,offsetof(CKeyDevGlbls,ctrl_alt_in_irq_flags)},
    {"ctrl_alt_ret_addr",i64+2,offsetof(CKeyDevGlbls,ctrl_alt_ret_addr)},
    {"ctrl_alt_no_shift_descs",u8+2,offsetof(CKeyDevGlbls,ctrl_alt_no_shift_descs)},
    {"ctrl_alt_shift_descs",u8+2,offsetof(CKeyDevGlbls,ctrl_alt_shift_descs)},
    {"desc",u8,offsetof(CKeyDevGlbls,desc),sizeof(CKeyDevGlbls::desc)},
    {"hndlr",u8+1,offsetof(CKeyDevGlbls,hndlr)},
  };
  const char *kn[]{"ch", "sc"}, *sn[]{"st"}, *cn[]{"sc"};
  CHashClass *kt[]{i64, i64}, *st[]{u8 + 1}, *ct[]{i64};
  return CmpKernelMembers(*entry,entry_fields) &&
         CmpKernelCallback(table, *entry, "put_key", offsetof(CKeyDevEntry, put_key),
                           *boolean, 2, kn, kt) &&
         CmpKernelCallback(table, *entry, "put_s", offsetof(CKeyDevEntry, put_s),
                           *boolean, 1, sn, st) &&
         CmpKernelMembers(*glbls,head) &&
         CmpKernelCallback(table, *glbls, "fp_ctrl_alt_cbs",
                           offsetof(CKeyDevGlbls, fp_ctrl_alt_cbs),
                           *FindType("U0", table), 1, cn, ct, false, 2) &&
         CmpKernelMembers(*glbls,state_fields) &&
         CmpKernelGlobal(table, "keydev", glbls,
                         reinterpret_cast<void *>(CmpSysExport("keydev")));
}

bool CmpKernelRecords(CHashTable *table, CHashClass *task)
{
  return CmpMemberData(table) && CmpRuntimeData(table) &&
         CmpComplexData(table) && CmpQueData(table) && CmpFifoData(table) && CmpDateData(table) &&
         CmpBinData(table) && CmpKernelBootData(table) &&
         CmpArcData(table) && CmpDirData(table) &&
         CmpDocData(table, *task) && CmpDolDocGlobals(table) && CmpTaskData(table, task) &&
         CmpDbgData(table, task) &&
         CmpSemaData(table) && CmpKbdData(table) && CmpKeyDevData(table);
}
