#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"

extern "C" void PrintWarnCpp(const char *fmt, int64_t argc, const uint64_t *argv,
                             const uintptr_t *frame);

static bool PrsClassBody(CCmpState &state, CHashClass &owner, bool overlay,
                         unsigned depth)
{
  auto &cc=state.cc;
  if (depth == 127 || (cc.token != '{' && cc.token != '('))
    return false;
  auto origin = owner.size;
  cc.class_dol_offset = origin;
  for (Lex(state); cc.token != '}' && cc.token != ')';) {
    if (cc.token == ';') {
      Lex(state);
      continue;
    }
    if (cc.token == '$') {
      if (Lex(state) != '=')
        return false;
      Lex(state);
      uint64_t value;
      if (!LexExpression(state, value) || cc.token != ';')
        return false;
      auto offset = static_cast<int64_t>(value);
      if (offset < INT32_MIN || offset > INT32_MAX)
        return false;
      if (-offset > owner.neg_offset)
        owner.neg_offset = -offset;
      (overlay ? origin : owner.size) = cc.class_dol_offset = offset;
      Lex(state);
      continue;
    }
    if (PrsKeyWord(cc) == KW_UNION) {
      Lex(state);
      if (!PrsClassBody(state, owner, true, depth + 1))
        return false;
      cc.class_dol_offset = overlay ? origin : owner.size;
      Lex(state);
      continue;
    }
    auto *base = PrsClass(cc);
    if (!base)
      return false;
    do {
      Lex(state);
      CPrsDeclarator decl;
      if (!PrsType(state, base, decl) || !decl.name)
        return false;
      auto *cls = decl.cls;
      if (!ClassComplete(*cls))
        return false;
      auto offset = overlay ? origin : owner.size;
      auto *member = MemberAdd(owner, decl.name, *cls, offset, &state);
      if (!member)
        return false;
      decl.Bind(*member);
      if (!PrsArrayDims(state, member->dim, cls->size))
        return false;
      member->size = cls->size * member->dim.total_cnt;
      if (offset > INT32_MAX - member->size)
        return false;
      auto end = offset + member->size;
      if (end > owner.size)
        owner.size = end;
      cc.class_dol_offset = overlay ? origin : owner.size;
      if (!PrsMemberMeta(state, *member))
        return false;
    } while (cc.token == ',');
    if (cc.token == '}' || cc.token == ')')
      break;
    if (cc.token != ';')
      return false;
    Lex(state);
  }
  return true;
}

CHashClass *PrsClassDef(CCmpState &state, bool overlay, bool forward,
                        uint32_t visibility, CHashClass *fwd)
{
  auto &cc=state.cc;
  auto *table = cc.htc.glbl_hash_table;
  if (!table || Lex(state) != TK_IDENT)
    return nullptr;
  auto *cls = forward ? nullptr : reinterpret_cast<CHashClass *>(
      HashSingleTableFind(cc.cur_str, table, HTT_CLASS));
  bool reuse = cls && (cls->flags & CF_EXTERN);
  if (reuse && !fwd)
    fwd = cls->fwd_class;
  if (reuse)
    for (auto *link = fwd; link; link = link->fwd_class)
      if (link == cls)
        return nullptr;
  if (reuse && cls->sym.hash.use_cnt < 3)
    UnusedExternWarning(cc, *cls);
  if (!reuse) {
    cls = PrsClassNew();
    if (!cls)
      return nullptr;
    cls->sym.hash.str = cc.cur_str;
    cc.cur_str = nullptr;
    cls->flags = CF_EXTERN;
    HashAdd(&cls->sym.hash, table);
  }
  // Keep the declaration site, even if the body spans other source files.
  CHashSrcSym source{};
  HashSrcFileSetCpp(&cc, &source, !forward && cc.last_U16 == '\n' ? -1 : 0);
  auto set_source = [&] {
    if (!source.src_link)
      return;
    Free(const_cast<char *>(cls->sym.src_link));
    Free(const_cast<char *>(cls->sym.idx));
    cls->sym.src_link = source.src_link;
    cls->sym.idx = source.idx;
    cls->sym.hash.type |= source.hash.type & HTF_PRIVATE;
  };
  Lex(state);
  if (forward && cc.token == ';') {
    cls->fwd_class = fwd;
    set_source();
    return cls;
  }
  bool okay = !forward;
  if (okay && cc.token == ':') {
    Lex(state);
    auto *base = PrsClass(cc);
    okay = base && ClassComplete(*base) &&
           (base->sym.hash.type & HTT_CLASS);
    if (okay) {
      cls->base_class = base;
      cls->size = base->size;
      Lex(state);
    }
  }
  auto old_flag = cc.flags & CCF_CLASS_DOL_OFFSET;
  auto old_offset = cc.class_dol_offset;
  cc.flags |= CCF_CLASS_DOL_OFFSET;
  okay = okay && PrsClassBody(state, *cls, overlay, 0);
  cls->size += cls->neg_offset;
  okay = okay && cls->size >= 0 && cls->size <= INT32_MAX;
  cc.flags = (cc.flags & ~CCF_CLASS_DOL_OFFSET) | old_flag;
  cc.class_dol_offset = old_offset;
  if (!okay) {
    Free(const_cast<char *>(source.src_link));
    Free(const_cast<char *>(source.idx));
    if (reuse) {
      ClassMemberLstDel(cls);
      cls->base_class = nullptr;
      cls->neg_offset = 0;
    } else {
      HashRemove(&cls->sym.hash, table);
      HashDel(&cls->sym.hash);
    }
    return nullptr;
  }
  cls->fwd_class = fwd;
  cls->flags &= ~CF_EXTERN;
  cls->sym.hash.type |= visibility;
  set_source();
  Lex(state);
  return cls;
}

struct CSwitchCase
{
  CSwitchCase *next;
  int64_t lo, hi;
  uint32_t label;
};

struct CSwitchParse
{
  ~CSwitchParse()
  {
    while (cases) {
      auto *c = cases;
      cases = c->next;
      Free(c);
    }
  }

  CSwitchCase *cases = nullptr;
  int64_t lo = INT64_MAX, hi = INT64_MIN, previous = INT64_MIN;
  uint32_t dft, brk;
  bool has_default = false;
};

struct CSubSwitch
{
  const CSubSwitch *parent;
  uint32_t start, brk;
};

class CPrsStmt
{
public:
  CPrsStmt(CCmpState &state, CCodeCtrl &coc) : state(state), cc(state.cc), coc(coc)
  {
    coc.cmp=&cc;
    if (cc.htc.fun) {
      leave = coc.LabelNew();
      if (leave != NO_IC)
        coc.enter_line = coc.code[leave].line_num;
    }
  }

  bool Body()
  {
    if (!Block(0, NO_IC))
      return false;
    if (cc.htc.fun->return_class->size && !has_return)
      LexWarn(cc, "Function should return val ");
    coc.Append(leave);
    return !coc.failed;
  }

  bool Statement(unsigned depth, uint32_t brk, bool semicolon = true)
  {
    if (depth >= 127)
      return false;
    do {
      while (cc.token==',')
        Lex(state);
      if (cc.token <= TK_EOF || coc.failed || !StatementOne(depth, brk, semicolon))
        return false;
    } while (cc.token==',');
    return true;
  }

private:
  bool StatementOne(unsigned depth, uint32_t brk, bool semicolon)
  {
    if (cc.token == ';')
      return !semicolon || Consume(';');
    if (cc.token == '{')
      return Block(depth, brk) && Consume('}');
    if (auto *cls = PrsClass(cc))
      return cc.htc.fun && PrsLocal(*cc.htc.fun, cls);
    auto keyword = PrsKeyWord(cc);
    switch (keyword) {
    case KW_CLASS:
    case KW_UNION:
      return cc.htc.fun &&
             PrsClassDef(state, keyword == KW_UNION, false, 0) && PrsSemicolon(semicolon);
    case KW_LOCK: {
      Lex(state);
      ++coc.lock_cnt;
      bool okay = Statement(depth + 1, NO_IC);
      --coc.lock_cnt;
      return okay;
    }
    case KW_ASM:
      return cc.htc.fun && PrsAsmBlk(state, cc.aot, &coc);
    case KW_STATIC:
      Lex(state);
      if (auto *cls = PrsClass(cc))
        return cc.htc.fun && PrsLocal(*cc.htc.fun, cls, true);
      return false;
    case KW_REG:
    case KW_NOREG: {
      int8_t reg = REG_UNDEF;
      if (!cc.htc.fun || !PrsReg(state, reg))
        return false;
      if (auto *cls = PrsClass(cc))
        return PrsLocal(*cc.htc.fun, cls, false, reg);
      return false;
    }
    case KW_TRY:
      Lex(state);
      return PrsTryBlk(depth);
    case KW_IF:
      Lex(state);
      return PrsIf(depth, brk);
    case KW_FOR:
    case KW_WHILE:
    case KW_DO:
      Lex(state);
      return PrsLoop(keyword, depth);
    case KW_SWITCH:
      return PrsSwitch(depth);
    case KW_BREAK:
      Lex(state);
      if (brk == NO_IC) {
        state.parse_error = "'break' not allowed\n";
        return false;
      }
      coc.Append(IC_JMP, NO_IC, brk);
      return PrsSemicolon(semicolon);
    case KW_GOTO:
      return cc.htc.fun && PrsGoTo(semicolon);
    case KW_NO_WARN:
      Lex(state);
      return PrsNoWarn() && PrsSemicolon(semicolon);
    case KW_RETURN:
      if (leave == NO_IC || !PrsUntry(try_cnt))
        return false;
      if (Lex(state) == ';') {
        if (cc.htc.fun->return_class->size)
          LexWarn(cc, "Function should return val ");
        coc.Append(IC_RETURN_VAL, NO_IC, leave);
      } else {
        if (!cc.htc.fun->return_class->size)
          LexWarn(cc, "Function should NOT return val ");
        auto value = PrsExpression(state, coc);
        if (value == NO_IC || coc.code[value].type == RT_AGGREGATE)
          return false;
        coc.Append(IC_RETURN_VAL, value, leave);
        has_return = true;
      }
      return PrsSemicolon(semicolon);
    default:
      if (cc.htc.fun && cc.token == TK_IDENT && !cc.local_var_entry) {
        if (IsAsmStatement(cc))
          return PrsAsmBlk(state, cc.aot, &coc, true);
        if (!cc.hash_entry)
          return PrsGoToLabel();
      }
      auto value = cc.token == TK_STR || cc.token == TK_CHAR_CONST
                       ? PrsPrint(state, coc)
                       : PrsExpression(state, coc);
      if (value == NO_IC)
        return false;
      coc.Append(IC_END_EXP, value);
      return PrsSemicolon(semicolon);
    }
  }

  bool PrsSemicolon(bool semicolon)
  {
    return !semicolon || cc.token==',' || Consume(';', "Missing ';' at");
  }

  bool PrsNoWarn()
  {
    while (cc.token == TK_IDENT) {
      auto *member = cc.local_var_entry;
      if (!member) {
        state.parse_error = "Expecting local var at ";
        return false;
      }
      member->flags |= MLF_NO_UNUSED_WARN;
      if (Lex(state) == ',')
        Lex(state);
      else if (cc.token != ';') {
        state.parse_error = "Expecting ',' at ";
        return false;
      }
    }
    return true;
  }

  bool Consume(int64_t token, const char *error = nullptr)
  {
    if (cc.token != token) {
      if (error)
        state.parse_error = error;
      return false;
    }
    return Lex(state) != TK_ERROR;
  }

  bool Block(unsigned depth, uint32_t brk)
  {
    if (!Consume('{'))
      return false;
    while (cc.token != '}')
      if (!Statement(depth + 1, brk))
        return false;
    return true;
  }

  const CHashFun *PrsExceptFun(const char *name)
  {
    auto *fun = reinterpret_cast<const CHashFun *>(
        HashFind(name, cc.htc.hash_table_lst, HTT_FUN));
    if (!fun || (!fun->exe_addr && !(cc.aot && (cc.flags & CCF_AOT_COMPILE) &&
                                     (fun->cls.flags & CF_EXTERN))))
      return nullptr;
    return fun;
  }

  bool PrsUntry(unsigned count)
  {
    if (!count)
      return true;
    auto *fun = PrsExceptFun("SysUntry");
    if (!fun)
      return false;
    auto call = coc.Add({reinterpret_cast<uintptr_t>(fun), NO_IC, 0, IC_CALL,
                         RT_U0, false, false, true});
    while (count--)
      coc.Append(IC_END_EXP, call);
    return !coc.failed;
  }

  bool PrsTryBlk(unsigned depth)
  {
    auto *fun = PrsExceptFun("SysTry");
    if (!fun || !FunPopsArgs(*fun))
      return false;
    auto lb_catch = coc.LabelNew(), lb_untry = coc.LabelNew();
    auto lb_done = coc.LabelNew();
    auto catch_start =
        coc.Add({0, NO_IC, lb_catch, IC_GET_LABEL, RT_I64, false, false, true});
    auto untry_start =
        coc.Add({0, NO_IC, lb_untry, IC_GET_LABEL, RT_I64, false, false, true});
    auto catch_arg =
        coc.Add({0, catch_start, NO_IC, IC_PUSH, RT_I64, false, false, false});
    auto args = coc.Add(
        {0, untry_start, catch_arg, IC_PUSH, RT_I64, false, false, false});
    auto setup = coc.Add({reinterpret_cast<uintptr_t>(fun), args, 2,
                          IC_CALL_TRY, RT_U0, false, false, true});
    coc.Append(IC_END_EXP, setup);

    ++try_cnt;
    if (!Statement(depth + 1, NO_IC))
      return false;
    if (PrsKeyWord(cc) != KW_CATCH) {
      state.parse_error = "Missing 'catch' at";
      return false;
    }
    coc.Append(lb_untry);
    if (!PrsUntry(1))
      return false;
    coc.Append(IC_JMP, NO_IC, lb_done);

    Lex(state);
    coc.Append(lb_catch);
    auto entry =
        coc.Add({0, NO_IC, NO_IC, IC_CATCH_ENTRY, RT_U0, false, false, false});
    coc.Append(entry);
    if (!Statement(depth + 1, NO_IC))
      return false;
    coc.Append(IC_RET, NO_IC, entry);
    coc.Append(lb_done);
    --try_cnt;
    return !coc.failed;
  }

  bool PrsGoTo(bool semicolon)
  {
    if (Lex(state) != TK_IDENT)
      return false;
    auto *label = coc.GoToLabelFind(cc.cur_str, true);
    if (!label || Lex(state) == TK_ERROR)
      return false;
    ++coc.code[label->ic].data;
    coc.Append(IC_JMP, NO_IC, label->ic);
    return PrsSemicolon(semicolon);
  }

  bool PrsGoToLabel()
  {
    auto *label = coc.GoToLabelFind(cc.cur_str, true);
    if (!label)
      return false;
    if (label->defined) {
      state.parse_error = "Duplicate goto label at ";
      return false;
    }
    // PrsStmt.HC binds the label while last_line_num still belongs to the name.
    label->defined = true;
    coc.Append(label->ic);
    Lex(state);
    return Consume(':', "Undefined identifier at ");
  }

  bool PrsLocal(CHashFun &fun, CHashClass *base, bool is_static = false,
                int8_t reg = REG_UNDEF)
  {
    bool first = true;
    do {
      Lex(state);
      CPrsDeclarator decl;
      CLexFile start;
      if (!is_static)
        decl.local_start=&start;
      decl.reg = reg;
      reg = REG_UNDEF;
      if (!PrsType(state, base, decl, 0, CPrsDeclScope::Local) || !decl.name ||
          !ClassComplete(*decl.cls))
        return false;
      auto *cls = decl.cls;
      auto *member = MemberAdd(fun.cls, decl.name, *cls, 0, &state,
                               first && !is_static);
      if (!member)
        return false;
      first = false;
      decl.Bind(*member);
      if (!PrsArrayDims(state, member->dim, cls->size))
        return false;
      if (is_static) {
        member->flags |= MLF_STATIC;
        member->reg = REG_NONE;
        auto *aot = cc.flags & CCF_AOT_COMPILE ? cc.aot : nullptr;
        auto *heap = aot ? CurrentTask()->data_heap : CurrentTask()->code_heap;
        member->static_data = PrsVarAlloc(state, *cls, member->dim, heap, 8);
        auto *data = member->static_data;
        if (!data)
          return false;
        member->size = cls->size * member->dim.total_cnt;
        CAOTBinBlk *slot = nullptr;
        if (aot) {
          // Reserve the slot before parsing the code or literals that initialize it.
          slot = AOTStore(*aot, data, nullptr, nullptr, member->size);
          if (!slot)
            return false;
        }
        if (!PrsVarInit(state, *cls, member->dim, data, slot))
          return false;
        if (slot)
          AOTFill(*slot, data);
        continue;
      }
      member->size = cls->size * member->dim.total_cnt;
      int64_t align = member->size >= 8   ? 8
                      : member->size >= 4 ? 4
                      : member->size >= 2 ? 2
                                          : 1;
      auto frame = (-fun.cls.size + member->size + align - 1) & -align;
      if (frame > INT32_MAX - 15)
        return false;
      member->offset = fun.cls.size = -frame;
      if (cc.token == '=') {
        // PrsVarLst replays the declarator as an assignment expression.
        // A callback starts at '(' and array brackets become subscripts.
        uint32_t assignment;
        if (member->fun_ptr || member->dim.next) {
          if (start.next!=cc.lex_include_stk || start.buf!=cc.lex_include_stk->buf)
            return false;
          LexRestorePosition(cc,start);
          cc.token=member->fun_ptr?'(':int64_t(TK_IDENT);
          cc.hash_entry=nullptr;
          cc.local_var_entry=member->fun_ptr?nullptr:MemberFind(member->str,&fun.cls);
          assignment=PrsExpression(state,coc);
        } else {
          // A plain name is already at '='. Use the same operator parser
          // without scanning the name again or backing up across includes.
          auto *target=MemberFind(member->str,&fun.cls);
          if (!target)
            return false;
          assignment=PrsLocalAssignment(state,coc,*target);
        }
        if (assignment==NO_IC)
          return false;
        member->use_cnt=0;
        coc.Append(IC_END_EXP,assignment);
      }
    } while (cc.token == ',');
    return Consume(';');
  }

  bool Condition(int64_t keyword, uint32_t target)
  {
    auto value = PrsExpression(state, coc);
    if (value == NO_IC || !TypeSize(coc.code[value].type))
      return false;
    // PrsFor emits the branch at the second semicolon. PrsDoWhile
    // emits it at ')' and binds the break label before advancing.
    if (keyword == KW_FOR)
      return OptBranch(coc, value, IC_BR_ZERO, target) &&
             Consume(';', "Missing ';' at");
    if (cc.token != ')') {
      state.parse_error = "Missing ')' at ";
      return false;
    }
    if (keyword == KW_DO)
      return OptBranch(coc, value, IC_BR_NOT_ZERO, target);
    return Lex(state) != TK_ERROR && OptBranch(coc, value, IC_BR_ZERO, target);
  }

  bool PrsIf(unsigned depth, uint32_t brk)
  {
    auto otherwise = coc.LabelNew();
    if (!Consume('(', "Expecting '(' at ") || !Condition(KW_IF, otherwise) ||
        !Statement(depth + 1, brk))
      return false;
    if (PrsKeyWord(cc) != KW_ELSE) {
      coc.Append(otherwise);
      return true;
    }
    Lex(state);
    auto done = coc.LabelNew();
    coc.Append(IC_JMP, NO_IC, done);
    coc.Append(otherwise);
    if (!Statement(depth + 1, brk))
      return false;
    coc.Append(done);
    return true;
  }

  bool PrsLoop(int64_t keyword, unsigned depth)
  {
    auto start = coc.LabelNew(), done = coc.LabelNew();
    if (keyword == KW_DO) {
      coc.Append(start);
      if (!Statement(depth + 1, done))
        return false;
      if (PrsKeyWord(cc) != KW_WHILE) {
        state.parse_error = "Missing 'while' at";
        return false;
      }
      Lex(state);
      if (!Consume('(', "Expecting '(' at ") || !Condition(keyword, start))
        return false;
      coc.Append(done);
      return Lex(state) != TK_ERROR && Consume(';', "Missing ';' at");
    } else {
      if (!Consume('(', "Expecting '(' at "))
        return false;
      if (keyword == KW_FOR && !Statement(depth + 1, NO_IC))
        return false;
      coc.Append(start);
      if (!Condition(keyword, done))
        return false;
      uint32_t step_first = NO_IC, step_last = NO_IC;
      if (keyword == KW_FOR) {
        if (cc.token != ')') {
          // Parse the increment before the body, then link it after the body.
          auto before = coc.last;
          if (!Statement(depth + 1, NO_IC, false) || coc.failed)
            return false;
          step_first = coc.code[before].next;
          step_last = coc.last;
          coc.code[before].next = NO_IC;
          coc.last = before;
        }
        if (!Consume(')', "Missing ')' at "))
          return false;
      }
      if (!Statement(depth + 1, done))
        return false;
      if (step_first != NO_IC) {
        coc.code[coc.last].next = step_first;
        coc.last = step_last;
      }
      coc.Append(IC_JMP, NO_IC, start);
    }
    coc.Append(done);
    return true;
  }

  bool SwitchValue(int64_t &value)
  {
    auto *machine = LexTypedExpression2Bin(state, RT_I64);
    if (!machine)
      return false;
    uint64_t bits;
    bool okay = CmpCall(state, machine, bits);
    Free(machine);
    if (okay)
      value = static_cast<int64_t>(bits);
    return okay;
  }

  void SubSwitchCalls(const CSubSwitch *sub)
  {
    if (!sub)
      return;
    SubSwitchCalls(sub->parent);
    if (sub->start != NO_IC)
      coc.Append(IC_SUB_CALL, NO_IC, sub->start);
  }

  bool PrsSwitchCase(CSwitchParse &sw, const CSubSwitch *sub, bool dft)
  {
    auto label = dft ? sw.dft : coc.LabelNew(1);
    auto fallthrough = sub ? coc.LabelNew() : NO_IC;
    if (sub)
      coc.Append(IC_JMP, NO_IC, fallthrough);
    Lex(state);
    coc.Append(label);
    if (dft) {
      if (sw.has_default || !Consume(':', "Expecting ':' at "))
        return false;
      sw.has_default = true;
    }
    SubSwitchCalls(sub);
    coc.Append(fallthrough);
    if (dft)
      return !coc.failed;

    int64_t lo, hi;
    if (cc.token == ':') {
      if (sw.previous == INT64_MAX)
        return false;
      lo = sw.previous == INT64_MIN ? 0 : sw.previous + 1;
    } else if (!SwitchValue(lo))
      return false;
    hi = lo;
    if (cc.token == TK_ELLIPSIS) {
      Lex(state);
      if (!SwitchValue(hi))
        return false;
    }
    if (!Consume(':', "Expecting ':' at "))
      return false;
    if (lo > hi) {
      auto t = lo;
      lo = hi;
      hi = t;
    }
    auto *entry = reinterpret_cast<CSwitchCase *>(
        MAlloc(sizeof(CSwitchCase), CurrentTask()->data_heap));
    if (!entry)
      return false;
    *entry = {sw.cases, lo, hi, label};
    sw.cases = entry;
    if (lo < sw.lo)
      sw.lo = lo;
    if (hi > sw.hi)
      sw.hi = hi;
    sw.previous = hi;
    return !coc.failed;
  }

  bool PrsSubSwitch(CSwitchParse &sw, unsigned depth, const CSubSwitch *parent)
  {
    if (depth >= 127)
      return false;
    Lex(state);
    if (!Consume(':', "Expecting ':' at "))
      return false;
    CSubSwitch sub{parent, NO_IC, coc.LabelNew(1)};
    auto keyword = PrsKeyWord(cc);
    if (keyword == KW_CASE || keyword == KW_DFT || keyword == KW_START ||
        keyword == KW_END) {
      // PrsSwitch keeps the label even when the empty prefix needs no
      // CALL. Its line can be the next nested start token.
      coc.Append(coc.LabelNew());
    } else {
      auto fallthrough = coc.LabelNew();
      auto jump =
          coc.Add({0, NO_IC, fallthrough, IC_JMP, RT_U0, false, false, false});
      sub.start = coc.LabelNew();
      auto entry =
          coc.Add({0, NO_IC, NO_IC, IC_SUB_ENTRY, RT_U0, false, false, false});
      coc.Append(jump);
      coc.Append(sub.start);
      coc.Append(entry);
      do {
        if (!Statement(depth + 1, NO_IC))
          return false;
        keyword = PrsKeyWord(cc);
      } while (keyword != KW_CASE && keyword != KW_DFT && keyword != KW_START &&
               keyword != KW_END);
      if (coc.failed)
        return false;
      if (keyword == KW_END) {
        coc.code[jump].code = IC_END_EXP;
        coc.code[entry].code = IC_END_EXP;
      } else {
        coc.Append(IC_RET);
        coc.Append(fallthrough);
        coc.Append(IC_SUB_CALL, NO_IC, sub.start);
      }
    }
    return PrsSwitchBody(sw, depth + 1, &sub);
  }

  bool PrsSwitchBody(CSwitchParse &sw, unsigned depth, const CSubSwitch *sub)
  {
    auto brk = sub ? sub->brk : sw.brk;
    while (!coc.failed && cc.token > TK_EOF) {
      auto keyword = PrsKeyWord(cc);
      if (keyword == KW_END || cc.token == '}') {
        coc.Append(brk);
        if (keyword == KW_END) {
          if (!sub) {
            state.parse_error = "Missing '}' at ";
            return false;
          }
          Lex(state);
          if (!Consume(':', "Expecting ':' at "))
            return false;
        } else {
          if (sub) {
            state.parse_error = "Missing 'end' at ";
            return false;
          }
          if (!Consume('}'))
            return false;
        }
        return !coc.failed;
      }
      if (keyword == KW_START) {
        if (!PrsSubSwitch(sw, depth, sub))
          return false;
      } else if (keyword == KW_CASE || keyword == KW_DFT) {
        if (!PrsSwitchCase(sw, sub, keyword == KW_DFT))
          return false;
      } else if (!Statement(depth + 1, brk))
        return false;
    }
    if (!coc.failed && cc.token == TK_EOF)
      state.parse_error = sub ? "Missing 'end' at " : "Missing '}' at ";
    return false;
  }

  bool PrsSwitch(unsigned depth)
  {
    auto open = Lex(state);
    if (open != '(' && open != '[') {
      state.parse_error = "Expecting '(' or '[' at ";
      return false;
    }
    Lex(state);
    auto value = PrsExpression(state, coc);
    if (value == NO_IC || !TypeSize(coc.code[value].type))
      return false;
    CSwitchParse sw;
    sw.dft = coc.LabelNew(1);
    sw.brk = coc.LabelNew(1);
    auto op = open == '(' ? IC_SWITCH : IC_NOBOUND_SWITCH;
    auto dispatch = coc.Add({0, value, NO_IC, op, RT_U0, false, false, false});
    coc.Append(dispatch);
    if (!Consume(open == '(' ? ')' : ']',
                 open == '(' ? "Missing ')' at " : "Missing ']' at ") ||
        !Consume('{', "Expecting '{' at "))
      return false;
    auto begin = coc.LabelNew();
    coc.Append(begin);
    if (!PrsSwitchBody(sw, depth, nullptr) || !sw.cases)
      return false;
    if (!sw.has_default)
      coc.Append(sw.dft);
    if (0 < sw.lo && sw.lo <= 16)
      sw.lo = 0;
    auto delta = uint64_t(sw.hi) - uint64_t(sw.lo);
    if (delta >= 0xFFFF)
      return false;
    auto range = static_cast<uint32_t>(delta + 1);
    auto *table = reinterpret_cast<CSwitchTable *>(
        MAlloc(sizeof(CSwitchTable) + range * sizeof(uint32_t),
               CurrentTask()->data_heap));
    if (!table)
      return false;
    *table = {sw.lo, range, sw.dft, begin};
    coc.code[dispatch].data = reinterpret_cast<uintptr_t>(table);
    coc.has_misc_data = true;
    auto *targets = reinterpret_cast<uint32_t *>(table + 1);
    for (uint32_t i = 0; i < range; ++i)
      targets[i] = sw.dft;
    for (auto *c = sw.cases; c; c = c->next) {
      auto first = uint64_t(c->lo) - uint64_t(sw.lo);
      auto last = uint64_t(c->hi) - uint64_t(sw.lo);
      for (auto i = first; i <= last; ++i) {
        if (targets[i] != sw.dft)
          return false;
        targets[i] = c->label;
      }
    }
    return !coc.failed;
  }

  CCmpState &state;
  CCmpCtrl &cc;
  CCodeCtrl &coc;
  uint32_t leave = NO_IC;
  unsigned try_cnt = 0;
  bool has_return = false;
};

extern "C" void UndefinedExternHC();
extern "C" void SysSymImportsResolveCpp(const char *name, int64_t flags);

struct CPrsDecl
{
  ~CPrsDecl() { Free(alias); }

  bool Import() const { return mode == KW_IMPORT || mode == KW__IMPORT; }

  int64_t mode = -1;
  char *alias = nullptr;
  uint64_t internal_op = 0;
  bool named_export = false;
};

// Only admit opcodes with an implemented intrinsic expression lowering.
// Other IC records can carry unrelated indices, labels or data addresses.
static int PrsInternalArgCount(uint64_t op)
{
  switch (op) {
  case IC_FS: case IC_GS: case IC_GET_RFLAGS: case IC_RDTSC: case IC_CARRY:
  case IC_GET_RAX: case IC_GET_RBP: case IC_GET_RSP: case IC_POP:
    return 0;
  case IC_TO_I64: case IC_TO_F64: case IC_TO_BOOL: case IC_TOUPPER:
  case IC_IN_U8: case IC_IN_U16: case IC_IN_U32:
  case IC_BSF: case IC_BSR: case IC_QUE_INIT: case IC_QUE_REM:
  case IC_STRLEN: case IC_ABS_I64: case IC_SIGN_I64:
  case IC_SQR_I64: case IC_SQR_U64: case IC_SQR: case IC_ABS:
  case IC_SQRT: case IC_SIN: case IC_COS: case IC_TAN: case IC_ATAN:
  case IC_PUSH: case IC_SET_RAX: case IC_SET_RBP: case IC_SET_RSP:
  case IC_SET_RFLAGS: case IC_CLFLUSH: case IC_INVLPG:
    return 1;
  case IC_OUT_U8: case IC_OUT_U16: case IC_OUT_U32:
  case IC_BT: case IC_BTS: case IC_BTR: case IC_BTC:
  case IC_LBTS: case IC_LBTR: case IC_LBTC:
  case IC_QUE_INS: case IC_QUE_INS_REV:
  case IC_SWAP_U8: case IC_SWAP_U16: case IC_SWAP_U32: case IC_SWAP_I64:
  case IC_MIN_I64: case IC_MIN_U64: case IC_MAX_I64: case IC_MAX_U64:
  case IC_MOD_U64:
    return 2;
  default:
    return -1;
  }
}

static const CHashExport *PrsExternSym(const char *name, CHashTable *table)
{
  auto *entry = HashFind(name, table, HTT_EXPORT_SYS_SYM);
  return entry && !(entry->type & (HTF_UNRESOLVED | HTF_IMPORT))
             ? reinterpret_cast<const CHashExport *>(entry)
             : nullptr;
}

// PrsFunJoin keeps an extern's address. Earlier calls, the hash bucket and
// pending relocations all refer to that record. Parse new arguments in a
// separate record so a failed definition can restore the declaration.
static void PrsFunJoin(CHashFun &entry, CHashFun &incoming)
{
  CHashFun saved;
  MemCpy(&saved, &entry, sizeof(saved));
  auto *name = incoming.cls.sym.hash.str;
  incoming.cls.sym.hash.str = saved.cls.sym.hash.str;
  incoming.cls.sym.hash.next = saved.cls.sym.hash.next;
  incoming.cls.sym.ie_lst = saved.cls.sym.ie_lst;
  MemCpy(&entry, &incoming, sizeof(entry));
  MemCpy(&incoming, &saved, sizeof(incoming));
  incoming.cls.sym.hash.str = name;
  incoming.cls.sym.hash.next = nullptr;
  incoming.cls.sym.ie_lst = nullptr;

  // The empty list tail points into its own class record.
  if (!entry.cls.member_lst_and_root)
    entry.cls.last_in_member_lst =
        reinterpret_cast<CMemberLst *>(&entry.cls.member_lst_and_root);
  if (!incoming.cls.member_lst_and_root)
    incoming.cls.last_in_member_lst =
        reinterpret_cast<CMemberLst *>(&incoming.cls.member_lst_and_root);
}

static CHashFun *PrsFunForward(CHash *prior)
{
  if (!prior || !(prior->type & HTF_UNRESOLVED) || (prior->type & HTF_IMPORT))
    return nullptr;
  auto *header = reinterpret_cast<CHashFun *>(prior);
  if (!(header->cls.flags & CF_EXTERN) || !header->cls.sym.src_link)
    return nullptr;
  return header;
}

static bool PrsFunDecl(CCmpState &state, CHashFun &fun, const CPrsDecl &decl,
                       CAOT *aot, CHash *prior)
{
  auto &cc=state.cc;
  auto &sym = fun.cls.sym;
  auto *table = cc.htc.glbl_hash_table;
  if (decl.mode == KW__INTERN) {
    if (PrsInternalArgCount(decl.internal_op) != int(fun.arg_cnt) ||
        (fun.cls.flags & FF_DOT_DOT_DOT))
      return false;
    for (auto *member = fun.cls.member_lst_and_root; member; member = member->next)
      if (member->dim.next || !member->member_class ||
          !TypeSize(ClassRawType(*member->member_class)))
        return false;
    fun.cls.flags = (fun.cls.flags & ~CF_EXTERN) | FF_INTERNAL;
    fun.exe_addr = reinterpret_cast<uint8_t *>(decl.internal_op);
  } else if (decl.Import()) {
    if (!aot || (decl.alias && *decl.alias != '_'))
      return false;
    sym.import_name = StrNew(decl.alias ? decl.alias : sym.hash.str,
                             CurrentTask()->data_heap);
    if (!sym.import_name)
      return false;
    sym.hash.type |= HTF_IMPORT;
  } else {
    const auto *header = reinterpret_cast<const CHashFun *>(prior);
    // A source extern can declare a function that this AOT project defines.
    const bool runtime_header = aot && header && !header->cls.sym.src_link &&
        (header->cls.flags & (FF__EXTERN | FF_INTERNAL)) == FF__EXTERN;
    if (!decl.alias && prior && !runtime_header &&
        !(prior->type & (HTF_IMPORT | HTF_UNRESOLVED))) {
      HashDel(&sym.hash);
      return true;
    }
    const char *fallback = aot && header &&
        (runtime_header || (prior->type & HTF_UNRESOLVED))
            ? header->cls.sym.import_name : nullptr;
    if (!decl.alias && (runtime_header || fallback)) {
      sym.import_name = StrNew(fallback ? fallback : sym.hash.str,
                               CurrentTask()->data_heap);
      if (!sym.import_name)
        return false;
    }
    const char *name = decl.alias ? decl.alias : sym.hash.str;
    // PrsGlblVarLst uses the symbol PrsType saw at the identifier. A
    // visible HolyC function can hide a system export of the same name.
    auto *external = decl.alias || (!aot && decl.named_export)
                         ? PrsExternSym(name, table) : nullptr;
    if (decl.alias && (!external || *name != '_'))
      return false;
    if (external) {
      if (aot) {
        if (external->sym.hash.type & HTF_IMM)
          return false;
        if (!AOTLabel(*aot, nullptr, sym.hash.str, external->val))
          return false;
        fun.ext_lst = const_cast<CHashExport *>(external);
        fun.cls.flags |= FF__EXTERN;
      } else {
        fun.exe_addr = reinterpret_cast<uint8_t *>(external->val);
        fun.cls.flags = (fun.cls.flags & ~CF_EXTERN) | FF__EXTERN;
      }
    } else {
      sym.hash.type |= HTF_UNRESOLVED;
      if (!aot)
        fun.exe_addr = reinterpret_cast<uint8_t *>(UndefinedExternHC);
      if (auto *forward = PrsFunForward(prior)) {
        PrsFunJoin(*forward, fun);
        HashDel(&sym.hash);
        return true;
      }
    }
  }
  HashAdd(&sym.hash, table);
  return true;
}

static void PrsFunResolve(CHashFun &fun, CHashTable *table, CAOT *aot)
{
  const char *name = fun.cls.sym.hash.str;
  for (uint64_t i = 2;; ++i) {
    auto *entry = HashSingleTableFind(name, table, HTT_FUN, i);
    if (!entry || !(entry->type & HTF_UNRESOLVED))
      break;
    if (aot)
      AOTRelResolve(*aot, entry, &fun);
    else
      reinterpret_cast<CHashFun *>(entry)->exe_addr = fun.exe_addr;
    entry->type &= ~HTF_UNRESOLVED;
  }
}

static void PrsFunHeader(CCmpCtrl &cc, const CHashFun &fun, const CHashFun &header)
{
  if (header.cls.sym.hash.use_cnt < 3)
    UnusedExternWarning(cc, header.cls);
  if (!(cc.opts & OPTF_WARN_HEADER_MISMATCH))
    return;

  const uint64_t name = reinterpret_cast<uintptr_t>(fun.cls.sym.hash.str);
  if (fun.return_class != header.return_class) {
    PrintWarnCpp("Fun Header return mismatch '%s'\n", 1, &name, nullptr);
    cc.warning_cnt++;
  }
  if (!MemberLstCmp(fun.cls.member_lst_and_root, header.cls.member_lst_and_root,
                    header.arg_cnt)) {
    PrintWarnCpp("Fun header args mismatch '%s'\n", 1, &name, nullptr);
    cc.warning_cnt++;
  }
}

static void PrsWarnUnused(const CCmpCtrl &cc, const CHashFun &fun)
{
  auto *file = cc.lex_include_stk;
  if (!file)
    return;
  for (auto *member = fun.cls.member_lst_and_root; member; member = member->next) {
    const char *warning = nullptr;
    if (member->flags & MLF_NO_UNUSED_WARN) {
      if (member->use_cnt > 1 &&
          StrCmpCpp(reinterpret_cast<const uint8_t *>(member->str),
                    reinterpret_cast<const uint8_t *>("_anon_")))
        warning = "Unneeded no_warn";
    } else if (!member->use_cnt && (cc.opts & OPTF_WARN_UNUSED_VAR))
      warning = "Unused var";
    if (warning) {
      const uint64_t args[]{reinterpret_cast<uintptr_t>(warning),
                           reinterpret_cast<uintptr_t>(file->full_name),
                           uint64_t(file->line_num),
                           reinterpret_cast<uintptr_t>(member->str),
                           reinterpret_cast<uintptr_t>(fun.cls.sym.hash.str)};
      PrintWarnCpp("%s\n $LK,\"FL:%s,%d\"$ '%s' in '%s'\n", 5, args, nullptr);
    }
  }
}

static bool PrsFun(CCmpState &state, CHashClass &type, char *name,
                   uint32_t visibility, uint16_t flags, CAOT *aot,
                   const CPrsDecl &decl)
{
  auto &cc=state.cc;
  auto *fun = PrsFunNew();
  if (!fun) {
    Free(name);
    return false;
  }
  auto &symbol = fun->cls.sym;
  symbol.hash.str = name;
  symbol.hash.type = HTT_FUN | visibility;
  fun->cls.flags = flags | CF_EXTERN;
  fun->return_class = &type;
  HashSrcFileSetCpp(&cc, &symbol, 0);
  const auto *fun_lex_file = cc.lex_include_stk;
  const auto min_line = fun_lex_file->line_num;
  if (!PrsFunArgs(state, *fun)) {
    HashDel(&symbol.hash);
    return false;
  }
  if (fun->arg_cnt && 8 * fun->arg_cnt <= INT16_MAX &&
      !(fun->cls.flags & FF_DOT_DOT_DOT))
    fun->cls.flags |= FF_RET1;
  if (decl.mode < 0 && Lex(state) != '{') {
    HashDel(&symbol.hash);
    return false;
  }
  auto *table = cc.htc.glbl_hash_table;
  auto *local = HashSingleTableFind(name, table, HTT_FUN);
  auto *prior = local;
  if (!prior && aot)
    prior = HashFind(name, table->next, HTT_FUN);
  if (prior) {
    const auto *header = reinterpret_cast<const CHashFun *>(prior);
    // Cmp seeds its table with native runtime bindings without source links.
    if (aot ? !(prior->type & HTF_IMPORT) && header->cls.sym.src_link
            : header->cls.flags & CF_EXTERN)
      PrsFunHeader(cc, *fun, *header);
  }
  if (decl.mode >= 0) {
    if (PrsFunDecl(state, *fun, decl, aot, local)) {
      if (Lex(state) == ';')
        Lex(state);
      return true;
    }
    HashDel(&symbol.hash);
    return false;
  }
  CHashFun *saved = nullptr;
  if (auto *forward = PrsFunForward(local)) {
    saved = fun;
    fun = forward;
    PrsFunJoin(*fun, *saved);
  } else
    HashAdd(&symbol.hash, table);
  auto *old_local = cc.htc.local_var_lst, *old_fun = cc.htc.fun;
  cc.htc.local_var_lst = cc.htc.fun = fun;
  CCodeCtrl coc;
  CPrsStmt ps(state, coc);
  uint8_t *machine = nullptr;
  size_t size;
  if (ps.Body()) {
    fun->cls.size&=~int64_t{7};
    if (min_line > 0 && uint64_t(min_line) <= UINT32_MAX) {
      coc.min_line = coc.max_line = min_line;
      if (cc.lex_include_stk == fun_lex_file &&
          cc.lex_include_stk->line_num > min_line &&
          uint64_t(cc.lex_include_stk->line_num) <= UINT32_MAX)
        coc.max_line = cc.lex_include_stk->line_num;
    }
    // AOT lookahead can run a following #exe before code generation.
    if (!aot || Lex(state) != TK_ERROR) {
      // PrsStmt.HC adds the exit label after consuming '}'. A following
      // directive can change last_line_num while returning to a parent file.
      const auto line = aot ? cc.last_line_num : cc.lex_include_stk->line_num;
      if (coc.last != NO_IC)
        coc.code[coc.last].line_num =
            line > 0 && uint64_t(line) <= UINT32_MAX ? line : 0;
      machine = COCCompile(coc, NO_IC, ClassValueType(type), fun, aot, &size);
    }
  }
  cc.htc.local_var_lst = old_local;
  cc.htc.fun = old_fun;
  if (!machine) {
    for (auto *member = fun->cls.member_lst_and_root; member;
         member = member->next)
      if (member->flags & MLF_STATIC)
        Free(member->static_data);
    if (saved)
      PrsFunJoin(*fun, *saved);
    else
      HashRemove(&symbol.hash, table);
    HashDel(&symbol.hash);
    return false;
  }
  fun->exe_addr = machine;
  fun->cls.flags &= ~CF_EXTERN;
  if (saved) {
    // Earlier calls keep their symbol but need local address fixups.
    if (aot)
      AOTRelResolve(*aot, fun, fun);
    HashDel(&saved->cls.sym.hash);
  }
  const auto *resolved_name = fun->cls.sym.hash.str;
  if (aot && !AOTStore(*aot, fun, resolved_name, machine, size))
    return false;
  PrsFunResolve(*fun, table, aot);
  if (!aot) {
    SysSymImportsResolveCpp(resolved_name, 0);
    CurrentTask()->last_fun = fun;
    Lex(state);
  }
  PrsWarnUnused(cc, *fun);
  return true;
}

static bool PrsGlobalDecl(CCmpState &state, CHashGlblVar &var, const CPrsDecl &decl,
                          CAOT *aot)
{
  auto &cc=state.cc;
  if (decl.mode == KW__INTERN)
    return false;
  auto &sym = var.sym;
  if (decl.Import()) {
    if (!aot)
      return false;
    sym.import_name = StrNew(decl.alias ? decl.alias : sym.hash.str,
                             CurrentTask()->data_heap);
    if (!sym.import_name)
      return false;
    sym.hash.type |= HTF_IMPORT;
    var.flags |= GVF_IMPORT;
  } else {
    auto *table = cc.htc.glbl_hash_table;
    auto *external = aot && !decl.alias ? nullptr : PrsExternSym(
        decl.alias ? decl.alias : sym.hash.str, table);
    if (decl.alias && !external)
      return false;
    auto *prior = aot ? nullptr :
        HashSingleTableFind(sym.hash.str, table, HTT_GLBL_VAR);
    if (external) {
      if (aot) {
        if (external->sym.hash.type & HTF_IMM)
          return false;
        var.data_addr = reinterpret_cast<uint8_t *>(
            const_cast<CHashExport *>(external));
      } else
        var.data_addr = reinterpret_cast<uint8_t *>(external->val);
      var.flags |= GVF_ALIAS;
    } else if (prior && !(prior->type & (HTF_IMPORT | HTF_UNRESOLVED))) {
      auto *old = reinterpret_cast<const CHashGlblVar *>(prior);
      var.data_addr = old->data_addr;
      var.flags |= GVF_ALIAS;
    } else {
      sym.hash.type |= HTF_UNRESOLVED;
      var.flags |= GVF_EXTERN;
    }
  }
  return true;
}

static bool PrsAOTHeapGlbl(CCmpState &state, CAOT &aot, CHashGlblVar &var)
{
  auto &cc=state.cc;
  if (cc.token == '=') {
    state.parse_error = "Can't init glbl var on data heap in AOT module ";
    return false;
  }
  if (HashSingleTableFind(var.sym.hash.str, cc.htc.glbl_hash_table, HTT_GLBL_VAR)) {
    state.parse_error = "Feature not implemented ";
    return false;
  }
  auto *heap = CurrentTask()->data_heap;
  auto *glbl = reinterpret_cast<CAOTHeapGlbl *>(MAlloc(sizeof(CAOTHeapGlbl), heap));
  if (!glbl)
    return false;
  auto *name = StrNew(var.sym.hash.str, heap);
  if (!name) {
    Free(glbl);
    return false;
  }
  *glbl = {aot.heap_glbls, name, var.size, nullptr};
  aot.heap_glbls = var.heap_glbl = glbl;
  return true;
}

static bool PrsGlobal(CCmpState &state, CPrsDeclarator &parsed, uint32_t visibility,
                      CAOT *aot, const CPrsDecl &decl)
{
  auto &cc=state.cc;
  auto &type = *parsed.cls;
  auto *task = CurrentTask();
  auto *heap = aot ? task->data_heap : task->code_heap;
  auto *var =
      reinterpret_cast<CHashGlblVar *>(CAlloc(sizeof(CHashGlblVar), heap));
  if (!var || !ClassComplete(type)) {
    Free(var);
    return false;
  }
  auto *name = parsed.TakeName();
  var->sym.hash.str = name;
  var->fun_ptr = parsed.TakeFun();
  if (var->fun_ptr)
    var->flags |= GVF_FUN;
  var->sym.hash.type = HTT_GLBL_VAR | visibility;
  var->var_class = &type;
  if (!PrsArrayDims(state, var->dim, type.size)) {
    HashDel(&var->sym.hash);
    return false;
  }
  const bool definition = decl.mode < 0;
  const bool on_data_heap = definition &&
                            (cc.opts & (1ULL << OPTf_GLBLS_ON_DATA_HEAP));
  const bool aot_heap = aot && on_data_heap;
  var->size = type.size * var->dim.total_cnt;
  bool okay;
  if (!definition)
    okay = PrsGlobalDecl(state, *var, decl, aot);
  else if (aot_heap)
    okay = PrsAOTHeapGlbl(state, *aot, *var);
  else {
    var->data_addr = PrsVarAlloc(state, type, var->dim,
                                on_data_heap ? task->data_heap : heap);
    okay = var->data_addr != nullptr;
  }
  if (!okay) {
    HashDel(&var->sym.hash);
    return false;
  }
  if (on_data_heap)
    var->flags |= GVF_DATA_HEAP;
  if (var->dim.next)
    var->flags |= GVF_ARRAY;
  const auto *alias = !aot && definition ? state.glbl_alias : nullptr;
  while (alias && StrCmpCpp(reinterpret_cast<const uint8_t *>(name),
                            reinterpret_cast<const uint8_t *>(alias->name)))
    alias = alias->next;
  if (alias) {
    if (!alias->data || var->flags || var->size != alias->size ||
        !(var->sym.import_name = StrNew(name, task->data_heap))) {
      state.parse_error = "Invalid bootstrap global alias ";
      HashDel(&var->sym.hash);
      return false;
    }
    if (!PrsVarInit(state, type, var->dim, var->data_addr)) {
      HashDel(&var->sym.hash);
      return false;
    }
    // Bind before compiling any function that can embed the global address.
    Free(var->data_addr);
    var->data_addr = alias->data;
    var->flags = GVF_ALIAS | GVF_IMPORT;
  }
  HashSrcFileSetCpp(&cc, &var->sym, cc.last_U16 == '\n' ? -1 : 0);
  auto *table = cc.htc.glbl_hash_table;
  if (aot && (var->flags & GVF_ALIAS)) {
    auto *external = reinterpret_cast<const CHashExport *>(var->data_addr);
    if (!AOTLabel(*aot, nullptr, name, external->val)) {
      HashDel(&var->sym.hash);
      return false;
    }
  }
  // Initializers can name the new global. The hash owns it from this point.
  HashAdd(&var->sym.hash, table);
  if (!aot && !(var->flags & GVF_EXTERN))
    SysSymImportsResolveCpp(name, 0);
  CAOTBinBlk *slot = nullptr;
  if (aot && definition && !aot_heap) {
    // Align the start by element size and reserve the declared bytes.
    const size_t align = type.size >= 8 ? 8 : type.size == 4 ? 4 :
                         type.size == 2 ? 2 : 1;
    const size_t rip = (aot->size + align - 1) & ~(align - 1);
    if (rip > INT32_MAX)
      return false;
    aot->size = rip;
    slot = AOTStore(*aot, var, name, nullptr, var->size, false, 1);
    if (!slot)
      return false;
  }
  if (definition && !aot_heap && !alias &&
      !PrsVarInit(state, type, var->dim, var->data_addr, slot))
    return false;
  if (definition && !aot) {
    for (uint64_t i = 2;; ++i) {
      auto *entry = HashSingleTableFind(name, table, HTT_GLBL_VAR, i);
      if (!entry || !(entry->type & HTF_UNRESOLVED))
        break;
      auto *prior = reinterpret_cast<CHashGlblVar *>(entry);
      prior->data_addr = var->data_addr;
      prior->flags |= GVF_ALIAS;
      entry->type &= ~HTF_UNRESOLVED;
    }
  }
  if (cc.token != ',' && cc.token != ';') {
    state.parse_error = "Missing ';' at";
    return false;
  }
  if (slot)
    AOTFill(*slot, var->data_addr);
  return true;
}

bool PrsStreamBlk(CCmpState &state)
{
  auto &cc=state.cc;
  auto *task = CurrentTask();
  auto *table = task->hash_table;
  if (!table)
    return false;
  auto saved = cc.htc;
  auto old_flags = saved.old_flags;
  saved.old_flags = cc.flags;
  CStreamBlk stream{};
  QueIns(stream, *cc.last_stream_blk);
  cc.htc.next = &saved;
  cc.htc.local_var_lst = cc.htc.fun = nullptr;
  cc.htc.hash_table_lst = cc.htc.define_hash_table = cc.htc.local_hash_table =
      cc.htc.glbl_hash_table = table;
  constexpr auto mode = CCF_ASM_EXPRESSIONS | CCF_AOT_COMPILE | CCF_EXE_BLK |
                        CCF_HAS_MISC_DATA | CCF_KEEP_NEW_LINES;
  cc.flags = (cc.flags & ~mode) | CCF_EXE_BLK;
  Lex(state); // Skip '{'.
  uint64_t ignored;
  bool okay = ExeCmdLine(state, ignored) && cc.token == '}' && !stream.error;
  cc.flags = (cc.flags & ~mode) | (saved.old_flags & mode);
  cc.htc = saved;
  cc.htc.old_flags = old_flags;
  QueRem(stream);
  if (okay && stream.body && *stream.body)
    return LexIncludeStr(cc, StrNew(blkdev.tmp_filename, task->data_heap), stream.body,
                         0);
  Free(stream.body);
  return okay;
}

static bool PrsTopLevel(CCmpState &state, uint8_t *&machine, CRawType &type,
                        int64_t cmp_flags)
{
  auto &cc=state.cc;
  auto *aot = cc.flags & CCF_AOT_COMPILE ? cc.aot : nullptr;
  size_t size;
  cc.flags &= ~CCF_HAS_MISC_DATA;
  machine = nullptr;
  if (cmp_flags & CMPF_ONE_ASM_INS)
    return IsAsmStatement(cc) && PrsAsmBlk(state, aot, nullptr, true);
  while (cc.token==',')
    Lex(state);
  if (cc.token==TK_EOF)
    return true;
  const bool semicolon=cmp_flags&CMPF_PRS_SEMICOLON;
  if (cc.token == ';') {
    if (semicolon)
      Lex(state);
    return true;
  }
  uint32_t visibility = 0;
  uint16_t flags = 0;
  while (true) {
    auto keyword = PrsKeyWord(cc);
    if (keyword == KW_STATIC) {
      visibility = 0;
      flags = 0;
    } else if (keyword == KW_PUBLIC)
      visibility = HTF_PUBLIC;
    else if (keyword == KW_INTERRUPT)
      flags |= FF_INTERRUPT | FF_NOARGPOP;
    else if (keyword == KW_HASERRCODE)
      flags |= FF_HASERRCODE;
    else if (keyword == KW_ARGPOP || keyword == KW_NOARGPOP)
      flags |= keyword == KW_ARGPOP ? FF_ARGPOP : FF_NOARGPOP;
    else
      break;
    Lex(state);
  }
  CPrsDecl decl;
  auto keyword = PrsKeyWord(cc);
  if (keyword == KW_ASM)
    return !visibility && !flags && PrsAsmBlk(state, aot);
  if (keyword == KW__INTERN) {
    decl.mode = keyword;
    Lex(state);
    auto *machine_code = LexTypedExpression2Bin(state, RT_I64);
    if (!machine_code)
      return false;
    bool okay = CmpCall(state, machine_code, decl.internal_op);
    Free(machine_code);
    if (!okay || PrsInternalArgCount(decl.internal_op) < 0)
      return false;
  } else if (keyword == KW_EXTERN || keyword == KW_IMPORT || keyword == KW__IMPORT ||
      keyword == KW__EXTERN) {
    decl.mode = keyword;
    Lex(state);
    if (keyword == KW__IMPORT || keyword == KW__EXTERN) {
      if (cc.token != TK_IDENT)
        return false;
      decl.alias = const_cast<char *>(cc.cur_str);
      cc.cur_str = nullptr;
      Lex(state);
    }
  }
  auto *base = PrsClass(cc);
  if (base)
    Lex(state);
  const bool forward = decl.mode == KW_EXTERN;
  if (cc.opts & (1ULL << OPTf_EXTERNS_TO_IMPORTS)) {
    if (decl.mode == KW__EXTERN)
      decl.mode = KW__IMPORT;
    else if (decl.mode == KW_EXTERN && base)
      decl.mode = KW_IMPORT;
  }
  keyword = PrsKeyWord(cc);
  const bool class_decl = !base && (decl.mode < 0 || forward) &&
                          (keyword == KW_CLASS || keyword == KW_UNION);
  if (class_decl) {
    base = PrsClassDef(state, keyword == KW_UNION, forward, visibility);
    if (!base)
      return false;
    if (forward) {
      if (!semicolon)
        return true;
      if (cc.token != ';')
        return false;
      Lex(state);
      return true;
    }
  } else if (!base && decl.mode >= 0)
    return false;
  if (base) {
    if (!cc.htc.glbl_hash_table)
      return false;
    for (bool first = true;; first = false) {
      auto *previous = base;
      CPrsDeclarator parsed;
      if (!PrsType(state, base, parsed, flags, CPrsDeclScope::Global, 0, visibility,
                   first && forward))
        return false;
      if (!parsed.name) {
        if (!first || (!class_decl && base == previous))
          return false;
        if (semicolon && cc.token == ';')
          Lex(state);
        return true;
      }
      if (base != previous)
        decl.mode = -1;
      if (decl.Import() && !aot) {
        state.parse_error = "import not needed at ";
        return false;
      }
      if (!parsed.fun_ptr && first && cc.token == '(') {
        decl.named_export = parsed.named_export;
        return PrsFun(state, *parsed.cls, parsed.TakeName(), visibility, flags,
                      aot, decl);
      }
      if ((!parsed.fun_ptr && flags) || cc.token == '(')
        return false;
      if (!PrsGlobal(state, parsed, visibility, aot, decl))
        return false;
      // PrsGlblVarLst in TempleOS allows a comma before the final semicolon.
      if (cc.token == ',' && Lex(state) != ';')
        continue;
      Lex(state);
      return true;
    }
  }
  if (visibility || flags)
    return false;
  if (cc.token == TK_IDENT && !cc.hash_entry && !cc.local_var_entry) {
    if (Lex(state) == ':') {
      Lex(state);
      state.parse_error = "No global labels at ";
    } else
      state.parse_error = "Undefined identifier at ";
    return false;
  }
  bool print = cc.token == TK_STR || cc.token == TK_CHAR_CONST;
  if (cc.token == '{' || print ||
      keyword == KW_IF || keyword == KW_FOR || keyword == KW_WHILE ||
      keyword == KW_DO || keyword == KW_TRY || keyword == KW_SWITCH ||
      keyword == KW_LOCK) {
    CCodeCtrl coc;
    CPrsStmt ps(state, coc);
    if (!ps.Statement(0, NO_IC, semicolon))
      return false;
    type=RT_I64;
    if (coc.first==NO_IC)
      return !coc.failed;
    const auto &last=coc.code[coc.last];
    if (last.code==IC_END_EXP && last.left!=NO_IC)
      type=PrsStmtResultType(coc.code[last.left]);
    machine = COCCompile(coc, NO_IC, type, nullptr, aot, &size);
    if (machine && coc.has_misc_data)
      cc.flags |= CCF_HAS_MISC_DATA;
    if (!machine)
      return false;
  } else {
    machine = LexStatementExpression2Bin(state, type, aot, &size);
    if (!machine)
      return false;
    if (semicolon && cc.token != ';') {
      Free(machine);
      machine = nullptr;
      state.parse_error = "Missing ';' at";
      return false;
    }
    if (semicolon)
      Lex(state);
  }
  if (!aot)
    return true;
  bool okay = AOTStore(*aot, nullptr, nullptr, machine, size, true);
  Free(machine);
  machine = nullptr;
  return okay;
}

static bool LexStmt2BinFlags(CCmpState &state, uint8_t *&machine, CRawType &type,
                             int64_t cmp_flags)
{
  auto &cc=state.cc;
  if (PrsTopLevel(state, machine, type, cmp_flags))
    return true;
  if (!state.jit_exception && !cc.error_cnt) {
    constexpr char parse_failure[] = "Compiler Parse Error at ";
    LexExceptReport(cc, state.parse_error ? state.parse_error : parse_failure);
    cc.error_cnt = 1;
    // PrsExpression reports again when its operator stack did not unwind.
    if (state.expression_error) {
      LexExceptReport(cc, parse_failure);
      cc.error_cnt++;
    }
  }
  return false;
}

bool LexStmt2Bin(CCmpState &state, uint8_t *&machine, CRawType &type)
{
  return LexStmt2BinFlags(state,machine,type,CMPF_PRS_SEMICOLON);
}

extern "C" uint8_t *LexStmt2BinCpp(CCmpCtrl &cc, int64_t *raw_type,
                                   int64_t cmp_flags)
{
  if (raw_type)
    *raw_type=RT_I64;
  cc.flags &= ~(CCF_HAS_MISC_DATA|CCF_PASS_TRACE_PRESENT);
  auto *invalid=reinterpret_cast<uint8_t *>(INVALID_PTR);
  if (cc.token==TK_EOF)
    return invalid;
  auto *aot=cc.flags&CCF_AOT_COMPILE ? cc.aot : nullptr;
  auto *previous=aot ? aot->last : nullptr;
  CCmpState state{cc};
  uint8_t *machine;
  CRawType type=RT_I64;
  if (!LexStmt2BinFlags(state,machine,type,cmp_flags) || state.jit_exception) {
    if (state.jit_exception)
      RethrowHolyC();
    RaiseHolyC(COMPILER_ERROR);
  }
  if (raw_type)
    *raw_type=type;
  if (aot && aot->last && aot->last!=previous && aot->last->main)
    return reinterpret_cast<uint8_t *>(aot->last->rip);
  return machine ? machine : invalid;
}
