#include "CompilerB.hpp"
#include "../Kernel/KCfg.hpp"

extern "C" int64_t PrsKeyWordCpp(const CCmpCtrl &cc)
{
  return PrsKeyWord(cc);
}

CMemberLst *MemberAdd(CHashClass &owner, const char *name, CHashClass &cls,
                      int64_t offset, CCmpState *state, bool first_local)
{
  auto *s = reinterpret_cast<const uint8_t *>(name);
  auto repeatable = [&] {
    return !StrCmpCpp(s, reinterpret_cast<const uint8_t *>("pad")) ||
           !StrCmpCpp(s, reinterpret_cast<const uint8_t *>("reserved")) ||
           !StrCmpCpp(s, reinterpret_cast<const uint8_t *>("_anon_"));
  };
  if (state && MemberFind(name, &owner) && !repeatable()) {
    state->parse_error = "Duplicate member at ";
    return nullptr;
  }
  auto **link = &owner.member_lst_and_root;
  while (*link) {
    auto cmp = StrCmpCpp(reinterpret_cast<const uint8_t *>((*link)->str), s);
    if (!cmp && !state && !repeatable())
      return nullptr;
    link = cmp <= 0 ? &(*link)->left : &(*link)->right;
  }
  auto *member = reinterpret_cast<CMemberLst *>(
      CAlloc(sizeof(CMemberLst), CurrentTask()->data_heap));
  if (!member)
    return nullptr;
  member->str = name;
  member->member_class = &cls;
  if (first_local) {
    member->member_class_base = &cls - cls.ptr_stars_cnt;
    auto base = reinterpret_cast<uintptr_t>(member->member_class_base);
    auto **slot = &owner.member_class_base_root;
    while (*slot) {
      auto prior = reinterpret_cast<uintptr_t>((*slot)->member_class_base);
      if (base == prior)
        break;
      slot =
          base < prior ? &(*slot)->left_class_base : &(*slot)->right_class_base;
    }
    if (!*slot)
      *slot = member;
    else if (state && (state->cc.opts&OPTF_WARN_DUP_TYPES))
      LexWarn(state->cc, "Duplicate type at ");
  }
  member->size = cls.size;
  member->dim.cnt = member->dim.total_cnt = 1;
  member->offset = offset;
  ++owner.member_cnt;
  *link = member;
  // The empty tail's next link is the root slot assigned above.
  if (owner.last_in_member_lst &&
      owner.last_in_member_lst !=
          reinterpret_cast<CMemberLst *>(&owner.member_lst_and_root))
    owner.last_in_member_lst->next = member;
  owner.last_in_member_lst = member;
  return member;
}

CHashClass *PrsClass(const CCmpCtrl &cc)
{
  if (cc.token != TK_IDENT || !cc.hash_entry ||
      !(cc.hash_entry->type & (HTT_CLASS | HTT_INTERNAL_TYPE)))
    return nullptr;
  auto *cls = reinterpret_cast<CHashClass *>(cc.hash_entry);
  auto type = static_cast<CRawType>(cls->raw_type);
  return TypeSize(type) || IsVoid(type) ? cls : nullptr;
}

CHashClass *PrsStars(CCmpCtrl &cc, CHashClass *cls)
{
  for (; cc.token == '*'; Lex(cc)) {
    if (cls->ptr_stars_cnt == PTR_STARS_NUM)
      return nullptr;
    ++cls;
  }
  return cc.token == TK_ERROR ? nullptr : cls;
}

CHashClass *PrsClassNew()
{
  auto *cls = reinterpret_cast<CHashClass *>(CAlloc(
      sizeof(CHashClass) * (PTR_STARS_NUM + 1), CurrentTask()->code_heap));
  if (!cls)
    return nullptr;
  for (unsigned stars = 0; stars <= PTR_STARS_NUM; ++stars) {
    auto &type = cls[stars];
    type.sym.hash.type = HTT_CLASS;
    type.raw_type = RT_I64;
    type.size = sizeof(uint8_t *);
    type.ptr_stars_cnt = stars;
  }
  cls->last_in_member_lst =
      reinterpret_cast<CMemberLst *>(&cls->member_lst_and_root);
  cls->size = 0;
  return cls;
}

CHashFun *PrsFunNew()
{
  auto *fun = reinterpret_cast<CHashFun *>(
      CAlloc(sizeof(CHashFun) * (PTR_STARS_NUM + 1), CurrentTask()->code_heap));
  if (!fun)
    return nullptr;
  for (unsigned stars = 0; stars <= PTR_STARS_NUM; ++stars) {
    auto &type = fun[stars].cls;
    type.sym.hash.type = HTT_FUN;
    type.raw_type = RT_I64;
    type.size = sizeof(uint8_t *);
    type.ptr_stars_cnt = stars;
  }
  fun->cls.last_in_member_lst =
      reinterpret_cast<CMemberLst *>(&fun->cls.member_lst_and_root);
  fun->cls.size = 0;
  return fun;
}

CFloatConsts::~CFloatConsts()
{
  for (auto *block=first.next;block;) {
    auto *next=block->next;
    Free(block);
    block=next;
  }
}

size_t COCFloatConstFind(CFloatConsts &pool,uint64_t bits,bool add)
{
  size_t index=0;
  for (auto *block=&pool.first;block;block=block->next)
    for (size_t i=0;i<CM_CONSTS_NUM && index<pool.count;i++,index++)
      if (block->bits[i]==bits)
        return index;
  if (!add)
    return SIZE_MAX;

  const auto slot=pool.count%CM_CONSTS_NUM;
  if (!slot && pool.count) {
    auto *next=reinterpret_cast<CFloatConsts::Block *>(
        MAlloc(sizeof(CFloatConsts::Block),CurrentTask()->data_heap));
    if (!next)
      return SIZE_MAX;
    next->next=nullptr;
    pool.last->next=next;
    pool.last=next;
  }
  pool.last->bits[slot]=bits;
  return pool.count++;
}

void COCFloatConstsCopy(uint8_t *dst,const CFloatConsts &pool)
{
  size_t remaining=pool.count;
  for (auto *block=&pool.first;remaining;block=block->next) {
    const auto count=remaining<CM_CONSTS_NUM ? remaining : CM_CONSTS_NUM;
    const auto bytes=count*sizeof(block->bits[0]);
    MemCpy(dst,block->bits,bytes);
    dst+=bytes;
    remaining-=count;
  }
}

// The statement stream links only its own nodes. Operand trees share the same
// storage and use their indices even when the array grows.
CCodeCtrl::~CCodeCtrl()
{
  if (has_misc_data || asm_first)
    for (uint32_t i = 0; i < used; ++i) {
      if (code[i].code == IC_STR_CONST)
        Free(reinterpret_cast<void *>(code[i].data));
      else if (code[i].code == IC_ASM)
        AsmDel(reinterpret_cast<CAsm *>(code[i].data));
      else if (code[i].code == IC_SWITCH || code[i].code == IC_NOBOUND_SWITCH)
        Free(reinterpret_cast<void *>(code[i].data));
    }
  while (labels) {
    auto *label = labels;
    labels = label->next;
    Free(label->name);
    Free(label);
  }
  while (array_dims) {
    auto *shape = array_dims;
    array_dims = shape->next;
    LinkedLstDelCpp(shape->dim.next);
    Free(shape);
  }
  while (cast_funs) {
    auto *fun = cast_funs;
    cast_funs = fun->next;
    HashDel(fun);
  }
  Free(code);
}

uint32_t ICLine(const CCmpCtrl *cc)
{
  return cc && cc->last_line_num > 0 && uint64_t(cc->last_line_num) <= UINT32_MAX
      ? cc->last_line_num : 0;
}

uint32_t CCodeCtrl::Add(const CIntermediateCode &entry)
{
  if (failed)
    return NO_IC;
  if (used == capacity) {
    uint32_t count = capacity ? capacity * 2 : 32;
    auto *next = count > capacity ? MAlloc(size_t{count} * sizeof(entry),
                                           CurrentTask()->data_heap)
                                  : nullptr;
    if (!next) {
      failed = true;
      return NO_IC;
    }
    if (used)
      MemCpy(next, code, used * sizeof(entry));
    Free(code);
    code = reinterpret_cast<CIntermediateCode *>(next);
    capacity = count;
  }
  code[used] = entry;
  code[used].line_num = ICLine(cmp);
  if (cmp && cmp->pass_trace) {
    code[used].trace=true;
    trace_present=true;
    cmp->flags|=CCF_PASS_TRACE_PRESENT;
  }
  if (lock_cnt) {
    auto &node = code[used];
    if (IC_BTS <= node.code && node.code <= IC_BTC)
      node.code = static_cast<CICode>(node.code - IC_BTS + IC_LBTS);
    node.locked = ICIsCompoundAssign(node.code) ||
                  (IC__PP <= node.code && node.code <= IC_MM_);
  }
  return used++;
}

void CCodeCtrl::Append(uint32_t index)
{
  if (index == NO_IC)
    return;
  if (code[index].code == IC_LABEL)
    code[index].line_num = ICLine(cmp);
  if (last == NO_IC)
    first = index;
  else
    code[last].next = index;
  last = index;
}

void CCodeCtrl::Append(CICode op, uint32_t left, uint32_t right)
{
  Append(Add({0, left, right, op, RT_U0, false, false, false}));
}

uint32_t CCodeCtrl::LabelNew(uint32_t use_cnt)
{
  // IC_LABEL holds the use count until the layout passes set its address.
  return Add({use_cnt, NO_IC, NO_IC, IC_LABEL, RT_U0, false, false, false});
}

CCodeLabel *CCodeCtrl::GoToLabelFind(const char *name, bool create)
{
  for (auto *label = labels; label; label = label->next)
    if (!StrCmpCpp(reinterpret_cast<const uint8_t *>(label->name),
                   reinterpret_cast<const uint8_t *>(name)))
      return label;
  if (!create)
    return nullptr;

  auto *heap = CurrentTask()->data_heap;
  auto *label =
      reinterpret_cast<CCodeLabel *>(MAlloc(sizeof(CCodeLabel), heap));
  auto *str = label ? StrNew(name, heap) : nullptr;
  auto index = str ? LabelNew() : NO_IC;
  if (index == NO_IC) {
    Free(str);
    Free(label);
    return nullptr;
  }
  *label = {labels, str, index, false};
  labels = label;
  return label;
}

bool CCodeCtrl::GoToLabelsDefined() const
{
  for (auto *label = labels; label; label = label->next)
    if (!label->defined)
      return false;
  return true;
}

void CCodeCtrl::WarnUnusedLabels() const
{
  // COCDel checks the final use counts. Layout reuses IC_LABEL.data for
  // addresses, so issue the warnings before that field changes meaning.
  if (cmp)
    for (auto *label=labels;label;label=label->next)
      if (label->defined && !code[label->ic].data) {
        const uint64_t name=reinterpret_cast<uintptr_t>(label->name);
        PrintWarnCpp("Unused label %s\n",1,&name,nullptr);
        LexWarn(*cmp,"Unused label at ");
      }
}

CArrayDim *CCodeCtrl::ArrayDimNew()
{
  auto *shape = reinterpret_cast<CCodeArrayDim *>(
      CAlloc(sizeof(CCodeArrayDim), CurrentTask()->data_heap));
  if (!shape)
    return nullptr;
  shape->next = array_dims;
  array_dims = shape;
  return &shape->dim;
}

CHashFun *CCodeCtrl::TakeCastFun(CPrsDeclarator &decl)
{
  auto *cast = decl.TakeFun();
  if (auto *fun = FunPtrBase(cast)) {
    auto &entry = fun->cls.sym.hash;
    entry.next = cast_funs;
    cast_funs = &entry;
  }
  return cast;
}

uint32_t CCodeCtrl::LValue(uint32_t address, CHashClass &cls,
                           const CArrayDim *dim, const CHashFun *fun_ptr)
{
  if (address == NO_IC || (dim && cls.ptr_stars_cnt == PTR_STARS_NUM))
    return NO_IC;
  if (dim)
    return Add({0, address, NO_IC, IC_HOLYC_TYPECAST, RT_I64, false, false,
                true, NO_IC, &cls + 1, dim, fun_ptr});
  // The class remains available for member selection and array stride.
  return Add({0, address, NO_IC, IC_DEREF, ClassValueType(cls), false, false,
              true, NO_IC, &cls, nullptr, fun_ptr});
}

uint32_t CCodeCtrl::LocalLValue(const CMemberLst &member)
{
  bool fixed = member.flags & MLF_STATIC;
  if (fixed && !member.static_data)
    return NO_IC;
  auto address = fixed
                   ? Add({reinterpret_cast<uintptr_t>(member.static_data), NO_IC,
                          NO_IC, IC_DATA_ADDR, RT_I64, false, false, true})
                   : Add({static_cast<uint64_t>(member.offset), NO_IC, NO_IC,
                          IC_RBP, RT_I64, false, false, true});
  return LValue(address, *member.member_class, member.dim.next,
                FunPtrBase(member.fun_ptr));
}

static bool SizeFunction(CCodeOut &out,CCodeCtrl &coc,uint32_t root,
                         CRawType type,const CHashFun *fun,int frame_init,uint64_t mask,
                         CICTraceSpan *spans,unsigned first_pass=7)
{
  constexpr uint64_t layout_passes=0x380;
  CTraceImage image;
  for (unsigned pass=0;;pass++) {
    const unsigned stage=first_pass+pass<9 ? first_pass+pass : 9;
    const bool tracing=mask&(uint64_t{1}<<stage);
    out.SetTraceSpans(tracing ? spans : nullptr,tracing && spans ? &image : nullptr);
    if (tracing)
      coc.cmp->pass=stage;
    out.size=0;
    if (!EmitFunction(out,coc,root,type,fun,frame_init) || out.failed ||
        out.size>INT32_MAX) {
      out.SetTraceSpans(nullptr);
      return false;
    }
    if (tracing)
      COCTraceCode(stage,spans,out.TraceCount(),image.Data());
    // Each round preserves earlier selections and assembly offsets.
    if (pass==32)
      break;
    const bool changed=OptPass789A(coc.code,coc.Count());
    if (!changed && !((mask&layout_passes)>>(stage+1)))
      break;
  }
  out.SetTraceSpans(nullptr);
  return true;
}

struct CTraceSpans
{
  CICTraceSpan *items=nullptr;
  ~CTraceSpans() {if (items) Free(items);}
};

uint8_t *COCCompile(CCodeCtrl &coc, uint32_t root, CRawType type,
                    CHashFun *fun, CAOT *aot, size_t *bytes)
{
  if (coc.failed || !coc.GoToLabelsDefined())
    return nullptr;
  auto *cc=coc.cmp;
  if (cc)
    cc->flags=(cc->flags&~CCF_PASS_TRACE_PRESENT) |
              (coc.trace_present ? CCF_PASS_TRACE_PRESENT : 0);
  const uint64_t mask=coc.trace_present ? cc->saved_pass_trace : 0;
  const auto trace_pass=[&](unsigned pass) {
    if (mask&(uint64_t{1}<<pass)) {
      cc->pass=pass;
      COCTracePass(coc,pass);
    }
  };
  trace_pass(0);
  OptPass01(coc.code,coc.Count());
  OptLabelLinks(coc.code,coc.first);
  trace_pass(1);
  OptPass02(coc.code,coc.Count());
  trace_pass(2);
  const bool no_reg_var = GetOptionCpp(OPTf_NO_REG_VAR);
  COptRegPlan locals;
  if (fun) {
    OptPass3(coc.code,coc.Count(),*fun,locals,no_reg_var);
    if (coc.cmp)
      for (unsigned i=0;i<locals.count;i++)
        if (locals.regs[i].automatic && locals.regs[i].m->size<8)
          NarrowRegWarning(*coc.cmp,*locals.regs[i].m,*fun);
  }
  OptLabelUses(coc.code,coc.Count());
  if (coc.asm_first)
    AsmLabelUses(*coc.asm_first);
  trace_pass(3);
  OptPass4(coc);
  coc.WarnUnusedLabels();
  trace_pass(4);
  OptPass5(coc.code,coc.Count());
  trace_pass(5);
  OptPass6(coc.code,coc.Count(),fun,no_reg_var);
  trace_pass(6);
  for (uint32_t i=0;i<coc.Count();i++) {
    coc.code[i].branch_end=0;
    coc.code[i].short_branch=false;
    coc.code[i].elide_branch=false;
    if (coc.code[i].code==IC_LABEL)
      coc.code[i].data=UINT64_MAX;
  }
  CTraceSpans trace;
  if (mask&0x780)
    trace.items=reinterpret_cast<CICTraceSpan *>(
        MAlloc((size_t(coc.Count())+1)*sizeof(CICTraceSpan),CurrentTask()->data_heap));
  // Keep sizing and emission on the same compile-time setting.
  const int frame_init=fun && sys_var_init_flag ? sys_var_init_val : -1;
  CFloatConsts float_consts;
  const bool use_imm64=aot && GetOptionCpp(OPTf_USE_IMM64);
  CCodeOut size(nullptr,aot,locals,float_consts,use_imm64);
  if (!SizeFunction(size,coc,root,type,fun,frame_init,mask,trace.items))
    return nullptr;
  const auto reserved_code=size.size;
  auto total_size=reserved_code;
  const bool resize=!aot && size.needs_jit_layout;
  const auto misc_count=coc.has_misc_data ? coc.Count() : 0;
  if (!COCMiscLayout(coc.code,misc_count,total_size,resize && coc.asm_first))
    return nullptr;
  auto float_start=total_size;
  if (float_consts.count>(INT32_MAX-total_size)/sizeof(uint64_t))
    return nullptr;
  total_size+=float_consts.count*sizeof(uint64_t);
  auto *result = MAlloc(total_size, CurrentTask()->code_heap);
  if (!result)
    return nullptr;
  const auto reserved_size=total_size;
  if (resize) {
    // The allocation bounds determine which JIT addresses fit in 32 bits.
    size.JitRange(result,reserved_size);
    if (!SizeFunction(size,coc,root,type,fun,frame_init,mask,trace.items,9) ||
        size.size>reserved_code) {
      Free(result);
      return nullptr;
    }
    auto end=size.size;
    if (!COCMiscLayout(coc.code,misc_count,end,false) || end>float_start) {
      Free(result);
      return nullptr;
    }
    total_size-=float_start-end;
    float_start=end;
  }
  if (coc.asm_first)
    AsmLabelsLayout(*coc.asm_first);
  CDbgInfo *dbg_info = nullptr;
  const uint32_t base = aot ? aot->size : reinterpret_cast<uintptr_t>(result);
  if (fun && coc.min_line) {
    const CDbgInfo info{coc.min_line, coc.max_line, {}};
    dbg_info = reinterpret_cast<CDbgInfo *>(CAlloc(info.Size(), CurrentTask()->data_heap));
    if (!dbg_info) {
      Free(result);
      return nullptr;
    }
    dbg_info->min_line = info.min_line;
    dbg_info->max_line = info.max_line;
    auto *lines = reinterpret_cast<uint32_t *>(
        reinterpret_cast<uint8_t *>(dbg_info) + offsetof(CDbgInfo, body));
    lines[0] = base;
    lines[info.max_line - info.min_line + size_t{1}] = base + total_size;
  }
  CCodeOut out(result,aot,locals,float_consts,use_imm64,float_start);
  constexpr uint64_t final_pass=uint64_t{1}<<10;
  if (mask&final_pass) {
    cc->pass=10;
    out.SetTraceSpans(trace.items);
  }
  out.JitRange(result,reserved_size);
  if (dbg_info)
    out.SourceMap(*dbg_info,base);
  if (!EmitFunction(out,coc,root,type,fun,frame_init) || out.failed ||
      out.size!=size.size ||
      (coc.asm_first && !AsmPublish(*coc.asm_first, result))) {
    Free(dbg_info);
    Free(result);
    return nullptr;
  }
  if (!COCMiscEmit(coc.code,misc_count,result,aot)) {
    Free(dbg_info);
    Free(result);
    return nullptr;
  }
  if (dbg_info)
    fun->cls.sym.dbg_info = dbg_info;
  COCFloatConstsCopy(result+float_start,float_consts);
  if (mask&final_pass)
    COCTraceCode(10,trace.items,out.TraceCount(),result);
  if (cc && (cc->opts&OPTF_TRACE))
    TraceCode(result,total_size);
  if (cc) {
    cc->pass=10;
    cc->saved_pass_trace=cc->pass_trace;
  }
  if (bytes)
    *bytes = total_size;
  return result;
}
