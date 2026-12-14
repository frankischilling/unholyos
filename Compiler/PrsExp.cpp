#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"
#include "RuntimeHeaders.hpp"

constexpr unsigned ASSOCF_LEFT = 1, ASSOCF_RIGHT = 2, ASSOC_MASK = 3;

static unsigned PrsBinaryPrec(CBinaryOp op)
{
  if (op.right_assoc)
    return op.precedence | ASSOCF_RIGHT;
  switch (op.code) {
  case IC_SHL: case IC_SHR: case IC_DIV: case IC_MOD: case IC_SUB:
    return op.precedence | ASSOCF_LEFT;
  default:
    return op.precedence;
  }
}

struct CPrsPrec
{
  // Right-hand parses at this level share the last lexed operator.
  unsigned max = PREC_TERM, left = PREC_MAX;
  uint32_t pop_first = NO_IC;
  bool warn_after_op = false;
};

struct CPrsParen
{
  unsigned prec = 0;
  bool prefix = false, postfix = false;
};

constexpr int64_t CH_BACKTICK = 0x60;

CBinaryOp PrsBinaryOp(int64_t token)
{
  switch (token) {
  case CH_BACKTICK:
    return {IC_POWER, PREC_EXP, true};
  case TK_SHL:
    return {IC_SHL, PREC_EXP, false};
  case TK_SHR:
    return {IC_SHR, PREC_EXP, false};
  case '*':
    return {IC_MUL, PREC_MUL, false};
  case '/':
    return {IC_DIV, PREC_MUL, false};
  case '%':
    return {IC_MOD, PREC_MUL, false};
  case '&':
    return {IC_AND, PREC_AND, false};
  case '^':
    return {IC_XOR, PREC_XOR, false};
  case '|':
    return {IC_OR, PREC_OR, false};
  case '+':
    return {IC_ADD, PREC_ADD, false};
  case '-':
    return {IC_SUB, PREC_ADD, false};
  case '<':
    return {IC_LESS, PREC_CMP, false};
  case '>':
    return {IC_GREATER, PREC_CMP, false};
  case TK_LESS_EQU:
    return {IC_LESS_EQU, PREC_CMP, false};
  case TK_GREATER_EQU:
    return {IC_GREATER_EQU, PREC_CMP, false};
  case TK_EQU_EQU:
    return {IC_EQU_EQU, PREC_CMP2, false};
  case TK_NOT_EQU:
    return {IC_NOT_EQU, PREC_CMP2, false};
  case TK_AND_AND:
    return {IC_AND_AND, PREC_AND_AND, false};
  case TK_XOR_XOR:
    return {IC_XOR_XOR, PREC_XOR_XOR, false};
  case TK_OR_OR:
    return {IC_OR_OR, PREC_OR_OR, false};
  case '=':
    return {IC_ASSIGN, PREC_ASSIGN, true};
  case TK_SHL_EQU:
    return {IC_SHL_EQU, PREC_ASSIGN, true};
  case TK_SHR_EQU:
    return {IC_SHR_EQU, PREC_ASSIGN, true};
  case TK_MUL_EQU:
    return {IC_MUL_EQU, PREC_ASSIGN, true};
  case TK_DIV_EQU:
    return {IC_DIV_EQU, PREC_ASSIGN, true};
  case TK_MOD_EQU:
    return {IC_MOD_EQU, PREC_ASSIGN, true};
  case TK_AND_EQU:
    return {IC_AND_EQU, PREC_ASSIGN, true};
  case TK_OR_EQU:
    return {IC_OR_EQU, PREC_ASSIGN, true};
  case TK_XOR_EQU:
    return {IC_XOR_EQU, PREC_ASSIGN, true};
  case TK_ADD_EQU:
    return {IC_ADD_EQU, PREC_ASSIGN, true};
  case TK_SUB_EQU:
    return {IC_SUB_EQU, PREC_ASSIGN, true};
  default:
    return {IC_IMM_I64, 0, false};
  }
}

constexpr unsigned PRS_STK_MAX = 127;

bool PrsMemberPath(CCmpState &state, CHashClass *&cls, uint64_t &offset,
                   uint64_t &count)
{
  auto &cc=state.cc;
  while (cc.token == '.') {
    if (Lex(state) != TK_IDENT) {
      state.parse_error = "Invalid member at ";
      return false;
    }
    auto *member = MemberFind(cc.cur_str, cls);
    if (!member) {
      state.parse_error = "Invalid member at ";
      return false;
    }
    if (cc.local_var_entry)
      --cc.local_var_entry->use_cnt;
    cls = member->member_class;
    count = member->dim.total_cnt;
    offset += member->offset;
    Lex(state);
  }
  return cc.token != TK_ERROR;
}

static CHashClass *PrsQueryClass(const CCmpCtrl &cc, uint64_t &count)
{
  if (cc.token != TK_IDENT)
    return nullptr;
  if (cc.local_var_entry) {
    count = cc.local_var_entry->dim.total_cnt;
    return cc.local_var_entry->member_class;
  }
  if (cc.hash_entry && (cc.hash_entry->type & HTT_GLBL_VAR)) {
    const auto *var = reinterpret_cast<const CHashGlblVar *>(cc.hash_entry);
    count = var->dim.total_cnt;
    return var->var_class;
  }
  return PrsClass(cc);
}

bool PrsSizeOf(CCmpState &state, bool offset, uint64_t &result)
{
  auto &cc=state.cc;
  unsigned parens = 0;
  while (Lex(state) == '(')
    ++parens;
  if (cc.token != TK_IDENT) {
    state.parse_error = "Invalid class at ";
    return false;
  }
  if (offset) {
    if (!PrsOffsetOf(state, result))
      return false;
    while (parens--) {
      if (cc.token != ')') {
        state.parse_error = "Missing ')' at ";
        return false;
      }
      Lex(state);
    }
    return cc.token != TK_ERROR;
  }
  // PrsSizeOf in PrsExp.HC also accepts functions and exported symbols.
  // Their size is the complete span recorded by the source map.
  if (!cc.local_var_entry && cc.hash_entry &&
      (cc.hash_entry->type & (HTT_FUN | HTT_EXPORT_SYS_SYM))) {
    const auto *sym = reinterpret_cast<const CHashSrcSym *>(cc.hash_entry);
    const auto *info = static_cast<const CDbgInfo *>(sym->dbg_info);
    if (!info || info->max_line < info->min_line) {
      state.parse_error = "Size not defined at ";
      return false;
    }
    const auto *lines = reinterpret_cast<const uint32_t *>(
        reinterpret_cast<const uint8_t *>(info) + offsetof(CDbgInfo, body));
    result = lines[size_t(info->max_line) - info->min_line + 1] - lines[0];
    Lex(state);
    if (cc.token == '*') {
      do Lex(state); while (cc.token == '*');
      result = sizeof(void *);
    }
    while (parens--) {
      if (cc.token != ')') {
        state.parse_error = "Missing ')' at ";
        return false;
      }
      Lex(state);
    }
    return cc.token != TK_ERROR;
  }
  uint64_t count = 1, member_offset = 0;
  auto *cls = PrsQueryClass(cc, count);
  if (!cls) {
    state.parse_error = "Invalid class at ";
    return false;
  }
  Lex(state);
  if (!PrsMemberPath(state, cls, member_offset, count))
    return false;
  result = cls->size * count;
  // sizeof is a size query, not a declarator. The reference consumes any
  // number of stars and reports pointer width, even beyond PTR_STARS_NUM.
  if (cc.token == '*') {
    do Lex(state); while (cc.token == '*');
    result = sizeof(void *);
  }
  while (parens--) {
    if (cc.token != ')') {
      state.parse_error = "Missing ')' at ";
      return false;
    }
    Lex(state);
  }
  return cc.token != TK_ERROR;
}

bool PrsOffsetOf(CCmpState &state, uint64_t &result)
{
  auto &cc=state.cc;
  uint64_t count = 1;
  auto *cls = PrsQueryClass(cc, count);
  if (!cls || (!cc.local_var_entry && !(cc.hash_entry->type & (HTT_CLASS | HTT_GLBL_VAR)))) {
    state.parse_error = "Invalid class at ";
    return false;
  }
  if (Lex(state) != '.') {
    state.parse_error = "Expecting '.' at ";
    return false;
  }
  result = 0;
  return PrsMemberPath(state, cls, result, count);
}

uint32_t PrsBinaryValue(CCodeCtrl &coc, CHashTable *table, uint32_t left,
                        uint32_t right, CICode op)
{
  const auto Int = [&](uint64_t value) {
    return coc.Add({value, NO_IC, NO_IC, IC_IMM_I64, RT_I64, false, false, false});
  };
  bool comparison = ICIsComparison(op);
  bool chain = comparison && ICIsComparison(coc.code[left].code) &&
               !coc.code[left].grouped;
  auto type1 = coc.code[left].type, type2 = coc.code[right].type;
  auto type = type1 > type2 ? type1 : type2;
  auto *cls = coc.code[left].cls;
  auto *right_cls = coc.code[right].cls;
  const bool add_sub = op == IC_ADD || op == IC_SUB;
  if (add_sub && cls && cls->ptr_stars_cnt && IsInt(type2)) {
    // PrsExpression2 leaves a partially indexed array as an IC_ADD.
    // A further subscript still has a stride, but OptFixSizeOf treats
    // ordinary arithmetic on this intermediate address as byte offsets.
    auto step = coc.code[left].subarray ? 1 : (cls - 1)->size;
    if (right_cls && right_cls->ptr_stars_cnt) {
      // PrsExp.HC divides by the left element size even for a U0 marker.
      // Keep the division so IntDivZero reaches the enclosing HolyC catch.
      if (op == IC_SUB && step != 1) {
        auto bytes =
            coc.Add({0, left, right, IC_SUB, RT_I64, false, false, true});
        return coc.Add({0, bytes, Int(step), IC_DIV, RT_I64, false, false, true});
      }
      cls = nullptr;
    } else if (step != 1) {
      right = coc.Add({0, right, Int(step), IC_MUL, RT_I64, false, false, true});
    }
    return coc.Add(
        {0, left, right, op, RT_I64, false, false, true, NO_IC, cls});
  }
  auto right_ptr = coc.code[right].ptr_from_right;
  if (right_ptr == NO_IC && right_cls && right_cls->ptr_stars_cnt)
    right_ptr = right;
  if (add_sub && right_ptr != NO_IC && IsInt(type1)) {
    const auto &pointer = coc.code[right_ptr];
    auto step = pointer.subarray ? 1 : (pointer.cls - 1)->size;
    if (step != 1) {
      left = coc.Add({0, left, Int(step), IC_MUL, RT_I64, false, false, true});
      if (left == NO_IC)
        return NO_IC;
    }
    if (!cls)
      cls = FindType(type1 == RT_U64 ? "U64" : "I64", table);
    CIntermediateCode node{0, left, right, op, RT_I64, false, false,
                           true, NO_IC, cls};
    // OptFixSizeOf supplies the pointer class for later implicit scaling.
    // The parser has already used the left class for dereference width.
    node.ptr_from_right = right_ptr;
    return coc.Add(node);
  }
  if (comparison || op == IC_AND_AND || op == IC_OR_OR ||
      op == IC_XOR_XOR)
    type = RT_I64;
  else if (op == IC_POWER)
    type = RT_F64;
  return coc.Add({0, left, right, op, type, chain, false,
                  coc.code[left].runtime || coc.code[right].runtime ||
                      op == IC_POWER});
}

static uint32_t PrsTypeCast(CCodeCtrl &coc, uint32_t value, CHashClass &cls,
                            const CHashFun *fun_ptr = nullptr)
{
  auto type = ClassRawType(cls);
  if (value == NO_IC || (!TypeSize(type) && !IsVoid(type)) ||
      (!TypeSize(coc.code[value].type) && !IsVoid(coc.code[value].type)))
    return NO_IC;
  return coc.Add({0, value, NO_IC, IC_HOLYC_TYPECAST, type, false, false,
                  coc.code[value].runtime, NO_IC, &cls, nullptr, fun_ptr});
}

uint32_t PrsCastValue(CCmpState &state, CCodeCtrl &coc, uint32_t value,
                      unsigned depth)
{
  Lex(state);
  auto &cc = state.cc;
  auto *cls = PrsClass(cc);
  if (!cls)
    return NO_IC;
  Lex(state);
  cls = PrsStars(cc, cls);
  if (!cls)
    return NO_IC;
  const CHashFun *fun_ptr = nullptr;
  if (cc.token == '(') {
    CPrsDeclarator decl;
    if (!PrsType(state, cls, decl, 0, CPrsDeclScope::Cast, depth))
      return NO_IC;
    cls = decl.cls;
    fun_ptr = coc.TakeCastFun(decl);
  }
  if (!cls->size && !IsVoid(ClassRawType(*cls)))
    return NO_IC;
  CArrayDim *dim = nullptr;
  if (cc.token == '[') {
    dim = coc.ArrayDimNew();
    if (!dim || !PrsArrayDims(state, *dim, cls->size))
      return NO_IC;
  }
  if (cc.token != ')')
    return NO_IC;
  Lex(state);
  const auto &node = coc.code[value];
  const bool lvalue = node.code == IC_DEREF && !node.grouped;
  if (dim)
    return coc.LValue(lvalue ? node.left : value, *cls, dim->next, fun_ptr);
  if (lvalue && !IsVoid(ClassRawType(*cls)))
    return coc.LValue(node.left, *cls, nullptr, fun_ptr);
  return PrsTypeCast(coc, value, *cls, fun_ptr);
}

class CPrsStk
{
public:
  CPrsStk(CCmpState &state,CCodeCtrl &coc,const CHashFun *fun,bool strings)
      : state(state),cc(state.cc),coc(coc),fun(fun),strings(strings)
  {
    coc.cmp=&cc;
  }

  uint32_t Parse()
  {
    auto root = Expression(PREC_ASSIGN + 1, 0);
    return cc.token == TK_ERROR ? NO_IC : root;
  }

  uint32_t ParseAsmCall(const CHashFun &fun)
  {
    return PrsFunCall(fun, 0, CS_ASM);
  }

  uint32_t ParseLocalAssignment(const CMemberLst &member)
  {
    CPrsPrec expr;
    const auto left=coc.LocalLValue(member);
    if (left==NO_IC)
      return NO_IC;
    return Binary(left,PrsBinaryOp('='),0,expr);
  }

  uint32_t PrsPrint()
  {
    const bool print = cc.token == TK_STR;
    auto *callee = reinterpret_cast<CHashFun *>(
        HashFind(print ? "Print" : "PutChars", cc.htc.hash_table_lst, HTT_FUN));
    if (!callee)
      return NO_IC;
    if (print ? !*cc.cur_str : !cc.cur_i64)
      Lex(state);
    return PrsFunCall(*callee, 0, print ? CS_PRINT : CS_PUT_CHARS);
  }

private:
  enum CCallSyntax
  {
    CS_NORMAL,
    CS_PRINT,
    CS_PUT_CHARS,
    CS_INDIRECT,
    CS_ASM,
  };

  uint32_t Add(const CIntermediateCode &entry)
  {
    return coc.Add(entry);
  }

  uint32_t Error(const char *message)
  {
    state.parse_error = message;
    state.expression_error = true;
    return NO_IC;
  }

  uint32_t Defined()
  {
    unsigned parens = 0;
    while (Lex(state) == '(')
      ++parens;
    if (cc.token <= TK_EOF)
      return NO_IC;
    bool defined =
        cc.token == TK_IDENT && (cc.hash_entry || cc.local_var_entry);
    Lex(state);
    while (parens--) {
      if (cc.token != ')')
        return NO_IC;
      Lex(state);
    }
    return Add(
        {defined, NO_IC, NO_IC, IC_IMM_I64, RT_I64, false, false, false});
  }

  uint32_t PushArg(uint32_t arg, uint32_t args, CRawType type)
  {
    return Add({0, arg, args, IC_PUSH, type, false, false, false});
  }

  uint32_t PrsFunCall(const CHashFun &callee, unsigned depth,
                      CCallSyntax syntax = CS_NORMAL, uint32_t target = NO_IC)
  {
    // PrsUnaryModifier passes a cast's pointer record to PrsFunCall.
    // That record has no argument list. A declared pointer uses the base.
    if (syntax == CS_INDIRECT && callee.cls.ptr_stars_cnt && Lex(state) != ')')
      return Error("Missing ')' at ");
    if (callee.cls.flags & FF_INTERNAL) {
      if ((syntax != CS_NORMAL && syntax != CS_ASM) || !callee.return_class ||
          callee.arg_cnt > 2)
        return NO_IC;
      bool paren = (syntax == CS_ASM ? cc.token : Lex(state)) == '(';
      if (paren)
        Lex(state);
      uint32_t operands[]{NO_IC, NO_IC};
      auto opcode = static_cast<CICode>(
          reinterpret_cast<uintptr_t>(callee.exe_addr));
      auto *member=callee.cls.member_lst_and_root;
      for (unsigned i = 0; i < callee.arg_cnt; ++i) {
        if (!member || !member->member_class || member->dim.next)
          return NO_IC;
        if (i && (cc.token != ',' || Lex(state) == TK_EOF))
          return NO_IC;
        operands[i] = Expression(PREC_ASSIGN + 1, depth + 1);
        if (operands[i] == NO_IC || !TypeSize(coc.code[operands[i]].type))
          return NO_IC;
        // Match the reference's argument conversion flags for intrinsics.
        // Integer arguments keep their value bits; float/int conversions
        // are explicit so each lowering sees the declared numeric category.
        auto from=coc.code[operands[i]].type;
        auto to=ClassRawType(*member->member_class);
        if (!TypeSize(to))
          return NO_IC;
        if (opcode!=IC_TO_I64 && opcode!=IC_TO_F64 &&
            (from==RT_F64)!=(to==RT_F64)) {
          operands[i]=Add({0,operands[i],NO_IC,
                           to==RT_F64?IC_TO_F64:IC_TO_I64,
                           to==RT_F64?RT_F64:RT_I64,false,false,
                           coc.code[operands[i]].runtime});
          if (operands[i]==NO_IC)
            return NO_IC;
        }
        member=member->next;
      }
      if (paren) {
        if (cc.token != ')')
          return NO_IC;
        Lex(state);
      }
      auto call=Add({0, operands[0], operands[1], opcode,
                    ClassValueType(*callee.return_class), false, false, true,
                    NO_IC, callee.return_class});
      if (call!=NO_IC && opcode==IC_TO_I64)
        coc.code[call].to_i64_call=true;
      return call;
    }
    bool variadic = callee.cls.flags & FF_DOT_DOT_DOT;
    if ((target == NO_IC && !callee.exe_addr && &callee != fun &&
         !(cc.aot && (cc.flags & CCF_AOT_COMPILE) &&
           (callee.cls.flags & CF_EXTERN))) ||
        !callee.return_class ||
        callee.arg_cnt > UINT16_MAX / 8)
      return NO_IC;
    if (syntax == CS_NORMAL)
      Lex(state);
    bool paren = cc.token == '(';
    if (paren)
      Lex(state);
    uint32_t args = NO_IC;
    auto *member = callee.cls.member_lst_and_root;
    uint32_t last_arg = NO_IC;
    for (uint32_t i = 0; i < callee.arg_cnt; ++i) {
      if (!member || !member->member_class || member->dim.next ||
          (member->flags & MLF_DOT_DOT_DOT))
        return NO_IC;
      auto *cls = member->member_class;
      auto type = ClassRawType(*cls);
      // A zero-size formal still consumes an integer argument slot.
      if (IsVoid(type))
        type = RT_I64;
      else if (!TypeSize(type))
        return NO_IC;
      if (i && paren && cc.token != ')') {
        if (cc.token != ',')
          return NO_IC;
        Lex(state);
      }
      uint32_t arg;
      if ((member->flags & MLF_DFT_AVAILABLE) &&
          (!paren || cc.token == ',' || cc.token == ')')) {
        auto value = member->dft_val;
        if ((member->flags & MLF_LASTCLASS) && last_arg != NO_IC)
          if (auto *name = LastClass(coc.code[last_arg]))
            value = reinterpret_cast<uintptr_t>(name);
        if (value && (member->flags & (MLF_STR_DFT_AVAILABLE | MLF_LASTCLASS)) &&
            (cc.flags & CCF_AOT_COMPILE)) {
          auto *str = reinterpret_cast<const char *>(value);
          arg = StringConst(StrNew(str, CurrentTask()->data_heap),
                            StrLen(str) + 1, cls);
        } else
          arg = Add({value, NO_IC, NO_IC,
                     type == RT_F64 ? IC_IMM_F64 : IC_IMM_I64, type, false,
                     false, false});
      } else {
        arg = Expression(PREC_ASSIGN + 1, depth + 1);
        last_arg = arg;
      }
      if (arg == NO_IC || !TypeSize(coc.code[arg].type))
        return NO_IC;
      args = PushArg(arg, args, type);
      if (args == NO_IC)
        return NO_IC;
      member = member->next;
    }
    uint32_t slots = callee.arg_cnt;
    if (variadic) {
      uint32_t extra = 0;
      // Arguments are pushed in reverse order, so argc follows the fixed
      // slots in memory and precedes the inline argv.
      auto count =
          Add({0, NO_IC, NO_IC, IC_IMM_I64, RT_I64, false, false, false});
      args = PushArg(count, args, RT_I64);
      if (args == NO_IC)
        return NO_IC;
      auto end = paren ? ')' : ';';
      if (paren || syntax == CS_PRINT) {
        while (cc.token != end) {
          if (slots || extra)
            if (cc.token != ',' || Lex(state) == end)
              return NO_IC;
          auto arg = Expression(PREC_ASSIGN + 1, depth + 1);
          if (arg == NO_IC || !TypeSize(coc.code[arg].type) ||
              extra == UINT16_MAX / 8)
            return NO_IC;
          args = PushArg(arg, args, coc.code[arg].type);
          if (args == NO_IC)
            return NO_IC;
          ++extra;
        }
      }
      coc.code[count].data = extra;
      slots += extra + 1;
    }
    if (paren) {
      if (cc.token != ')')
        return NO_IC;
      Lex(state);
    }
    auto op = target == NO_IC ? IC_CALL : IC_CALL_INDIRECT;
    return Add({reinterpret_cast<uintptr_t>(&callee), args, slots, op,
                ClassValueType(*callee.return_class), false, false, true, NO_IC,
                callee.return_class, nullptr, nullptr, target});
  }

  bool IsLValue(uint32_t value) const
  {
    return value != NO_IC && coc.code[value].code == IC_DEREF;
  }

  bool AssignmentTarget(uint32_t value) const
  {
    if (!IsLValue(value))
      return false;
    auto *cls = coc.code[value].cls;
    return !cls || ClassRawType(*cls) != RT_AGGREGATE;
  }

  const char *LastClass(const CIntermediateCode &node)
  {
    // PrsFunCall in PrsExp.HC reads the class after OptFixSizeOf.
    // Keep the parser's left class for dereference width, but use the
    // original right-side pointer class for lastclass inference.
    auto *cls = node.cls;
    if (node.ptr_from_right < coc.Count()) {
      auto *right = coc.code[node.ptr_from_right].cls;
      if (right && right->ptr_stars_cnt)
        cls = right;
    }
    if (cls) {
      while (cls->fwd_class)
        cls = cls->fwd_class;
      cls -= cls->ptr_stars_cnt;
      while (cls->fwd_class)
        cls = cls->fwd_class;
      return cls->sym.hash.str;
    }
    // Arithmetic and literal nodes carry their raw result type.
    const char *name;
    switch (node.type) {
    case RT_I8: name = "Bool"; break;
    case RT_U8: name = "U8"; break;
    case RT_I16: name = "I16i"; break;
    case RT_U16: name = "U16i"; break;
    case RT_I32: name = "I32i"; break;
    case RT_U32: name = "U32i"; break;
    case RT_I64: name = "I64i"; break;
    case RT_U64: name = "U64i"; break;
    case RT_F64: name = "F64"; break;
    default: return nullptr;
    }
    auto *type = HashFind(name, cc.htc.hash_table_lst, HTT_INTERNAL_TYPE);
    return type ? type->str : nullptr;
  }

  uint32_t Int(uint64_t bits)
  {
    return Add({bits, NO_IC, NO_IC, IC_IMM_I64, RT_I64, false, false, false});
  }

  uint32_t StringConst(char *text, size_t size, CHashClass *cls)
  {
    if (!text)
      return NO_IC;
    auto index = size > UINT32_MAX
                     ? NO_IC
                     : Add({reinterpret_cast<uintptr_t>(text),
                            static_cast<uint32_t>(size), 0, IC_STR_CONST,
                            RT_I64, false, false, false, NO_IC, cls});
    if (index == NO_IC)
      Free(text);
    else
      coc.has_misc_data = true;
    return index;
  }

  const CHashFun *Callable(uint32_t value) const
  {
    const auto &node = coc.code[value];
    return !node.dim && (!node.cls || node.cls->ptr_stars_cnt == 1)
               ? node.fun_ptr
               : nullptr;
  }

  CHashClass *ScalarDerefClass(CRawType raw)
  {
    // PrsExpression2 permits explicit dereference of a scalar class.
    // Arithmetic nodes carry the result type selected by OptFixupBinaryOp1.
    for (const auto &type : internal_types_table)
      if (type.type == raw)
        return FindType(reinterpret_cast<const char *>(type.name),
                        cc.htc.hash_table_lst);
    return nullptr;
  }

  uint32_t Deref(uint32_t value, bool unary = false)
  {
    if (value == NO_IC)
      return NO_IC;
    const auto &node = coc.code[value];
    if (auto *signature = Callable(value))
      return Add({0, value, NO_IC, IC_HOLYC_TYPECAST, RT_I64, false, false,
                  true, NO_IC, node.cls, nullptr, signature});
    auto *cls = node.cls;
    if (unary && !cls && IsInt(node.type))
      cls = ScalarDerefClass(node.type);
    if (unary && cls && !cls->ptr_stars_cnt && IsInt(node.type))
      return coc.LValue(value, *cls);
    if (!cls || !cls->ptr_stars_cnt || !ClassComplete(*(cls - 1)))
      return NO_IC;
    return coc.LValue(value, *(cls - 1), node.dim ? node.dim->next : nullptr,
                      node.fun_ptr);
  }

  uint32_t Index(uint32_t base, unsigned depth)
  {
    const auto node = coc.code[base];
    auto *cls = node.cls;
    if (!cls || !cls->ptr_stars_cnt || !ClassComplete(*(cls - 1)))
      return NO_IC;
    Lex(state);
    auto index = Expression(PREC_ASSIGN + 1, depth + 1);
    if (index == NO_IC || cc.token != ']' || !TypeSize(coc.code[index].type))
      return NO_IC;
    Lex(state);
    if (coc.code[index].type == RT_F64)
      index = Add({0, index, NO_IC, IC_TO_I64, RT_I64, false, false, true});
    auto size = (cls - 1)->size * (node.dim ? node.dim->total_cnt : 1);
    auto offset =
        Add({0, index, Int(size), IC_MUL, RT_I64, false, false, true});
    auto address = Add({0, base, offset, IC_ADD, RT_I64, false, false, true});
    auto *remaining = node.dim ? node.dim->next : nullptr;
    const auto value = coc.LValue(address, *(cls - 1), remaining, node.fun_ptr);
    if (remaining && value != NO_IC)
      coc.code[value].subarray = true;
    return value;
  }

  uint32_t Member(uint32_t value)
  {
    if (cc.token == TK_DEREFERENCE) {
      // PrsUnaryModifier in the reference changes the class on a
      // pointer-update value before selecting the member. The reference
      // increment/decrement emitter sees a non-pointer class and uses one byte.
      auto &base=coc.code[value];
      if ((base.code==IC__PP || base.code==IC__MM ||
           base.code==IC_PP_ || base.code==IC_MM_) && base.cls &&
          base.cls->ptr_stars_cnt==1)
        base.data=1;
      value = Deref(value);
    }
    if (!IsLValue(value))
      return NO_IC;
    if (Lex(state) != TK_IDENT)
      return Error("Invalid member at ");
    const auto node = coc.code[value];
    auto *member = MemberFind(cc.cur_str, node.cls);
    if (!member)
      return Error("Invalid member at ");
    Lex(state);
    auto address = node.left;
    if (member->offset)
      address = Add({0, address, Int(member->offset), IC_ADD, RT_I64, false,
                     false, true});
    return coc.LValue(address, *member->member_class, member->dim.next,
                      FunPtrBase(member->fun_ptr));
  }

  uint32_t IncDec(uint32_t value, bool inc, bool prefix)
  {
    if (!IsLValue(value))
      return NO_IC;
    const auto node = coc.code[value];
    if (!TypeSize(node.type))
      return NO_IC;
    auto step = node.cls && node.cls->ptr_stars_cnt ? (node.cls - 1)->size : 1;
    // BackB.HC::ICPreIncDec/ICPostIncDec use the pointee size, even zero.
    auto op = prefix ? (inc ? IC__PP : IC__MM) : (inc ? IC_PP_ : IC_MM_);
    return Add({static_cast<uint64_t>(step), value, NO_IC, op, node.type, false,
                false, true, NO_IC, node.cls});
  }

  uint32_t Term(unsigned depth, CPrsPrec &expr, CPrsParen &paren)
  {
    auto value = UnaryTerm(depth, expr, paren);
    while (value != NO_IC && (cc.token == '[' || cc.token == '(' ||
                              cc.token == '.' || cc.token == TK_DEREFERENCE)) {
      paren.postfix = true;
      if (cc.token == '[')
        value = Index(value, depth);
      else if (cc.token == '(') {
        if (auto *signature = Callable(value))
          value = PrsFunCall(*signature, depth, CS_INDIRECT, value);
        else
          value = PrsCastValue(state, coc, value, depth);
      } else
        value = Member(value);
    }
    if (value != NO_IC &&
        (cc.token == TK_PLUS_PLUS || cc.token == TK_MINUS_MINUS)) {
      paren.postfix = true;
      auto token = cc.token;
      Lex(state);
      return IncDec(value, token == TK_PLUS_PLUS, false);
    }
    return value;
  }

  uint32_t UnaryTerm(unsigned depth, CPrsPrec &expr, CPrsParen &paren)
  {
    if (depth >= PRS_STK_MAX)
      return NO_IC;
    int64_t token = cc.token;
    if (token == TK_PLUS_PLUS || token == TK_MINUS_MINUS) {
      paren.prefix = true;
      Lex(state);
      // PrsExp.HC consumes PREINC/PREDEC in PE_DEREFERENCE before it
      // applies pending explicit unary dereferences. A call result cannot
      // consume the update, and a postfix update has already consumed it.
      unsigned dereferences=0;
      while (cc.token=='*') {
        if (depth+1+dereferences>=PRS_STK_MAX)
          return NO_IC;
        ++dereferences;
        Lex(state);
      }
      auto value=Term(depth+1+dereferences,expr,paren);
      if (!dereferences || IsLValue(value))
        value=IncDec(value,token==TK_PLUS_PLUS,true);
      while (dereferences && value!=NO_IC) {
        value=Deref(value,true);
        --dereferences;
      }
      return value;
    }
    if (token == '&' || token == '*') {
      paren.prefix = true;
      Lex(state);
      if (token == '&' && cc.token == TK_IDENT && !cc.local_var_entry &&
          cc.hash_entry && (cc.hash_entry->type & HTT_FUN)) {
        auto *callee = reinterpret_cast<const CHashFun *>(cc.hash_entry);
        if (!(callee->cls.flags & FF_INTERNAL)) {
          if (!callee->exe_addr && callee != fun &&
              !(cc.flags & CCF_AOT_COMPILE))
            return NO_IC;
          Lex(state);
          return Add({reinterpret_cast<uintptr_t>(callee), NO_IC, NO_IC,
                      IC_ADDR, RT_I64, false, false, true, NO_IC, nullptr,
                      nullptr, callee});
        }
      }
      auto value = Term(depth + 1, expr, paren);
      if (token == '*')
        return Deref(value, true);
      // Array expressions already carry the address of their first element.
      if (value != NO_IC && coc.code[value].dim)
        return value;
      if (value == NO_IC)
        return NO_IC;
      const auto node = coc.code[value];
      const bool lvalue=IsLValue(value);
      auto *cls=node.cls;
      if (!lvalue) {
        if (node.code!=IC_IMM_I64)
          return NO_IC;
        // HolyC preserves an integer literal's bits when taking its address.
        if (!cls)
          cls=FindType(node.type==RT_U64 ? "U64" : "I64",cc.htc.hash_table_lst);
      }
      if (!cls || cls->ptr_stars_cnt == PTR_STARS_NUM)
        return NO_IC;
      auto address = PrsTypeCast(coc, lvalue ? node.left : value, *(cls + 1));
      if (address != NO_IC)
        coc.code[address].fun_ptr = node.fun_ptr;
      return address;
    }
    if (token == '(') {
      Lex(state);
      bool macro = cc.lex_include_stk->flags & LFSF_DEFINE;
      CPrsPrec inner;
      uint32_t value = Expression(PREC_ASSIGN + 1, depth + 1, inner);
      if (value == NO_IC)
        return NO_IC;
      if (cc.token != ')')
        return Error("Missing ')' at ");
      if (!macro)
        paren.prec = inner.max;
      coc.code[value].grouped = true;
      Lex(state);
      return value;
    }
    if (token == '+' || token == '-' || token == '!' || token == '~') {
      paren.prefix = true;
      Lex(state);
      uint32_t value = Term(depth + 1, expr, paren);
      if (value == NO_IC || token == '+')
        return value;
      // Unary minus binds after power and before shifts.
      if (token == '-' && cc.token == CH_BACKTICK) {
        auto op = PrsBinaryOp(CH_BACKTICK);
        PrsParen(expr, paren, op);
        paren.prec = 0;
        value = Binary(value, op, depth + 1, expr);
      }
      if (value == NO_IC)
        return NO_IC;
      auto type = coc.code[value].type;
      if (!TypeSize(type))
        return NO_IC;
      // OptPass012.HC uses the signed peer for runtime unsigned negation.
      // Preserve the existing literal folding path until its cast semantics match.
      if (token == '-' && IsUnsigned(type) &&
          (type == RT_U64 || coc.code[value].runtime))
        type = static_cast<CRawType>(type - 1);
      auto op = token == '-' ? IC_UNARY_MINUS : token == '!' ? IC_NOT : IC_COM;
      return Add(
          {0, value, NO_IC, op, type, false, false, coc.code[value].runtime});
    }
    if ((token == '$' || token == TK_IDENT) &&
        (cc.flags & CCF_ASM_EXPRESSIONS)) {
      uint64_t value;
      if (AsmExpressionValue(state, value)) {
        Lex(state);
        return Int(value);
      }
    }
    if (token == '$' && (cc.flags & CCF_CLASS_DOL_OFFSET)) {
      auto offset = cc.class_dol_offset;
      Lex(state);
      return Int(offset);
    }
    if (token == '$' && !(cc.flags & CCF_ASM_EXPRESSIONS)) {
      auto *byte = FindType("U8", cc.htc.hash_table_lst);
      Lex(state);
      return byte ? Add({0, NO_IC, NO_IC, IC_RIP, RT_I64, false, false, true,
                         NO_IC, byte + 1}) : NO_IC;
    }
    if (token == TK_I64 || token == TK_CHAR_CONST || token == TK_INS_BIN_SIZE) {
      auto bits = static_cast<uint64_t>(cc.cur_i64);
      auto type = cc.cur_i64 < 0 ? RT_U64 : RT_I64;
      Lex(state);
      return Add({bits, NO_IC, NO_IC, IC_IMM_I64, type, false, false, false});
    }
    if (token == TK_F64) {
      auto bits = cc.cur_f64;
      Lex(state);
      return Add({bits, NO_IC, NO_IC, IC_IMM_F64, RT_F64, false, false, false});
    }
    if ((token == TK_STR || token == TK_INS_BIN) && strings) {
      size_t size = 0;
      auto *byte = reinterpret_cast<CHashClass *>(
          HashFind("U8", cc.htc.hash_table_lst, HTT_INTERNAL_TYPE));
      if (!byte)
        return NO_IC;
      const auto line=ICLine(&cc);
      char *text;
      if (token == TK_INS_BIN) {
        text = const_cast<char *>(cc.cur_str);
        size = cc.cur_str_len;
        cc.cur_str = nullptr;
        cc.cur_str_len = 0;
        Lex(state);
      } else
        text=LexExtStr(cc,size);
      auto value=StringConst(text,size,byte+1);
      if (value!=NO_IC)
        coc.code[value].line_num=line;
      return value;
    }
    if (token == TK_IDENT && cc.local_var_entry) {
      const auto *member = cc.local_var_entry;
      if (!(member->flags & MLF_STATIC) && !fun)
        return NO_IC;
      Lex(state);
      return coc.LocalLValue(*member);
    }
    if (token == TK_IDENT && !cc.hash_entry && !(cc.flags & CCF_ASM_EXPRESSIONS))
      return Error("Invalid lval at ");
    if (token == TK_IDENT && cc.hash_entry) {
      auto *hash = cc.hash_entry;
      if (hash->type & HTT_KEYWORD) {
        auto keyword = reinterpret_cast<CHashGeneric *>(hash)->user_data0;
        if (keyword == KW_DEFINED)
          return Defined();
        if (keyword == KW_SIZEOF || keyword == KW_OFFSET) {
          uint64_t result;
          return PrsSizeOf(state, keyword == KW_OFFSET, result) ? Int(result) : NO_IC;
        }
      }
      if (hash->type & HTT_CLASS) {
        uint64_t result;
        if (PrsOffsetOf(state,result))
          return Int(result);
        state.expression_error=true;
        return NO_IC;
      }
      if (hash->type & HTT_EXPORT_SYS_SYM) {
        auto *sym = reinterpret_cast<const CHashExport *>(hash);
        if (hash->type & (HTF_IMPORT | HTF_UNRESOLVED))
          return NO_IC;
        bool reloc = cc.aot && (cc.flags & CCF_AOT_COMPILE) &&
                     !(hash->type & HTF_IMM);
        Lex(state);
        return Add({reloc ? reinterpret_cast<uintptr_t>(sym) : sym->val,
                    NO_IC, NO_IC, reloc ? IC_ASM_ADDR : IC_IMM_I64,
                    RT_I64, false, false, reloc});
      }
      if (hash->type & HTT_FUN)
        return PrsFunCall(*reinterpret_cast<CHashFun *>(hash), depth);
      if (hash->type & HTT_GLBL_VAR) {
        auto *var = reinterpret_cast<CHashGlblVar *>(hash);
        auto *cls = var->var_class;
        bool aot = cc.aot && (cc.flags & CCF_AOT_COMPILE);
        if (cls && (TypeSize(static_cast<CRawType>(cls->raw_type)) ||
                    IsVoid(static_cast<CRawType>(cls->raw_type))) &&
            (var->data_addr ||
             (aot ? var->flags & (GVF_IMPORT | GVF_DATA_HEAP)
                  : var->flags & GVF_EXTERN))) {
          Lex(state);
          auto address = Add({reinterpret_cast<uintptr_t>(var), NO_IC, NO_IC,
                              IC_GLBL_ADDR, RT_I64, false, false, true});
          return coc.LValue(address, *cls, var->dim.next,
                            FunPtrBase(var->fun_ptr));
        }
      }
    }
    return Error("Missing expression at ");
  }

  void PrsParen(CPrsPrec &expr, const CPrsParen &paren, CBinaryOp right)
  {
    if (paren.prefix && expr.max < PREC_UNARY_PRE)
      expr.max = PREC_UNARY_PRE;
    if (!paren.prec || paren.postfix)
      return;
    if (paren.prefix) {
      if (paren.prec <= PREC_UNARY_PRE)
        ParenWarning(cc);
      return;
    }
    if (paren.prec <= PREC_UNARY_PRE + ASSOC_MASK) {
      ParenWarning(cc);
      return;
    }
    const auto inner = paren.prec & ~ASSOC_MASK;
    const auto left = expr.left & ~ASSOC_MASK;
    const auto right_prec = PrsBinaryPrec(right) & ~ASSOC_MASK;
    if (right.precedence)
      expr.warn_after_op = inner < left + (paren.prec & ASSOCF_RIGHT) &&
                           inner < right_prec + !(paren.prec & ASSOCF_RIGHT);
    else if (inner <=
             left - (paren.prec & ASSOCF_LEFT) - (expr.left & ASSOCF_LEFT))
      ParenWarning(cc);
  }

  uint32_t Binary(uint32_t left, CBinaryOp op, unsigned depth, CPrsPrec &expr)
  {
    const bool logical=op.code==IC_AND_AND || op.code==IC_OR_OR;
    auto logical_line=logical ? ICLine(&cc) : 0;
    auto end=coc.Count();
    Lex(state);
    // PrsExpression2 lexes past the incoming operator before PE_POP_HIGHER.
    // The recursive parser has already emitted that run of PrsAddOp nodes.
    if (expr.pop_first!=NO_IC) {
      auto line=ICLine(&cc);
      // For a && b && c the first IC_NOP1 after b precedes Lex.
      // OptBrZero uses that slot even though the value op comes later.
      auto &first=coc.code[expr.pop_first];
      if (logical && (first.code==IC_AND_AND || first.code==IC_OR_OR))
        first.data|=uint64_t(logical_line)<<32;
      for (auto i=expr.pop_first;i<end;i++)
        coc.code[i].line_num=line;
      expr.pop_first=NO_IC;
      if (logical)
        logical_line=line;
    }
    if (expr.warn_after_op) {
      ParenWarning(cc);
      expr.warn_after_op = false;
    }
    expr.left = PrsBinaryPrec(op);
    if (expr.left > expr.max)
      expr.max = expr.left;
    const bool assignment = op.code == IC_ASSIGN || ICIsCompoundAssign(op.code);
    auto *left_cls = coc.code[left].cls;
    if (assignment && !AssignmentTarget(left))
      return Error("Invalid lval at ");
    uint32_t right = Expression(op.precedence, depth + 1, expr);
    if (right == NO_IC)
      return NO_IC;
    if (!TypeSize(coc.code[left].type) || !TypeSize(coc.code[right].type))
      return NO_IC;
    if (expr.pop_first==NO_IC)
      expr.pop_first=coc.Count();
    if (assignment) {
      auto *cls = coc.code[left].cls;
      if ((op.code == IC_ADD_EQU || op.code == IC_SUB_EQU) && cls &&
          cls->ptr_stars_cnt && (cls - 1)->size != 1) {
        auto scale = Int((cls - 1)->size);
        auto type = coc.code[right].type == RT_F64 ? RT_F64 : RT_I64;
        right = Add({0, right, scale, IC_MUL, type, false, false, true});
        if (right == NO_IC)
          return NO_IC;
      }
      return Add({0, left, right, op.code, coc.code[left].type, false, false,
                  true, NO_IC, cls});
    }
    // PrsExpression2 replaces the final dereference with IC_NOP1 before
    // PE_POP_HIGHER reduces pending arithmetic. The resulting integer is
    // the address of the assignment, with offsets measured in bytes.
    if ((op.code == IC_SHL || op.code == IC_SHR ||
         (IC_MUL <= op.code && op.code <= IC_SUB)) &&
        AssignmentTarget(right) &&
        PrsBinaryOp(cc.token).precedence == PREC_ASSIGN &&
        IsInt(coc.code[left].type) && !(left_cls && left_cls->ptr_stars_cnt)) {
      auto *cls = FindType("I64", cc.htc.hash_table_lst);
      if (!cls)
        return NO_IC;
      auto addr = Add(
          {0, left, coc.code[right].left, op.code, RT_I64, false, false, true});
      return coc.LValue(addr, *cls);
    }
    auto value=PrsBinaryValue(coc, cc.htc.hash_table_lst, left, right, op.code);
    if (value!=NO_IC && logical_line)
      coc.code[value].data=logical_line;
    return value;
  }

  uint32_t Expression(unsigned max_prec, unsigned depth)
  {
    CPrsPrec expr;
    return Expression(max_prec, depth, expr);
  }

  uint32_t Expression(unsigned max_prec, unsigned depth, CPrsPrec &expr)
  {
    CPrsParen paren;
    auto left = Term(depth, expr, paren);
    if (left != NO_IC)
      PrsParen(expr, paren, PrsBinaryOp(cc.token));
    while (left != NO_IC) {
      auto op = PrsBinaryOp(cc.token);
      if (!op.precedence || op.precedence > max_prec ||
          (op.precedence == max_prec && !op.right_assoc))
        break;
      left = Binary(left, op, depth, expr);
    }
    if (cc.token == '(' || cc.token == '[' || cc.token == '.' ||
        cc.token == TK_DEREFERENCE || cc.token == TK_PLUS_PLUS ||
        cc.token == TK_MINUS_MINUS)
      return NO_IC;
    return left;
  }

  CCmpState &state;
  CCmpCtrl &cc;
  CCodeCtrl &coc;
  const CHashFun *fun;
  bool strings;
};

uint32_t PrsExpression(CCmpState &state, CCodeCtrl &coc)
{
  CPrsStk ps(state,coc,state.cc.htc.fun,true);
  return ps.Parse();
}

uint32_t PrsLocalAssignment(CCmpState &state,CCodeCtrl &coc,const CMemberLst &member)
{
  CPrsStk ps(state,coc,state.cc.htc.fun,true);
  return ps.ParseLocalAssignment(member);
}

uint32_t PrsVarExpression(CCmpState &state, CCodeCtrl &coc)
{
  CPrsStk ps(state, coc, nullptr, true);
  return ps.Parse();
}

uint32_t PrsPrint(CCmpState &state, CCodeCtrl &coc)
{
  CPrsStk ps(state,coc,state.cc.htc.fun,true);
  return ps.PrsPrint();
}

CRawType PrsStmtResultType(const CIntermediateCode &node)
{
  const auto type=node.type;
  // LexStmt2Bin reports narrow values and standalone unsigned calls as I64.
  if ((IsInt(type) && TypeSize(type)<8) || (node.code==IC_CALL && type==RT_U64))
    return RT_I64;
  return type;
}

// AOT literal expressions can be evaluated in the compiling task without
// resolving unfinished module symbols or accessing module storage.
static bool AOTLiteralExpression(const CCodeCtrl &coc)
{
  if (!coc.has_misc_data)
    return false;
  for (uint32_t i=0;i<coc.Count();i++)
    switch (coc.code[i].code) {
    case IC_IMM_I64: case IC_IMM_F64: case IC_STR_CONST:
    case IC_ADD: case IC_SUB: case IC_MUL: case IC_ADD_CONST: case IC_SUB_CONST:
    case IC_HOLYC_TYPECAST: case IC_TO_I64: case IC_TO_F64:
      break;
    default:
      return false;
    }
  return true;
}

static uint8_t *LexExpressionBin(CCmpState &state, CRawType &type, bool convert,
                                 bool statement = false, bool strings = false,
                                 CAOT *aot = nullptr, size_t *size = nullptr)
{
  auto &cc=state.cc;
  CCodeCtrl coc;
  CPrsStk ps(state, coc, nullptr, statement || strings);
  auto root = ps.Parse();
  while (true) {
    if (root == NO_IC || coc.code[root].type == RT_AGGREGATE)
      return nullptr;
    if ((cc.flags & CCF_AOT_COMPILE) && !aot &&
        (coc.code[root].runtime || coc.has_misc_data) &&
        !AOTLiteralExpression(coc))
      return nullptr;
    if (!statement || cc.token!=',')
      break;
    do
      Lex(state);
    while (cc.token==',');
    if (cc.token==';' || cc.token==TK_EOF)
      break;
    coc.Append(IC_END_EXP,root);
    root=cc.token==TK_STR || cc.token==TK_CHAR_CONST ? ps.PrsPrint() : ps.Parse();
  }
  if (!convert)
    type=statement ? PrsStmtResultType(coc.code[root]) : coc.code[root].type;
  auto *machine = COCCompile(coc, root, type, nullptr, aot, size);
  if (machine && coc.has_misc_data)
    cc.flags |= CCF_HAS_MISC_DATA;
  return machine;
}

static uint8_t *LexExpression2Bin(CCmpState &state,CRawType &type)
{
  return LexExpressionBin(state,type,false,false,true);
}

uint8_t *LexExpression2Bin(CCmpCtrl &cc,CRawType &type)
{
  CCmpState state{cc};
  return LexExpression2Bin(state,type);
}

extern "C" uint8_t *LexExpression2BinCpp(CCmpCtrl &cc,int64_t *_type)
{
  CRawType type;
  auto *machine_code=LexExpression2Bin(cc,type);
  if (machine_code && _type)
    *_type=type;
  return machine_code;
}

extern "C" uint64_t IsLexExpression2BinCpp(CCmpCtrl &cc,uint8_t **_machine_code)
{
  return (*_machine_code=LexExpression2BinCpp(cc,nullptr))!=nullptr;
}

uint8_t *LexStatementExpression2Bin(CCmpState &state, CRawType &type,
                                    CAOT *aot, size_t *size)
{
  return LexExpressionBin(state, type, false, true, false, aot, size);
}

uint8_t *LexTypedExpression2Bin(CCmpState &state, CRawType type, bool strings)
{
  return LexExpressionBin(state, type, true, false, strings);
}

bool LexExpression(CCmpState &state, uint64_t &result)
{
  CRawType type;
  auto *machine_code = LexExpression2Bin(state, type);
  if (!machine_code)
    return false;
  auto okay = CmpCall(state, machine_code, result);
  Free(machine_code);
  return okay;
}

bool LexAsmCall(CCmpState &state, const CHashFun &fun, CRawType &type, uint64_t &result)
{
  auto &cc = state.cc;
  auto *aot = cc.flags & CCF_AOT_COMPILE ? cc.aot : nullptr;
  CCodeCtrl coc;
  CPrsStk ps(state, coc, nullptr, true);
  // The assembler owns relocations outside the call. Its arguments must
  // already be meaningful in the task running the compiler.
  const auto asm_flag = cc.flags & CCF_ASM_EXPRESSIONS;
  cc.flags &= ~asm_flag;
  auto root = ps.ParseAsmCall(fun);
  cc.flags |= asm_flag;
  if (root == NO_IC || cc.token == TK_ERROR || !TypeSize(coc.code[root].type))
    return false;
  for (uint32_t i = 0; i < coc.Count(); ++i) {
    const auto &node = coc.code[i];
    if (node.code == IC_CALL || node.code == IC_ADDR) {
      auto *target = reinterpret_cast<const CHashFun *>(node.data);
      if (!target->exe_addr || (target->cls.sym.hash.type & HTF_UNRESOLVED) ||
          (aot && (AOTBinBlkFind(*aot, target) ||
                      (target->cls.flags & FF__EXTERN && target->ext_lst))))
        return false;
    } else if (node.code == IC_GLBL_ADDR) {
      auto *var = reinterpret_cast<const CHashGlblVar *>(node.data);
      if (!var->data_addr || (var->sym.hash.type & HTF_UNRESOLVED) ||
          (aot && (AOTBinBlkFind(*aot, var) ||
                      ((var->flags & GVF_ALIAS) &&
                       HashSingleTableFind(var->sym.hash.str, cc.htc.glbl_hash_table,
                                           HTT_GLBL_VAR) == &var->sym.hash))))
        return false;
    }
  }
  type = coc.code[root].type;
  auto *machine = COCCompile(coc, root, type);
  if (!machine)
    return false;
  bool okay = CmpCall(state, machine, result);
  Free(machine);
  return okay;
}

static uint64_t LexExpressionValue(CCmpState &state, CRawType &type)
{
  auto *code=LexExpression2Bin(state, type);
  if (!code)
    return 0;
  uint64_t value;
  bool okay=CmpCall(state, code, value);
  Free(code);
  if (!okay)
    RaiseHolyC(state.jit_exception);
  return value;
}

extern "C" uint64_t LexExpressionCpp(CCmpCtrl &cc)
{
  CRawType type=RT_I64;
  CCmpState state{cc};
  return LexExpressionValue(state,type);
}

extern "C" int64_t LexExpressionI64Cpp(CCmpCtrl &cc)
{
  CRawType type=RT_I64;
  CCmpState state{cc};
  auto value=LexExpressionValue(state, type);
  return type==RT_F64 ? F64ToI64(value, 0x0C00) : value;
}

extern "C" uint64_t LexExpressionF64Cpp(CCmpCtrl &cc)
{
  CRawType type=RT_I64;
  CCmpState state{cc};
  auto value=LexExpressionValue(state, type);
  return type==RT_F64 ? value : F64FromI64(value);
}
