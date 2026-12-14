#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"

CPrsDeclarator::~CPrsDeclarator()
{
  Free(const_cast<char *>(name));
  if (fun_ptr)
    HashDel(&FunPtrBase(fun_ptr)->cls.sym.hash);
}

char *CPrsDeclarator::TakeName()
{
  auto *result = const_cast<char *>(name);
  name = nullptr;
  return result;
}

CHashFun *CPrsDeclarator::TakeFun()
{
  auto *result = fun_ptr;
  fun_ptr = nullptr;
  return result;
}

void CPrsDeclarator::Bind(CMemberLst &member)
{
  name = nullptr;
  member.reg = reg;
  if (fun_ptr) {
    member.flags |= MLF_FUN;
    member.fun_ptr = TakeFun();
  }
}

bool PrsReg(CCmpState &state, int8_t &reg)
{
  auto &cc=state.cc;
  while (cc.token == TK_IDENT && cc.hash_entry &&
         (cc.hash_entry->type & HTT_KEYWORD)) {
    auto keyword =
        reinterpret_cast<const CHashGeneric *>(cc.hash_entry)->user_data0;
    if (keyword == KW_NOREG) {
      reg = REG_NONE;
      Lex(state);
    } else if (keyword == KW_REG) {
      reg = REG_ALLOC;
      if (Lex(state) == TK_IDENT) {
        auto *names = reinterpret_cast<const CHashDefineStr *>(
            HashFind("ST_U64_REGS", CurrentTask()->hash_table, HTT_DEFINE_STR));
        auto index = names ? LstMatchCpp(
            reinterpret_cast<const uint8_t *>(cc.cur_str),
            reinterpret_cast<const uint8_t *>(names->data), 0) : -1;
        if (index >= 0 && index < 16) {
          reg = index;
          Lex(state);
        }
      }
    } else
      break;
  }
  return cc.token != TK_ERROR;
}

CHashFun *PrsFunPtrNew(CHashClass &result, unsigned stars, uint16_t flags)
{
  auto *fun = PrsFunNew();
  if (!fun)
    return nullptr;
  fun->cls.flags = flags;
  fun->return_class = &result;
  return fun + stars;
}

bool PrsType(CCmpState &state, CHashClass *&base, CPrsDeclarator &decl,
             uint16_t flags, CPrsDeclScope scope, unsigned depth,
             uint32_t visibility, bool forward)
{
  auto &cc=state.cc;
  const bool local = scope == CPrsDeclScope::Local;
  if (local && !PrsReg(state, decl.reg))
    return false;
  if (!base || depth == 127)
    return false;
  auto *cls = base;
  for (;;) {
    cls = PrsStars(cc, cls);
    if (!cls)
      return false;
    auto keyword = PrsKeyWord(cc);
    if (keyword != KW_CLASS && keyword != KW_UNION)
      break;
    if (scope != CPrsDeclScope::Global)
      return false;
    cls = PrsClassDef(state, keyword == KW_UNION, forward, visibility, cls);
    if (!cls)
      return false;
    base = cls;
    forward = false;
  }
  // PrsVarLst consumes register qualifiers before PrsType reads the stars.
  // After the stars, even a keyword can be the declarator's name.
  if (decl.local_start)
    LexSavePosition(cc,*decl.local_start);
  unsigned stars = 0;
  if (cc.token == '(') {
    while (Lex(state) == '*')
      if (++stars > PTR_STARS_NUM)
        return false;
    if (!stars)
      return false;
  }
  if (scope != CPrsDeclScope::Cast && cc.token == TK_IDENT) {
    decl.named_export =
        cc.hash_entry && (cc.hash_entry->type & HTT_EXPORT_SYS_SYM);
    decl.name = cc.cur_str;
    cc.cur_str = nullptr;
    Lex(state);
  }
  decl.cls = cls;
  if (!stars)
    return true;
  if (cc.token != ')' || Lex(state) != '(')
    return false;

  decl.fun_ptr = PrsFunPtrNew(*cls, stars, flags);
  auto *raw = reinterpret_cast<CHashClass *>(
      HashFind("U0", cc.htc.hash_table_lst, HTT_INTERNAL_TYPE));
  if (!decl.fun_ptr || !raw)
    return false;
  decl.cls = raw + stars;
  auto &fun = *FunPtrBase(decl.fun_ptr);
  if (!PrsFunArgs(state, fun, depth + 1))
    return false;
  if (fun.arg_cnt && 8 * fun.arg_cnt <= INT16_MAX &&
      !(fun.cls.flags & FF_DOT_DOT_DOT))
    fun.cls.flags |= FF_RET1;
  Lex(state);
  return true;
}

bool PrsDotDotDot(CHashTable *table, CHashFun &fun, int8_t reg, CCmpState *state)
{
  auto *i64 = reinterpret_cast<CHashClass *>(
      HashFind("I64i", table, HTT_INTERNAL_TYPE));
  if (!i64)
    return false;
  fun.cls.flags |= FF_DOT_DOT_DOT;

  auto *heap = CurrentTask()->data_heap;
  auto offset = 16 + 8 * fun.arg_cnt;
  auto *name = StrNew("argc", heap);
  auto *member = name ? MemberAdd(fun.cls, name, *i64, offset, state) : nullptr;
  if (!member) {
    Free(name);
    return false;
  }
  member->flags = MLF_DOT_DOT_DOT;
  member->reg = reg;
  --fun.cls.member_cnt; // Only explicitly declared arguments are counted.

  name = StrNew("argv", heap);
  member = name ? MemberAdd(fun.cls, name, *i64, offset + 8, state) : nullptr;
  if (!member) {
    Free(name);
    return false;
  }
  member->flags = MLF_DOT_DOT_DOT;
  member->reg = reg;
  --fun.cls.member_cnt;
  auto *dim = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
  if (!dim)
    return false;
  // The reference uses an arbitrary array bound; actual slots follow argc.
  member->dim.total_cnt = dim->cnt = 127;
  dim->total_cnt = 1;
  member->dim.next = dim;
  return true;
}

static bool PrsArgEnd(int64_t token)
{
  return token == ')' || token == ',' || token == ';';
}

bool PrsFunArgs(CCmpState &state, CHashFun &fun, unsigned depth)
{
  auto &cc=state.cc;
  Lex(state); // Skip '('.
  for (;;) {
    while (cc.token == ';')
      Lex(state);
    if (cc.token == ')')
      return true;
    CPrsDeclarator decl;
    if (!PrsReg(state, decl.reg))
      return false;
    if (cc.token == TK_ELLIPSIS)
      return Lex(state)==')' && PrsDotDotDot(cc.htc.hash_table_lst,fun,decl.reg,&state);
    auto *base = PrsClass(cc);
    if (!base)
      return false;
    Lex(state);
    if (!PrsType(state, base, decl, 0, CPrsDeclScope::Local, depth) ||
        fun.arg_cnt >= UINT16_MAX / 8)
      return false;
    const auto arg_type=ClassRawType(*decl.cls);
    // PrsVarLst (PRS1B_FUN_ARG) reserves a word even for a U0 or I0 argument.
    if (!TypeSize(arg_type) && !IsVoid(arg_type))
      return false;
    bool anonymous = !decl.name;
    if (anonymous && PrsArgEnd(cc.token))
      decl.name = StrNew("_anon_", CurrentTask()->data_heap);
    if (!decl.name)
      return false;
    auto *member =
        MemberAdd(fun.cls, decl.name, *decl.cls, 16 + 8 * fun.arg_cnt, &state);
    if (!member)
      return false;
    decl.Bind(*member);
    if (anonymous)
      member->flags |= MLF_NO_UNUSED_WARN;
    member->size = 8;
    ++fun.arg_cnt;
    if (cc.token == '=') {
      Lex(state);
      if (cc.token == TK_IDENT && cc.hash_entry &&
          (cc.hash_entry->type & HTT_KEYWORD) &&
          reinterpret_cast<CHashGeneric *>(cc.hash_entry)->user_data0 == KW_LASTCLASS) {
        member->flags |= MLF_LASTCLASS;
        Lex(state);
      } else {
        const auto old_misc=cc.flags&CCF_HAS_MISC_DATA;
        cc.flags&=~CCF_HAS_MISC_DATA;
        const auto value_type=IsVoid(arg_type) ? RT_I64 : arg_type;
        auto *machine = LexTypedExpression2Bin(state, value_type, true);
        const bool has_misc=cc.flags&CCF_HAS_MISC_DATA;
        cc.flags|=old_misc;
        if (!machine || !PrsArgEnd(cc.token)) {
          Free(machine);
          return false;
        }
        auto okay = CmpCall(state, machine, member->dft_val);
        // PrsVar.HC copies string defaults regardless of the declared type.
        // A 64-bit integer argument can carry a literal address as well.
        if (okay && has_misc && member->dft_val) {
          auto *src=reinterpret_cast<const char *>(member->dft_val);
          const auto type=value_type;
          const bool pointer=decl.cls->ptr_stars_cnt;
          const bool word=type==RT_I64 || type==RT_U64;
          const auto offset=member->dft_val-reinterpret_cast<uintptr_t>(machine);
          const auto size=MSize(machine);
          size_t end=offset;
          while (end<size && machine[end]) ++end;
          const bool literal=end<size;
          // AOT must not capture arbitrary addresses from the compiling task.
          // For integer arguments, a scalar result need not be a string at all.
          if (pointer || (word && literal)) {
            okay=!(cc.flags&CCF_AOT_COMPILE) || literal;
            auto *str=okay ? StrNew(src,CurrentTask()->data_heap) : nullptr;
            okay=str!=nullptr;
            if (okay) {
              member->dft_val=reinterpret_cast<uintptr_t>(str);
              member->flags|=MLF_STR_DFT_AVAILABLE;
            }
          }
        }
        Free(machine);
        if (!okay)
          return false;
      }
      member->flags |= MLF_DFT_AVAILABLE;
    }
    if (!PrsArgEnd(cc.token))
      return false;
    if (cc.token == ')')
      return true;
    Lex(state);
  }
}

bool PrsMemberMeta(CCmpState &state, CMemberLst &member)
{
  auto &cc=state.cc;
  while (cc.token == TK_IDENT) {
    auto *meta = reinterpret_cast<CMemberLstMeta *>(
        CAlloc(sizeof(CMemberLstMeta), CurrentTask()->data_heap));
    if (!meta)
      return false;
    meta->next = member.meta;
    member.meta = meta;
    meta->str = cc.cur_str;
    cc.cur_str = nullptr;
    if (Lex(state) == TK_STR) {
      size_t size;
      auto *str = LexExtStr(cc, size);
      if (!str)
        return false;
      meta->flags = MLMF_IS_STR;
      meta->user_data = reinterpret_cast<uintptr_t>(str);
    } else if (!LexExpression(state, meta->user_data))
      return false;
  }
  return cc.token != TK_ERROR;
}

bool PrsArrayDims(CCmpState &state, CArrayDim &dim, size_t item_size)
{
  auto &cc=state.cc;
  dim.total_cnt = 1;
  auto **tail = &dim.next;
  const auto elem_limit = INT32_MAX / (item_size ? item_size : 1);
  int64_t nonzero_product = 1;
  unsigned rank = 0;
  while (cc.token == '[') {
    if (++rank > 127)
      return false;
    Lex(state);
    int64_t count = 0;
    // In the pinned compiler an omitted first dimension has zero elements.
    if (cc.token != ']' || rank != 1) {
      auto *machine = LexTypedExpression2Bin(state, RT_I64);
      uint64_t value;
      bool okay = machine && CmpCall(state, machine, value);
      Free(machine);
      if (!okay)
        return false;
      if (static_cast<int64_t>(value) < 0) {
        state.parse_error = "Invalid array size at ";
        return false;
      }
      if (cc.token != ']') {
        state.parse_error = "Missing ']' at ";
        return false;
      }
      if (value > elem_limit / nonzero_product)
        return false;
      count = value;
    }
    if (count)
      nonzero_product *= count;
    auto *axis = reinterpret_cast<CArrayDim *>(
        CAlloc(sizeof(CArrayDim), CurrentTask()->data_heap));
    if (!axis)
      return false;
    axis->cnt = count;
    axis->total_cnt = 1;
    for (auto *prev = &dim; prev; prev = prev->next)
      prev->total_cnt *= count;
    *tail = axis;
    tail = &axis->next;
    Lex(state);
  }
  return cc.token != TK_ERROR;
}

static bool PrsScalarInitExpr(CCmpState &state, CHashClass &cls, uint8_t *dst,
                              const uint8_t *base, const void *symbol,
                              CAOT *aot, bool at_cmp)
{
  CCodeCtrl coc;
  auto value_ic = PrsVarExpression(state, coc);
  if (value_ic == NO_IC || coc.code[value_ic].type == RT_AGGREGATE)
    return false;
  auto type = ClassRawType(cls);
  if (aot && !at_cmp && (coc.code[value_ic].runtime || coc.has_misc_data)) {
    auto address = coc.Add({reinterpret_cast<uintptr_t>(symbol), NO_IC, NO_IC,
                            IC_DATA_ADDR, RT_I64, false, false, true});
    if (address != NO_IC && dst != base)
      address = coc.Add({static_cast<uint64_t>(dst - base), address, NO_IC,
                         IC_ADD_CONST, RT_I64, false, false, true});
    auto target = coc.LValue(address, cls);
    if (target == NO_IC)
      return false;
    auto assignment = coc.Add({0, target, value_ic, IC_ASSIGN, type, false,
                               false, true, NO_IC, &cls});
    if (assignment == NO_IC)
      return false;
    MemSet(dst, 0, cls.size);
    size_t size;
    auto *machine = COCCompile(coc, assignment, type, nullptr, aot, &size);
    bool okay =
        machine && AOTStore(*aot, nullptr, nullptr, machine, size, true, 1);
    Free(machine);
    return okay;
  }
  if (at_cmp) {
    // Module functions still need relocation. Module data aliases hold
    // symbol records in place of live data pointers.
    for (uint32_t i = 0; i < coc.Count(); ++i) {
      const auto &node = coc.code[i];
      if ((node.code == IC_CALL || node.code == IC_ADDR) &&
          AOTBinBlkFind(*aot, reinterpret_cast<const void *>(node.data)))
        return false;
      if (node.code == IC_GLBL_ADDR) {
        auto *var = reinterpret_cast<const CHashGlblVar *>(node.data);
        if (!var->data_addr ||
            (var->flags & (GVF_ALIAS | GVF_IMPORT)) == GVF_ALIAS)
          return false;
      }
    }
  }
  auto *machine = COCCompile(coc, value_ic, type, nullptr, nullptr);
  if (!machine)
    return false;
  uint64_t value;
  auto okay = CmpCall(state, machine, value);
  if (!coc.has_misc_data)
    Free(machine);
  if (okay)
    MemCpy(dst, &value, TypeSize(type));
  return okay;
}

static bool PrsScalarInit(CCmpState &state, CHashClass &cls, uint8_t *dst,
                          const uint8_t *base, const CAOTBinBlk *slot)
{
  auto &cc=state.cc;
  auto *aot = slot ? cc.aot : nullptr;
  if (aot && cc.token == TK_STR && cls.ptr_stars_cnt == 1 &&
      (ClassRawType(*(&cls - 1)) == RT_I8 ||
       ClassRawType(*(&cls - 1)) == RT_U8)) {
    size_t len;
    auto *str = LexExtStr(cc, len);
    if (!str)
      return false;
    uint64_t rip = aot->size;
    bool okay = cc.token != TK_ERROR &&
                AOTStore(*aot, nullptr, nullptr,
                         reinterpret_cast<const uint8_t *>(str), len, false, 1) &&
                AOTRelAdd(*aot, slot->rip + (dst - base),
                          nullptr, nullptr, IET_ABS_ADDR);
    Free(str);
    if (okay)
      MemCpy(dst, &rip, sizeof(rip));
    return okay;
  }
  const auto *symbol = slot ? slot->symbol : nullptr;
  const bool at_cmp = aot && (cc.opts & (1ULL << OPTf_GLBLS_ON_DATA_HEAP));
  if (!at_cmp)
    return PrsScalarInitExpr(state, cls, dst, base, symbol, aot, false);
  // PrsVarInit evaluates this expression in the compiling task.
  cc.flags &= ~CCF_AOT_COMPILE;
  const bool okay = PrsScalarInitExpr(state, cls, dst, base, symbol, aot, true);
  cc.flags |= CCF_AOT_COMPILE;
  return okay;
}

static bool PrsInitSize(CHashClass &cls, uint64_t count, uint64_t &size,
                        unsigned depth)
{
  if (depth == 127)
    return false;
  auto &type = *OptClassFwd(&cls);
  uint64_t width = type.size;
  if (ClassRawType(type) == RT_AGGREGATE) {
    width = 0;
    for (auto *member = type.member_lst_and_root; member;
         member = member->next) {
      uint64_t bytes;
      if (!PrsInitSize(*member->member_class, member->dim.total_cnt, bytes,
                       depth + 1) ||
          bytes > INT64_MAX - width)
        return false;
      width += bytes;
    }
  }
  if (width && count > INT64_MAX / width)
    return false;
  size = width * count;
  return true;
}

static bool PrsVarInit2(CCmpState &state, CHashClass &decl, const CArrayDim *axis,
                        uint8_t *&dst, const uint8_t *base, const CAOTBinBlk *slot,
                        unsigned depth)
{
  auto &cc=state.cc;
  if (depth == 127)
    return false;
  auto &cls = *OptClassFwd(&decl);
  if (axis) {
    auto type = ClassRawType(cls);
    if (cc.token == TK_STR && !axis->next && (type == RT_U8 || type == RT_I8)) {
      size_t size;
      auto *text = LexExtStr(cc, size);
      if (!text)
        return false;
      auto width = static_cast<size_t>(axis->cnt);
      MemCpy(dst, text, size < width ? size : width);
      Free(text);
      dst += width;
      return true;
    }
    bool braces = cc.token == '{';
    if (braces)
      Lex(state);
    for (int64_t i = 0; i < axis->cnt; ++i) {
      if (i && cc.token == ',')
        Lex(state);
      if (!PrsVarInit2(state, cls, axis->next, dst, base, slot, depth + 1))
        return false;
    }
    if (braces && cc.token == ',')
      Lex(state);
    // The dimension ends the initializer. HolyC consumes a closing brace
    // when present, independently of the opening brace.
    if (cc.token == '}')
      Lex(state);
    return true;
  }
  if (ClassRawType(cls) != RT_AGGREGATE) {
    if (!PrsScalarInit(state, cls, dst, base, slot))
      return false;
    dst += cls.size;
    return true;
  }
  if (cc.token != '{') {
    state.parse_error = "Expecting '{' at ";
    return false;
  }
  Lex(state);
  for (auto *member = cls.member_lst_and_root; member; member = member->next) {
    if (!PrsVarInit2(state, *member->member_class, member->dim.next, dst, base,
                     slot, depth + 1))
      return false;
    if (cc.token == ',')
      Lex(state);
  }
  if (cc.token != '}') {
    state.parse_error = "Missing '}' at ";
    return false;
  }
  Lex(state);
  return true;
}

uint8_t *PrsVarAlloc(CCmpState &state, CHashClass &cls, const CArrayDim &dim,
                     CHeapCtrl *heap, uint64_t align)
{
  auto &cc=state.cc;
  auto size = (cls.size * dim.total_cnt + align - 1) & ~(align - 1);
  uint64_t init_size = 0;
  if (cc.token == '=' && !PrsInitSize(cls, dim.total_cnt, init_size, 0))
    return nullptr;
  // The initializer follows the forwarded type even when its width differs.
  const auto alloc_size = init_size > size ? init_size : size;
  auto *data = MAlloc(alloc_size, heap);
  if (!data)
    return nullptr;
  if (cc.flags & CCF_AOT_COMPILE)
    MemSet(data, 0, alloc_size);
  else if (sys_var_init_flag)
    MemSet(data, sys_var_init_val, size);
  return data;
}

bool PrsVarInit(CCmpState &state, CHashClass &cls, const CArrayDim &dim,
                uint8_t *data, const CAOTBinBlk *slot)
{
  if (state.cc.token != '=')
    return true;
  Lex(state);
  auto *dst = data;
  return PrsVarInit2(state, cls, dim.next, dst, data, slot, 0);
}
