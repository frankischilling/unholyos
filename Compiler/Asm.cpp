#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"

#include <new>

extern "C" void SysSymImportsResolveCpp(const char *name, int64_t flags);
extern "C" void PrintErrCpp(const char *fmt, int64_t argc, const uint64_t *argv,
                            const uintptr_t *frame);

static bool Same(const char *a, const char *b)
{
  return !StrCmpCpp(reinterpret_cast<const uint8_t *>(a),
                    reinterpret_cast<const uint8_t *>(b));
}

struct CAsmArg
{
  CAsmNum num;
  unsigned width = 0;
  int reg = -1, index = -1, seg = -1;
  unsigned addr_width = 0, scale = 0;
  uint8_t reg_type = 0;
  bool mem = false, high = false, rex_byte = false;
};

static const CHashOpcode *AsmOpcodeFind(const char *name)
{
  if (Same(name, "IMUL1"))
    name = "IMUL";
  return reinterpret_cast<const CHashOpcode *>(AsmHashFind(name, HTT_OPCODE));
}

static unsigned AsmKeyword(const char *name)
{
  auto *h = reinterpret_cast<const CHashGeneric *>(
      AsmHashFind(name, HTT_ASM_KEYWORD));
  return h ? h->user_data0 : 0;
}

bool IsAsmStatement(const CCmpCtrl &cc)
{
  if (cc.token != TK_IDENT || cc.local_var_entry)
    return false;
  const auto *name = cc.cur_str;
  if (name[0] == '@' && name[1] == '@')
    return true;
  if (cc.hash_entry &&
      (cc.hash_entry->type & (HTT_FUN | HTT_GLBL_VAR | HTT_EXPORT_SYS_SYM)))
    return false;
  return AsmOpcodeFind(name) || (!cc.hash_entry && AsmKeyword(name));
}

struct CAsmTableIns
{
  const CInst *inst = nullptr;
  const CAsmArg *rm = nullptr, *moffs = nullptr, *imm = nullptr;
  unsigned score = UINT32_MAX, imm_width = 0;
  uint8_t last = 0, group = 0, rex = 0;
  bool operand_prefix = false, addr_prefix = false, relative = false;
};

class CAsm
{
public:
  CAsm(CCmpState &state,CAOT *aot,CCodeCtrl *coc=nullptr)
      : state(state),cc(state.cc),aot(aot),coc(coc),hc(CurrentTask()->data_heap),
        root(coc && coc->asm_first ? coc->asm_first : this),
        origin(aot && !coc ? aot->size : 0)
  {
    if (aot && !coc)
      listing.lst_col = aot->lst_col;
  }

  ~CAsm()
  {
    AsmDeferredExpressionsDel(expressions);
    while (symbols) {
      auto *sym = symbols;
      symbols = sym->next;
      // The AOT table owns top-level labels, even after a parse error.
      if (sym->entry && (!aot || coc))
        HashDel(&sym->entry->sym.hash);
      LinkedLstDelCpp(sym->import_sites);
      Free(sym->name);
      Free(sym);
    }
    while (fixups) {
      auto *fix = fixups;
      fixups = fix->next;
      Free(fix);
    }
    while (rip) {
      auto *site = rip;
      rip = site->next;
      Free(site);
    }
    Free(buf);
  }

  bool Parse(bool bare)
  {
    if (!bare)
      Lex(state); // Skip '{'.
    while (!failed && cc.token > TK_EOF && cc.token != '}') {
      if (cc.token == '\n') {
        // PrsAsmBlk in Asm.HC reads through these newlines in one Lex.
        // Keep the line at the start of that read for IC_ASM and its caller.
        auto line=cc.last_line_num;
        SkipNewLines();
        cc.last_line_num=line;
        continue;
      }
      if (bare && !IsAsmStatement(cc))
        break;
      AsmLineLst(cc, listing, origin + size);
      if (cc.token == ';') {
        Lex(state);
        continue;
      }
      if (cc.token != TK_IDENT)
        return false;
      auto *name = const_cast<char *>(cc.cur_str);
      cc.cur_str = nullptr;
      Lex(state);
      bool okay = cc.token == ':' || cc.token == TK_DBL_COLON ? Label(name)
                                                              : Statement(name);
      Free(name);
      if (!okay)
        return false;
    }
    if (aot && !coc)
      aot->lst_col = listing.lst_col;
    return !failed && (bare ? cc.token != TK_ERROR : cc.token == '}');
  }

  bool RegSafe() const
  {
    // A pending fixup can change the bytes after register allocation.
    return !fixups && !rip && !expressions && OptAsmRegSafe(buf,size);
  }

  size_t Layout(size_t offset)
  {
    origin = offset + (aot ? aot->size : 0);
    return size;
  }

  const uint8_t *Bytes() const {return buf;}

  size_t Origin() const
  {
    return origin;
  }

  bool ExpressionValue(uint64_t &value) const
  {
    if (cc.token == '$') {
      value = origin + size;
      return true;
    }
    if (cc.token != TK_IDENT || cc.local_var_entry)
      return false;
    auto *entry = cc.hash_entry;
    if (entry && !(entry->type & HTT_EXPORT_SYS_SYM))
      return false;
    const auto *name = cc.cur_str;
    if (auto *s = SymbolFind(name, SymbolScope(name)); s && s->block) {
      value = s->block->origin + s->offset;
      return true;
    }
    if (!entry || (entry->type & (HTF_IMPORT | HTF_UNRESOLVED)))
      return false;
    value = reinterpret_cast<const CHashExport *>(entry)->val;
    return true;
  }

  void LabelUses()
  {
    // AsmResolve can bind a forward reference to a HolyC goto label.
    for (auto *s=symbols;s;s=s->next)
      if (s->label)
        ++coc->code[s->label->ic].data;
      else if (!s->block && !s->var && !s->imported)
        if (auto *label=coc->GoToLabelFind(s->name))
          ++coc->code[label->ic].data;
  }

  void LabelsLayout()
  {
    size_t base = aot ? aot->size : 0;
    for (auto *s = symbols; s; s = s->next)
      if (s->label)
        coc->code[s->label->ic].data = s->block->origin - base + s->offset;
  }

  bool Emit(uint8_t *image, size_t offset)
  {
    auto base = aot ? 0 : reinterpret_cast<uintptr_t>(image);
    return !size || EmitAt(image + offset, base);
  }

  bool EmitAt(uint8_t *dest, uintptr_t base)
  {
    if (dest != buf)
      MemCpy(dest, buf, size);
    auto *previous=aot ? aot->last_ie : nullptr;
    for (auto *fix = fixups; fix; fix = fix->next)
      if (!AsmResolve(state,aot,coc,origin,*fix,dest,base))
        return false;
    if (aot && !coc && aot->last_ie!=previous)
      AOTAsmAbsOrder(*aot,previous);
    return !aot || !root->imports ||
           AOTAsmImports(*aot, *cc.htc.glbl_hash_table, root->imports, coc != nullptr);
  }

  bool Publish(const uint8_t *image)
  {
    auto base = aot ? 0 : reinterpret_cast<uintptr_t>(image);
    if (aot)
      for (auto *s = symbols; s; s = s->next)
        if (s->entry &&
            !AOTLabel(*aot, s->entry,
                      s->exported ? s->entry->sym.hash.str : nullptr,
                      s->block->origin + s->offset))
          return false;
    if (aot && last_export && last_export->entry)
      aot->asm_last_label = last_export->entry->sym.hash.str;
    for (auto *s = symbols; s; s = s->next) {
      if (!s->entry)
        continue;
      auto &sym = s->entry->sym;
      s->entry->val = base + s->block->origin + s->offset;
      if (!aot)
        sym.hash.type |= HTF_IMM;
      if (aot && !coc)
        sym.hash.type &= ~HTF_UNRESOLVED;
      else
        HashAdd(&sym.hash, cc.htc.glbl_hash_table);
      if (!aot)
        SysSymImportsResolveCpp(sym.hash.str, 0);
      s->entry = nullptr;
    }
    return true;
  }

  bool Finish()
  {
    if (aot) {
      // Top-level assembly advances by the emitted bytes. ALIGN adds padding.
      return Emit(buf, 0) &&
             (!size || AOTStore(*aot, nullptr, nullptr, buf, size, false, 1)) &&
             Publish(nullptr);
    }
    if (org != INVALID_PTR) {
      auto *image = reinterpret_cast<uint8_t *>(org);
      if (size) {
        if (size > UINTPTR_MAX - org || !EmitAt(buf, org))
          return false;
        MemCpy(image, buf, size);
      }
      if (!Publish(image))
        return false;
      if (cc.opts&OPTF_TRACE)
        TraceCode(image,size);
      return true;
    }
    // Exported labels keep the image alive after this assembler is destroyed.
    bool keep = false;
    for (auto *s = symbols; s; s = s->next)
      keep |= s->exported;
    const bool owned = size && keep && state.retained_code;
    auto *image = size ? MAlloc(size, CurrentTask()->code_heap) : buf;
    if ((size && !image) || !Emit(image, 0) ||
        (owned && !ExeCodeRetain(state.retained_code, image, hc))) {
      if (size)
        Free(image);
      return false;
    }
    const bool okay = Publish(image);
    if (okay && (cc.opts&OPTF_TRACE))
      TraceCode(image,size);
    if (size && (!keep || (!owned && !okay)))
      Free(image);
    return okay;
  }

private:
  void SkipNewLines()
  {
    while (cc.token == '\n')
      Lex(state);
  }

  bool Eat(int64_t t)
  {
    return cc.token == t && Lex(state) != TK_ERROR;
  }

  unsigned SymbolScope(const char *name) const
  {
    return name[0] == '@' && name[1] == '@' ? scope : 0;
  }

  CAsmSymbol *SymbolFind(const char *name, unsigned group,
                         const CHashGlblVar *var = nullptr,
                         const CHashSrcSym *import_decl = nullptr) const
  {
    for (auto *s = root->symbols; s; s = s->next)
      if (s->scope == group && s->var == var &&
          s->import_decl == import_decl && Same(s->name, name))
        return s;
    return nullptr;
  }

  CAsmSymbol *Symbol(const char *name, const CHashGlblVar *var = nullptr,
                    CHashSrcSym *import_decl = nullptr)
  {
    auto group = SymbolScope(name);
    if (auto *s = SymbolFind(name, group, var, import_decl))
      return s;
    auto *s = reinterpret_cast<CAsmSymbol *>(CAlloc(sizeof(CAsmSymbol), hc));
    if (!s)
      return nullptr;
    s->name = StrNew(name, hc);
    if (!s->name) {
      Free(s);
      return nullptr;
    }
    s->scope = group;
    s->var = var;
    if (import_decl) {
      s->imported = true;
      s->import_decl = import_decl;
      s->import_next = root->imports;
      root->imports = s;
    }
    s->next = root->symbols;
    root->symbols = s;
    return s;
  }

  CHashSrcSym *ImportDecl(CHash *entry) const
  {
    return aot && !coc && entry &&
           (entry->type & (HTT_EXPORT_SYS_SYM | HTF_IMPORT)) ==
               (HTT_EXPORT_SYS_SYM | HTF_IMPORT)
               ? &reinterpret_cast<CHashExport *>(entry)->sym : nullptr;
  }

  // PrsExp.HC gives an unknown global its bucket position on first use.
  // A later block can define it without moving it past intervening labels.
  CHashExport *GlobalLabel(const char *name)
  {
    auto *table = cc.htc.glbl_hash_table;
    if (auto *prior = HashSingleTableFind(name, table, HTT_EXPORT_SYS_SYM)) {
      if (!aot || coc ||
          (prior->type & (HTF_IMPORT | HTF_UNRESOLVED)) != HTF_UNRESOLVED)
        return nullptr;
      return reinterpret_cast<CHashExport *>(prior);
    }
    auto *entry =
        reinterpret_cast<CHashExport *>(CAlloc(sizeof(CHashExport), hc));
    if (!entry)
      return nullptr;
    auto &hash = entry->sym.hash;
    hash.str = StrNew(name, hc);
    if (!hash.str) {
      Free(entry);
      return nullptr;
    }
    hash.type = HTT_EXPORT_SYS_SYM;
    if (aot && !coc) {
      hash.type |= HTF_UNRESOLVED;
      HashAdd(&hash, table);
    }
    return entry;
  }

  CAsmSymbol *SymbolRef(const CHashGlblVar *var = nullptr)
  {
    auto *s = Symbol(cc.cur_str, var, ImportDecl(cc.hash_entry));
    if (s && aot && !coc && !s->scope && !s->block && !cc.hash_entry &&
        !GlobalLabel(s->name))
      return nullptr;
    return s;
  }

  bool Label(const char *name)
  {
    bool exported = cc.token == TK_DBL_COLON;
    auto *s = Symbol(name);
    if (!s || s->imported ||
        (s->block && (s->block != this || s->offset != size)) ||
        (s->scope && exported))
      return false;
    s->block = this;
    s->exported |= exported;
    s->offset = size;
    if (coc) {
      auto *label = coc->GoToLabelFind(name, true);
      if (!label || label->defined)
        return false;
      label->defined = true;
      s->label = label;
    }
    if (!s->scope && !s->entry && (!coc || exported)) {
      // CmpFixUpJITAsm publishes only labels declared with a double colon.
      if (!aot && !exported)
        return !HashSingleTableFind(name, cc.htc.glbl_hash_table,
                                    HTT_EXPORT_SYS_SYM) &&
               Eat(cc.token);
      s->entry = GlobalLabel(name);
      if (!s->entry)
        return false;
      if (exported) {
        s->entry->sym.hash.type |= HTF_PUBLIC;
        HashSrcFileSetCpp(&cc, &s->entry->sym, 0);
      }
    }
    if (exported) {
      last_export = s;
      if (!coc)
        ++scope;
    }
    return Eat(cc.token);
  }

  static bool Add(CAsmNum &n, CAsmSymbol *sym, bool positive)
  {
    if (!sym)
      return true;
    auto *&keep = positive ? n.plus : n.minus;
    auto *&cancel = positive ? n.minus : n.plus;
    if (cancel == sym)
      cancel = nullptr;
    else if (keep)
      return false;
    else
      keep = sym;
    return true;
  }

  bool ApplyFloat(CAsmNum &n, const CAsmNum &rhs, CICode op)
  {
    if (!Constant(n) || !Constant(rhs) || n.c_address || rhs.c_address)
      return false;
    CCodeCtrl coc;
    const auto left = coc.Add({n.addend, NO_IC, NO_IC,
        n.type == RT_F64 ? IC_IMM_F64 : IC_IMM_I64, n.type,
        false, false, false});
    const auto right = coc.Add({rhs.addend, NO_IC, NO_IC,
        rhs.type == RT_F64 ? IC_IMM_F64 : IC_IMM_I64, rhs.type,
        false, false, false});
    const auto root = coc.Add({0, left, right, op, RT_F64, false, false, false});
    auto *machine = root != NO_IC ? COCCompile(coc, root, RT_F64) : nullptr;
    if (!machine)
      return false;
    bool okay = CmpCall(state, machine, n.addend);
    Free(machine);
    n.type = RT_F64;
    return okay;
  }

  struct CAsmExpr
  {
    CCodeCtrl ctrl;
    CAsmLabelDistance *distances = nullptr;

    ~CAsmExpr()
    {
      if (distances)
        AsmLabelDistancesDel(distances);
    }
  };

  static bool AsmLabel(const CAsmSymbol *symbol)
  {
    return symbol && !symbol->var && !symbol->imported;
  }

  static bool LabelDistance(const CAsmNum &num)
  {
    return !num.c_address && AsmLabel(num.plus) && AsmLabel(num.minus);
  }

  CAsmLabelPart LabelPart(CAsmSymbol *symbol) const
  {
    if (symbol->block && (!coc || symbol->block==this))
      return {nullptr,nullptr,symbol->block->origin+symbol->offset,1};
    if (!coc && !symbol->scope)
      if (auto *entry=AsmExternal(cc,aot,symbol->name))
        return {nullptr,nullptr,entry->val,aot && !(entry->sym.hash.type&HTF_IMM)};
    return {symbol};
  }

  static uint32_t AsmLabelOperand(CCodeCtrl &code,CAsmLabelPart &part)
  {
    return code.Add({part.symbol ? reinterpret_cast<uintptr_t>(&part.value) : part.value,
                     NO_IC,NO_IC,part.symbol ? IC_ASM_ADDR_SLOT : IC_ABS_ADDR,
                     RT_I64,false,false,true});
  }

  CAsmLabelDistance *AsmKeepDistance(CAsmExpr &expr,CAsmLabelDistance &parts)
  {
    if (!parts.plus.symbol && !parts.minus.symbol)
      return parts.plus.bases==parts.minus.bases ? &parts : nullptr;
    auto *term=reinterpret_cast<CAsmLabelDistance *>(
        MAlloc(sizeof(CAsmLabelDistance),hc));
    if (!term)
      return nullptr;
    *term=parts;
    term->next=expr.distances;
    expr.distances=term;
    return term;
  }

  uint32_t AsmValue(CAsmExpr &expr,const CAsmNum &num,bool &absolute)
  {
    if (num.value != NO_IC) {
      absolute=num.label_absolute;
      return num.value;
    }
    absolute=false;
    auto &code=expr.ctrl;
    uint64_t bits=num.addend;
    if (LabelDistance(num)) {
      CAsmLabelDistance parts{nullptr,LabelPart(num.plus),LabelPart(num.minus)};
      auto *term=AsmKeepDistance(expr,parts);
      if (!term)
        return NO_IC;
      // Keep both operands through instruction selection. The code that
      // computes the distance can precede an import in the same expression.
      auto plus=AsmLabelOperand(code,term->plus);
      auto minus=AsmLabelOperand(code,term->minus);
      auto diff=code.Add({0,plus,minus,IC_SUB,num.type,false,false,true});
      if (bits && diff!=NO_IC)
        diff=code.Add({bits,diff,NO_IC,IC_ADD_CONST,num.type,false,false,true});
      if (diff!=NO_IC)
        code.code[diff].asm_distance=true;
      return diff;
    }
    if (auto *symbol=num.plus ? num.plus : num.minus) {
      if (!AsmLabel(symbol) || (num.plus && num.minus))
        return NO_IC;
      auto part=LabelPart(symbol);
      // A bare deferred label must resolve in the current output. Its
      // temporary value is relative to the base, represented here by zero.
      const int bases=part.symbol || part.bases;
      CAsmLabelDistance parts{nullptr,part,{nullptr,nullptr,0,bases}};
      auto *term=AsmKeepDistance(expr,parts);
      if (!term)
        return NO_IC;
      absolute=bases;
      if (num.plus && !term->plus.symbol) {
        term->plus.value+=bits;
        bits=0;
      }
      auto label=AsmLabelOperand(code,term->plus);
      if (num.minus && label!=NO_IC)
        label=code.Add({0,label,NO_IC,IC_UNARY_MINUS,RT_I64,false,false,true});
      if (bits && label!=NO_IC)
        label=code.Add({bits,label,NO_IC,IC_ADD_CONST,num.type,false,false,true});
      if (label!=NO_IC)
        code.code[label].asm_distance=true;
      return label;
    }
    return code.Add({bits, NO_IC, NO_IC,
                     num.type == RT_F64 ? IC_IMM_F64 : IC_IMM_I64,
                     num.type, false, false, false});
  }

  bool Apply(CAsmNum &n, const CAsmNum &rhs, CICode op, CAsmExpr *expr = nullptr)
  {
    if (n.deferred || rhs.deferred)
      return false;
    const bool add_sub=op==IC_ADD || op==IC_SUB;
    const bool lhs_distance=expr && LabelDistance(n);
    const bool rhs_distance=expr && LabelDistance(rhs);
    bool lower=n.value!=NO_IC || rhs.value!=NO_IC ||
               (add_sub ? lhs_distance && rhs_distance :
                expr && (AsmLabel(n.plus) || AsmLabel(n.minus) ||
                         AsmLabel(rhs.plus) || AsmLabel(rhs.minus)));
    if (!lower && (n.type==RT_F64 || rhs.type==RT_F64))
      return ApplyFloat(n,rhs,op);
    if (!lower && add_sub && (rhs.plus || rhs.minus)) {
      auto linear=n;
      const bool add=op==IC_ADD;
      if (Add(linear,rhs.plus,add) && Add(linear,rhs.minus,!add))
        n=linear;
      else
        lower=true;
    }
    if (lower) {
      if (!expr || n.c_address || rhs.c_address || op == IC_ASSIGN ||
          ICIsCompoundAssign(op))
        return false;
      bool lhs_absolute,rhs_absolute;
      const auto left = AsmValue(*expr,n,lhs_absolute);
      const auto right = AsmValue(*expr,rhs,rhs_absolute);
      if (left == NO_IC || right == NO_IC)
        return false;
      auto &code=expr->ctrl;
      n={};
      n.label_absolute=lhs_absolute!=rhs_absolute;
      n.value=PrsBinaryValue(code,cc.htc.hash_table_lst,left,right,op);
      if (n.value!=NO_IC)
        code.code[n.value].asm_distance=code.code[left].asm_distance ||
                                        code.code[right].asm_distance;
      return n.value != NO_IC;
    }
    const bool uns = IsUnsigned(n.type) || IsUnsigned(rhs.type);
    n.type = uns ? RT_U64 : RT_I64;
    n.c_address ^= rhs.c_address;
    if (!add_sub && (!Constant(n) || !Constant(rhs)))
      return false;
    return OptIntBinary(op, n.addend, rhs.addend, uns, n.addend);
  }

  bool Expression(CAsmNum &n, unsigned prec = PREC_ADD + 1)
  {
    CAsmExpr expr;
    if (!ParseExpression(n, expr, prec, 0))
      return false;
    if (n.value == NO_IC)
      return true;
    // An imported HolyC address in assembly is lowered inside the temporary
    // expression. Its import site is relative to the expression's starting RIP.
    CAOT expr_aot;
    expr_aot.size = origin + size;
    n.type = expr.ctrl.code[n.value].type;
    auto *machine = COCCompile(expr.ctrl, n.value, n.type, nullptr,
                               aot ? &expr_aot : nullptr);
    if (aot)
      aot->has_module_imports |= expr_aot.has_module_imports;
    if (!machine)
      return false;
    n.value = NO_IC;
    if (expr.distances) {
      auto *&owner=aot ? aot->asm_expressions : expressions;
      n.deferred=AsmDeferExpression(owner,machine,expr.distances);
      if (n.deferred)
        return true;
      Free(machine);
      return false;
    }
    const bool okay = CmpCall(state, machine, n.addend);
    Free(machine);
    return okay;
  }

  bool ParseExpression(CAsmNum &n, CAsmExpr &expr, unsigned prec,
                        unsigned depth)
  {
    auto &expression=expr.ctrl;
    if (depth == 64)
      return false;
    if (cc.token == '+' || cc.token == '-' || cc.token == '~') {
      auto op = cc.token;
      Lex(state);
      SkipNewLines();
      if (!ParseExpression(n, expr, PREC_EXP, depth + 1))
        return false;
      if (n.value != NO_IC) {
        if (op != '+') {
          auto type = expression.code[n.value].type;
          if (op == '-' && type == RT_U64)
            type = RT_I64;
          n.value = expression.Add({0, n.value, NO_IC,
                                    op == '-' ? IC_UNARY_MINUS : IC_COM,
                                    type, false, false, true});
          if (n.value == NO_IC)
            return false;
        }
      } else if (op == '~') {
        if (!Constant(n) || n.c_address || n.type == RT_F64)
          return false;
        n.addend = ~n.addend;
      } else if (op == '-' && n.type == RT_F64)
        n.addend ^= uint64_t{1} << 63;
      else if (op == '-') {
        n.addend = -n.addend;
        n.type = RT_I64;
        auto *s = n.plus;
        n.plus = n.minus;
        n.minus = s;
      }
    } else if (cc.token == '&') {
      if (Lex(state) != TK_IDENT)
        return false;
      CHashClass *cls = nullptr;
      CHashGlblVar *imported = nullptr;
      if (auto *member = cc.local_var_entry) {
        if (member->flags & MLF_STATIC)
          return false;
        n.addend = member->offset;
        cls = member->member_class;
      } else {
        auto *var = cc.hash_entry && (cc.hash_entry->type & HTT_GLBL_VAR)
                        ? reinterpret_cast<CHashGlblVar *>(cc.hash_entry)
                        : nullptr;
        if (aot && var && (var->sym.hash.type & HTF_IMPORT))
          imported = var;
        else if (!(n.plus = SymbolRef(var)))
          return false;
        if (var)
          cls = var->var_class;
      }
      Lex(state);
      uint64_t count = 1;
      if (cc.token == '.' && (!cls || !PrsMemberPath(state, cls, n.addend, count)))
        return false;
      if (imported) {
        if (!cls || cls->ptr_stars_cnt == PTR_STARS_NUM)
          return false;
        auto address = expression.Add({reinterpret_cast<uintptr_t>(imported),
                                       NO_IC, NO_IC, IC_GLBL_ADDR, RT_I64,
                                       false, false, true});
        if (n.addend)
          address = expression.Add({n.addend, address, NO_IC, IC_ADD_CONST, RT_I64,
                                     false, false, true});
        n.value = expression.Add({0, address, NO_IC, IC_HOLYC_TYPECAST, RT_I64,
                                   false, false, true, NO_IC, cls + 1});
        if (n.value == NO_IC)
          return false;
      }
    } else if (cc.token == '(') {
      Lex(state);
      if (!ParseExpression(n, expr, PREC_ADD + 1, depth + 1) || !Eat(')'))
        return false;
      if (n.value != NO_IC)
        expression.code[n.value].grouped = true;
    } else if (cc.token == '$') {
      if (!rip || rip->offset != size) {
        // Use the same relocation as a local label at this byte.
        auto *site = reinterpret_cast<CAsmSymbol *>(CAlloc(sizeof(CAsmSymbol), hc));
        if (!site)
          return false;
        site->block = this;
        site->offset = size;
        site->next = rip;
        rip = site;
      }
      n.plus = rip;
      Lex(state);
    } else if (cc.token == TK_I64 || cc.token == TK_CHAR_CONST) {
      n.addend = cc.cur_i64;
      n.type = cc.cur_i64 < 0 ? RT_U64 : RT_I64;
      Lex(state);
    } else if (cc.token == TK_F64) {
      n.addend = cc.cur_f64;
      n.type = RT_F64;
      Lex(state);
    } else if (cc.token == TK_IDENT) {
      if (cc.local_var_entry)
        return false;
      auto *entry = cc.hash_entry;
      if (entry && (entry->type & HTT_CLASS)) {
        if (!PrsOffsetOf(state, n.addend))
          return false;
      } else if (entry && (entry->type & HTT_KEYWORD)) {
        auto kw = reinterpret_cast<const CHashGeneric *>(entry)->user_data0;
        if ((kw != KW_SIZEOF && kw != KW_OFFSET) ||
            !PrsSizeOf(state, kw == KW_OFFSET, n.addend))
          return false;
      } else if (entry && (entry->type & HTT_GLBL_VAR) && !aot) {
        return LexExpression(state, n.addend);
      } else if (entry && (entry->type & HTT_FUN)) {
        auto &fun = *reinterpret_cast<const CHashFun *>(entry);
        Lex(state);
        if (cc.token == '(') {
          if (!LexAsmCall(state, fun, n.type, n.addend))
            return false;
        } else if (!(n.plus = Symbol(entry->str)))
          return false;
      } else if (entry && (entry->type & HTT_EXPORT_SYS_SYM) &&
                 (entry->type & HTF_IMM) &&
                 !(entry->type & (HTF_IMPORT | HTF_UNRESOLVED))) {
        n.addend = reinterpret_cast<const CHashExport *>(entry)->val;
        n.c_address = true;
        Lex(state);
      } else {
        if (!(n.plus = SymbolRef()))
          return false;
        Lex(state);
      }
    } else
      return false;
    while (n.value != NO_IC && cc.token == '(') {
      n.value = PrsCastValue(state, expression, n.value, depth);
      if (n.value == NO_IC)
        return false;
    }
    for (;;) {
      const auto op = PrsBinaryOp(cc.token);
      if (!op.precedence || op.precedence >= prec || op.code == IC_POWER)
        break;
      Lex(state);
      SkipNewLines();
      CAsmNum rhs;
      if (!ParseExpression(rhs, expr, op.precedence, depth + 1) ||
          !Apply(n, rhs, op.code, &expr))
        return false;
    }
    return !failed && cc.token != TK_ERROR;
  }

  static bool Constant(const CAsmNum &n)
  {
    return !n.plus && !n.minus && !n.deferred && !n.label_absolute;
  }

  bool ReadReg(CAsmArg &arg)
  {
    if (cc.token != TK_IDENT)
      return false;
    auto *reg =
        reinterpret_cast<const CHashReg *>(AsmHashFind(cc.cur_str, HTT_REG));
    if (!reg)
      return false;
    arg.reg_type = reg->reg_type;
    arg.reg = reg->reg_num;
    if (REGT_R8 <= reg->reg_type && reg->reg_type <= REGT_R64)
      arg.width = 1U << (reg->reg_type - REGT_R8);
    else if (reg->reg_type == REGT_FSTK)
      arg.width = 8; // PrsAsmArg.HC assigns an operand size to x87 stack registers.
    if (arg.reg_type == REGT_R8) {
      arg.high = 4 <= arg.reg && arg.reg < 8;
      if (arg.reg >= 20) {
        arg.rex_byte = true;
        arg.reg &= 7;
      }
    }
    Lex(state);
    return true;
  }

  unsigned AsmSize() const
  {
    if (cc.token != TK_IDENT)
      return 0;
    auto id = AsmKeyword(cc.cur_str);
    if (AKW_I8 <= id && id <= AKW_I64)
      return 1U << (id - AKW_I8);
    if (AKW_U8 <= id && id <= AKW_U64)
      return 1U << (id - AKW_U8);
    return 0;
  }

  bool AddAddrReg(CAsmArg &arg, const CAsmArg &reg, bool scaled, unsigned scale)
  {
    auto width = reg.width;
    if (reg.reg_type == REGT_FSTK || width < 2 ||
        (mode == 64 ? width == 2 : width == 8) ||
        (arg.addr_width && arg.addr_width != width))
      return false;
    arg.addr_width = width;
    if (!scaled && arg.reg < 0) {
      arg.reg = reg.reg;
      return true;
    }
    if (arg.index >= 0)
      return false;
    if (reg.reg == 4 && !scaled) {
      arg.index = arg.reg;
      arg.reg = reg.reg;
    } else {
      arg.index = reg.reg;
      arg.scale = scale;
    }
    return true;
  }

  bool PrsAsmAddress(CAsmArg &arg, bool has_disp)
  {
    arg.mem = true;
    Lex(state); // Skip '['.
    if (cc.token == ']')
      return false;
    while (cc.token != ']') {
      if (cc.token == '+') {
        Lex(state);
        continue;
      }
      CAsmArg reg;
      if (ReadReg(reg)) {
        bool scaled = cc.token == '*';
        unsigned scale = 0;
        if (scaled) {
          if (Lex(state) != TK_I64)
            return false;
          uint64_t value = cc.cur_i64;
          if (value != 1 && value != 2 && value != 4 && value != 8)
            return false;
          scale = __builtin_ctzll(value);
          Lex(state);
        }
        if (!AddAddrReg(arg, reg, scaled, scale))
          return false;
      } else {
        // PrsAsmImm accepts one complete displacement expression per operand.
        if (has_disp) {
          state.parse_error = "Already one immediate at ";
          return false;
        }
        if (!Expression(arg.num))
          return false;
        has_disp = true;
      }
    }
    return arg.index != 4 && Eat(']');
  }

  bool PrsAsmArg(CAsmArg &arg)
  {
    SkipNewLines();
    if ((arg.width = AsmSize()))
      Lex(state);
    CAsmArg reg;
    if (ReadReg(reg)) {
      if (reg.reg_type != REGT_SEG || cc.token != ':') {
        if (arg.width && arg.width != reg.width)
          return false;
        arg = reg;
        return true;
      }
      arg.seg = reg.reg;
      Lex(state);
      if (!arg.width && (arg.width = AsmSize()))
        Lex(state);
    }
    const bool has_disp=cc.token != '[';
    if (has_disp && !Expression(arg.num))
      return false;
    return cc.token == '[' ? PrsAsmAddress(arg, has_disp) : arg.seg < 0;
  }

  void Byte(uint8_t byte, bool list = true)
  {
    if (failed)
      return;
    if (size == capacity) {
      size_t next = capacity ? 2 * capacity : 256;
      if (next > INT32_MAX - origin) {
        failed = true;
        return;
      }
      auto *ptr = MAlloc(next, hc);
      if (!ptr) {
        failed = true;
        return;
      }
      if (size)
        MemCpy(ptr, buf, size);
      Free(buf);
      buf = ptr;
      capacity = next;
    }
    buf[size++] = byte;
    if (list && listing.lst)
      AsmListCode(listing, byte, 1);
  }

  void Scalar(uint64_t value, unsigned width)
  {
    constexpr unsigned AOT_BIN_BLK_BITS = 16;
    size_t rip = origin + size;
    bool scalar =
        listing.lst && (width == 4 || width == 8) &&
        (rip >> AOT_BIN_BLK_BITS) == ((rip + width) >> AOT_BIN_BLK_BITS);
    for (unsigned i = 0; i < width; ++i)
      Byte(value >> (i * 8), !scalar);
    if (scalar && !failed)
      AsmListCode(listing, value, width);
  }

  bool AsmNumericValue(const CAsmNum &n,uint64_t &value,bool layout=false) const
  {
    if (layout && n.deferred)
      return false;
    value=n.addend;
    auto add = [&](const CAsmSymbol *symbol, int sign) {
      if (!symbol)
        return true;
      if (symbol->block) {
        if (layout && coc && symbol->block!=this)
          return false;
        value += sign * (symbol->block->origin + symbol->offset);
        return true;
      }
      if (auto *var = symbol->var) {
        uint64_t address;
        if (!AsmGlobalAddress(*var, aot, address))
          return false;
        value += sign * address;
        return true;
      }
      auto *external =
          symbol->scope || symbol->imported ? nullptr :
              AsmExternal(cc,aot,symbol->name);
      if (!external)
        return false;
      value += sign * external->val;
      return true;
    };
    return add(n.plus,1) && add(n.minus,-1);
  }

  bool AsmLexExpression(uint64_t &value)
  {
    CAsmNum n;
    return Expression(n) && AsmNumericValue(n,value,true);
  }

  void AsmStoreNum(const CAsmNum &n, unsigned width, bool relative = false,
                   unsigned tail = 0, bool short_form = false)
  {
    if (!relative && Constant(n)) {
      Scalar(n.addend, width);
      return;
    }
    uint64_t target;
    if (short_form && !n.c_address && AsmNumericValue(n,target,true)) {
      if (AsmShortDisp(target-origin-size-width-tail)) {
        SkipNewLines();
        LexWarn(cc,"could use I8 displacement at ");
      }
      short_form=false;
    }
    const auto *label=last_export ? last_export->name : aot ? aot->asm_last_label : nullptr;
    if (!AsmUnresolvedAdd(cc,hc,fixups,n,size,width,relative,tail,short_form,label)) {
      failed = true;
      return;
    }
    uint64_t initial = 0;
    if (listing.lst) {
      if (!AsmNumericValue(n,initial))
        initial=0;
      if (relative)
        initial -= origin + size + width + tail;
    }
    Scalar(initial, width);
  }

  bool PrsAsmDefine(unsigned width)
  {
    auto keep_new_lines = cc.flags & CCF_KEEP_NEW_LINES;
    cc.flags &= ~CCF_KEEP_NEW_LINES;
    if (cc.token == '\n')
      Lex(state);
    while (!failed && cc.token > TK_EOF && cc.token != ';') {
      if (cc.token == TK_STR) {
        for (int64_t i = 0; i < cc.cur_str_len - 1; ++i)
          Byte(cc.cur_str[i]);
        Lex(state);
      } else {
        CAsmNum n;
        if (!Expression(n)) {
          failed = true;
          break;
        }
        if (cc.token == TK_IDENT && AsmKeyword(cc.cur_str) == AKW_DUP) {
          Lex(state);
          CAsmNum value;
          uint64_t count, numeric_value;
          if (!AsmNumericValue(n,count,true) || count > (INT32_MAX - size - origin) / width ||
              !Eat('(') || !Expression(value) ||
              !AsmNumericValue(value,numeric_value,true) || !Eat(')')) {
            failed = true;
            break;
          }
          for (uint64_t i = 0; i < count && !failed; ++i)
            AsmStoreNum(value, width);
        } else
          AsmStoreNum(n, width);
      }
      if (cc.token == ',')
        Lex(state);
    }
    cc.flags |= keep_new_lines;
    return !failed && Eat(';');
  }

  bool PrsBinFile()
  {
    if (cc.token != TK_STR)
      return false;
    auto *path = ExtDftCpp(cc.cur_str, "BIN");
    if (!path)
      return false;
    size_t count = 0;
    auto *data = FileReadCpp(path, &count, nullptr);
    if (!data) {
      const uint64_t name = reinterpret_cast<uintptr_t>(path);
      PrintErrCpp("File not found: \"%s\".\n", 1, &name, nullptr);
    }
    Free(path);
    if (count > INT32_MAX - origin - size)
      failed = true;
    if (data)
      for (size_t i = 0; i < count && !failed; i++)
        Byte(data[i]);
    Free(data);
    return !failed && Eat(TK_STR) && Eat(';');
  }

  static bool I8(uint64_t n)
  {
    return int64_t(n) >= -128 && int64_t(n) <= 127;
  }

  bool ModRM(unsigned reg, const CAsmArg &rm, unsigned tail)
  {
    reg = (reg & 7) << 3;
    if (!rm.mem) {
      Byte(0xC0 | reg | (rm.reg & 7));
      return rm.reg >= 0;
    }

    auto &disp = rm.num;
    auto base = rm.reg, index = rm.index;
    if (base < 0) {
      if (index >= 0) {
        Byte(reg | 4);
        Byte((rm.scale << 6) | ((index & 7) << 3) | 5);
        AsmStoreNum(disp, 4);
      } else if (mode == 64 && disp.plus && !disp.minus) {
        Byte(reg | 5);
        AsmStoreNum(disp, 4, true, tail);
      } else {
        Byte(reg | (mode == 64 ? 4 : 5));
        if (mode == 64)
          Byte(0x25);
        AsmStoreNum(disp, 4);
      }
      return true;
    }

    base &= 7;
    bool known = Constant(disp);
    unsigned mod = known && !disp.addend && base != 5 ? 0
                   : known && I8(disp.addend)         ? 1
                                                      : 2;
    bool sib = base == 4 || index >= 0;
    Byte((mod << 6) | reg | (sib ? 4 : base));
    if (sib)
      Byte((rm.scale << 6) | ((index >= 0 ? index & 7 : 4) << 3) | base);
    if (mod)
      AsmStoreNum(disp, mod == 1 ? 1 : mode == 16 ? 2 : 4);
    return true;
  }

  static bool AsmRM(unsigned type)
  {
    return ARGT_RM8 <= type && type <= ARGT_M64;
  }

  static bool AsmMoffs(unsigned type)
  {
    return ARGT_MOFFS8 <= type && type <= ARGT_MOFFS64;
  }

  static bool AsmAbsoluteMem(const CAsmArg &arg)
  {
    return arg.mem && arg.reg < 0 && arg.index < 0;
  }

  static unsigned AsmImmWidth(unsigned type)
  {
    if (ARGT_REL8 <= type && type <= ARGT_REL32)
      return 1U << (type - ARGT_REL8);
    if (ARGT_IMM8 <= type && type <= ARGT_UIMM64)
      return 1U << ((type - ARGT_IMM8) & 3);
    return 0;
  }

  bool AsmMatchArg(const CAsmArg &arg, unsigned type) const
  {
    bool reg = arg.reg >= 0 && !arg.mem;
    bool gpr = reg && REGT_R8 <= arg.reg_type && arg.reg_type <= REGT_R64;
    if (ARGT_R8 <= type && type <= ARGT_R64)
      return gpr && arg.width == (1U << (type - ARGT_R8));
    if (AsmRM(type)) {
      unsigned width = 1U << ((type - ARGT_RM8) & 3);
      return (arg.mem && (!arg.width || arg.width == width)) ||
             (type <= ARGT_RM64 && gpr && arg.width == width);
    }
    if (AsmMoffs(type))
      return mode != 64 && AsmAbsoluteMem(arg) &&
             (!arg.width || arg.width == (1U << (type - ARGT_MOFFS8)));
    if (ARGT_AL <= type && type <= ARGT_RAX)
      return gpr && !arg.reg && arg.width == (1U << (type - ARGT_AL));
    if (type == ARGT_CL || type == ARGT_DX)
      return gpr && arg.reg == (type == ARGT_CL ? 1 : 2) &&
             arg.width == (type == ARGT_CL ? 1U : 2U);
    if (ARGT_SREG <= type && type <= ARGT_CS) {
      constexpr int segs[]{2, 3, 0, 4, 5, 1};
      return reg && arg.reg_type == REGT_SEG &&
             (type == ARGT_SREG || arg.reg == segs[type - ARGT_SS]);
    }
    if (type == ARGT_ST0 || type == ARGT_STI)
      return reg && arg.reg_type == REGT_FSTK && (type == ARGT_STI || !arg.reg);
    unsigned width = AsmImmWidth(type);
    if (!width || reg || arg.mem || (arg.width && arg.width != width))
      return false;
    if (type <= ARGT_REL32)
      return true;
    if (!Constant(arg.num))
      return width >= (mode == 16 || arg.width == 2 ? 2U : 4U);
    unsigned shift = 64 - 8 * width;
    uint64_t value = arg.num.addend;
    return type <= ARGT_IMM64
               ? uint64_t(int64_t(value << shift) >> shift) == value
               : !shift || value >> (64 - shift) == 0;
  }

  void AsmTableMatch(CAsmTableIns &best, const CInst &ins, const CAsmArg &a,
                     const CAsmArg &b, unsigned argc, bool &warned_size) const
  {
    if ((!ins.arg1) != (!argc) || (!ins.arg2) != (argc < 2) ||
        (argc && !AsmMatchArg(a, ins.arg1)) ||
        (argc == 2 && !AsmMatchArg(b, ins.arg2)) ||
        (mode == 64 && (ins.flags & IEF_NOT_IN_64_BIT)) ||
        ins.opcode_modifier == OM_CP)
      return;

    if (argc && !a.width && (argc==1 || !b.width) && best.inst &&
        !(best.inst->flags&IEF_DFT) && !warned_size) {
      const auto *file=cc.lex_include_stk;
      const uint64_t args[]{reinterpret_cast<uintptr_t>(file->full_name),
                            uint64_t(file->line_num-1)};
      PrintWarnCpp("no size specified at %s,%04d\n",2,args,nullptr);
      warned_size=true;
    }

    CAsmTableIns form;
    form.inst = &ins;
    // In CInst the count byte immediately precedes opcode. The original
    // encoder reads that zero byte for an empty form and emits it last.
    form.last = ins.opcode_cnt ? ins.opcode[ins.opcode_cnt - 1] : 0;
    form.operand_prefix =
        mode == 16 ? (ins.flags & IEF_OP_SIZE32) : (ins.flags & IEF_OP_SIZE16);
    const bool rm_a = AsmRM(ins.arg1), rm_b = AsmRM(ins.arg2);
    uint8_t rex = ins.flags & IEF_48_REX ? 8 : 0;
    bool rex_byte = a.rex_byte || b.rex_byte;
    if (rm_a || rm_b) {
      if (rm_a && rm_b)
        return;
      form.rm = rm_a ? &a : &b;
      auto &reg = rm_a ? b : a;
      if (ins.slash_val < 8 || ins.slash_val == SV_NONE)
        form.group = ins.slash_val == SV_NONE ? 0 : ins.slash_val;
      else if (ins.slash_val == SV_R_REG && !reg.mem) {
        auto group = reg.reg >= 0 ? reg.reg : form.rm->reg;
        if (group < 0 || (reg.reg < 0 && form.rm->mem))
          return;
        form.group = group;
        if (group >= 8)
          rex |= 4;
      } else
        return;
      if (form.rm->reg >= 8)
        rex |= 1;
      if (form.rm->index >= 8)
        rex |= 2;
      form.addr_prefix = form.rm->mem && mode == 16;
    } else if (ins.flags & IEF_PLUS_OPCODE) {
      if (ins.slash_val == SV_R_REG) {
        auto &reg = ARGT_AL <= ins.arg1 && ins.arg1 <= ARGT_RAX ? b : a;
        if (reg.reg < 0 || reg.mem)
          return;
        form.last |= reg.reg & 7;
        if (reg.reg >= 8)
          rex |= 1;
      } else if (ins.slash_val == SV_I_REG)
        form.last += ins.arg1 == ARGT_STI ? a.reg : b.reg;
      else
        return;
    } else if (ins.slash_val != SV_NONE)
      return;

    if ((form.operand_prefix || form.addr_prefix) &&
        (ins.flags & IEF_DONT_SWITCH_MODES))
      return;
    if (ins.arg1 == ARGT_R64 || ins.arg1 == ARGT_RM64 || ins.arg1 == ARGT_M64 ||
        ins.arg2 == ARGT_R64 || ins.arg2 == ARGT_RM64 || ins.arg2 == ARGT_M64 ||
        AsmImmWidth(ins.arg1) == 8 || AsmImmWidth(ins.arg2) == 8)
      rex |= 8;
    if ((ins.flags & IEF_REX_ONLY_R8_R15) &&
        (ins.arg2 == ARGT_UIMM32 || rex == 8))
      rex &= ~8;
    if (rex == 8 && !rex_byte && (ins.flags & IEF_REX_XOR_LIKE) && !a.mem &&
        !b.mem && a.reg == b.reg)
      rex = 0;
    if (mode != 64) {
      // M64 describes a memory-only operand, not a 64-bit GPR or immediate.
      // The reference accepts these x87 forms in USE16 and USE32 as well.
      if ((rex & 7) || rex_byte ||
          (a.width == 8 && a.reg_type != REGT_FSTK && ins.arg1 != ARGT_M64) ||
          (b.width == 8 && b.reg_type != REGT_FSTK && ins.arg2 != ARGT_M64))
        return;
    } else if (rex || rex_byte) {
      if (a.high || b.high)
        return;
      form.rex = 0x40 | rex;
    }
    if (AsmMoffs(ins.arg1))
      form.moffs = &a;
    else if (AsmMoffs(ins.arg2))
      form.moffs = &b;
    if ((form.imm_width = AsmImmWidth(ins.arg1))) {
      form.imm = &a;
      form.relative = ins.arg1 <= ARGT_REL32;
      if (AsmImmWidth(ins.arg2))
        return;
    } else if ((form.imm_width = AsmImmWidth(ins.arg2))) {
      form.imm = &b;
      form.relative = ins.arg2 <= ARGT_REL32;
    }
    form.score = ins.opcode_cnt + form.imm_width + bool(form.rm) +
                 bool(form.rex) + form.operand_prefix + form.addr_prefix +
                 bool(ins.flags & IEF_ENDING_ZERO);
    if (form.moffs)
      form.score += mode / 8;
    else if (mode != 64 && form.rm && AsmAbsoluteMem(*form.rm))
      form.score += 4; // The ordinary form uses a 32-bit displacement.
    if (aot && form.imm && !form.relative && form.imm->num.plus &&
        form.imm->num.plus->imported && form.imm_width != 8)
      return;
    if (form.score < best.score)
      best = form;
  }

  bool PrsTableInst(const CHashOpcode &op)
  {
    auto *forms = AsmInstEntries(op);
    if (!op.inst_entry_cnt)
      return false;
    unsigned argc = !!forms[0].arg1 + !!forms[0].arg2;
    CAsmArg a, b;
    if ((argc && !PrsAsmArg(a)) || (argc == 2 && (!Eat(',') || !PrsAsmArg(b))))
      return false;
    CAsmTableIns best;
    bool short_form=false,warned_size=false;
    for (unsigned i = 0; i < op.inst_entry_cnt; i++) {
      const auto &form=forms[i];
      short_form|=form.arg1==ARGT_REL8 || form.arg2==ARGT_REL8;
      AsmTableMatch(best,form,a,b,argc,warned_size);
    }
    if (!best.inst)
      return false;
    const auto &ins = *best.inst;
    auto seg = b.seg >= 0 ? b.seg : a.seg;
    if (seg >= 0) {
      constexpr uint8_t seg_prefixes[]{0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65};
      Byte(seg_prefixes[seg]);
    }
    if (best.operand_prefix)
      Byte(0x66);
    if (best.addr_prefix)
      Byte(0x67);
    if (best.rex)
      Byte(best.rex);
    for (unsigned i = 1; i < ins.opcode_cnt; i++)
      Byte(ins.opcode[i - 1]);
    Byte(best.last);
    bool ending_zero = ins.flags & IEF_ENDING_ZERO;
    if (best.rm && !ModRM(best.group, *best.rm, best.imm_width + ending_zero))
      return false;
    if (best.moffs)
      AsmStoreNum(best.moffs->num, mode / 8);
    if (best.imm)
      AsmStoreNum(best.imm->num,best.imm_width,best.relative,0,
                  best.relative && best.imm_width>1 && short_form);
    if (ending_zero)
      Byte(0);
    return !failed;
  }

  bool PrsAsmInst(const char *name)
  {
    auto *op = AsmOpcodeFind(name);
    return op && PrsTableInst(*op);
  }

  bool Statement(const char *name)
  {
    auto id = AsmKeyword(name);
    if (AKW_DU8 <= id && id <= AKW_DU64)
      return PrsAsmDefine(1U << (id - AKW_DU8));
    if (AKW_USE16 <= id && id <= AKW_USE64) {
      mode = 16U << (id - AKW_USE16);
      return true;
    }
    if (id == AKW_ORG) {
      auto &address = aot ? aot->org : org;
      uint64_t value;
      if (coc || origin || size || address != INVALID_PTR || !AsmLexExpression(value))
        return false;
      address=value;
      return true;
    }
    if (id == AKW_LIST || id == AKW_NOLIST) {
      listing.lst = id == AKW_LIST;
      return true;
    }
    if (id == AKW_BINFILE)
      return PrsBinFile();
    if (id == AKW_ALIGN) {
      uint64_t align,fill;
      if (coc) {
        state.parse_error = "ALIGN not allowed in fun asm blk ";
        return false;
      }
      if (!AsmLexExpression(align) || !align || (align & (align-1)) ||
          align > (aot ? 1UL << 20 : 8) || !Eat(',') || !AsmLexExpression(fill))
        return false;
      if (aot) {
        auto bits = static_cast<uint8_t>(__builtin_ctzll(align));
        if (bits > aot->max_align_bits)
          aot->max_align_bits = bits;
      }
      while (!failed && ((size + origin) & (align-1)))
        Byte(fill);
      return !failed;
    }
    if (id == AKW_IMPORT) {
      SkipNewLines();
      while (cc.token != ';') {
        if (cc.token != TK_IDENT)
          return false;
        if (aot && !coc) {
          auto *s = SymbolFind(cc.cur_str, 0);
          if (SymbolScope(cc.cur_str) || (s && s->block))
            return false;
          auto *entry = reinterpret_cast<CHashExport *>(CAlloc(sizeof(CHashExport), hc));
          auto *name = entry ? StrNew(cc.cur_str, hc) : nullptr;
          if (!name) {
            Free(entry);
            return false;
          }
          entry->sym.hash.str = name;
          entry->sym.hash.type = HTT_EXPORT_SYS_SYM | HTF_IMPORT | HTF_UNRESOLVED;
          HashAdd(&entry->sym.hash, cc.htc.glbl_hash_table);
        } else {
          auto *s = Symbol(cc.cur_str);
          if (!s || s->scope || s->block)
            return false;
          if (aot && !s->imported) {
            s->import_next = root->imports;
            root->imports = s;
          }
          s->imported = true;
        }
        Lex(state);
        SkipNewLines();
        if (cc.token == ',') {
          Lex(state);
          SkipNewLines();
        }
      }
      return Eat(';');
    }
    return PrsAsmInst(name);
  }

  CCmpState &state;
  CCmpCtrl &cc;
  CAOT *aot;
  CCodeCtrl *coc;
  CHeapCtrl *hc;
  CAsm *root;
  size_t origin;
  CAsmListing listing;
  uint64_t org = INVALID_PTR;
  uint8_t *buf = nullptr;
  size_t capacity = 0, size = 0;
  unsigned mode = 64, scope = 1;
  bool failed = false;
  CAsmSymbol *symbols = nullptr, *rip = nullptr;
  CAsmSymbol *imports = nullptr, *last_export = nullptr;
  CAsmUnresolvedRef *fixups = nullptr;
  CAsmDeferredExpr *expressions = nullptr;
};

bool AsmExpressionValue(const CCmpState &state,uint64_t &value)
{
  return state.asm_blk && state.asm_blk->ExpressionValue(value);
}

bool PrsAsmBlk(CCmpState &state, CAOT *aot, CCodeCtrl *coc, bool bare)
{
  auto &cc=state.cc;
  if ((!bare && Lex(state) != '{') || !cc.htc.glbl_hash_table)
    return false;
  CAsm standalone(state,aot);
  auto *as = &standalone;
  if (coc) {
    auto *mem = MAlloc(sizeof(CAsm), CurrentTask()->data_heap);
    if (!mem)
      return false;
    as = new (mem) CAsm(state,aot,coc);
  }
  auto old_flags = cc.flags;
  auto *old_asm = state.asm_blk;
  state.asm_blk = as;
  cc.flags |= CCF_ASM_EXPRESSIONS | CCF_KEEP_NEW_LINES;
  bool okay = as->Parse(bare);
  state.asm_blk = old_asm;
  constexpr auto mask = CCF_ASM_EXPRESSIONS | CCF_KEEP_NEW_LINES;
  cc.flags = (cc.flags & ~mask) | (old_flags & mask);
  if (!coc)
    return okay && as->Finish() && (bare || Lex(state) != TK_ERROR);
  if (okay) {
    auto index = coc->Add({reinterpret_cast<uintptr_t>(as), NO_IC, NO_IC,
                           IC_ASM, RT_U0, false, false, false});
    if (index != NO_IC) {
      coc->code[index].asm_reg_safe=as->RegSafe();
      if (!coc->asm_first)
        coc->asm_first = as;
      coc->Append(index);
      // PrsStmt records the block before it skips the closing brace.
      return bare || Lex(state)!=TK_ERROR;
    }
  }
  AsmDel(as);
  return false;
}

size_t AsmLayout(CAsm &as, size_t offset)
{
  return as.Layout(offset);
}

const uint8_t *AsmBytes(const CAsm &as)
{
  return as.Bytes();
}

size_t AsmOrigin(const CAsm &as)
{
  return as.Origin();
}

void AsmLabelsLayout(CAsm &as)
{
  as.LabelsLayout();
}

void AsmLabelUses(CAsm &as)
{
  as.LabelUses();
}

bool AsmEmit(CAsm &as, uint8_t *buf, size_t offset)
{
  return as.Emit(buf, offset);
}

bool AsmPublish(CAsm &as, const uint8_t *buf)
{
  return as.Publish(buf);
}

void AsmDel(CAsm *as)
{
  as->~CAsm();
  Free(as);
}
