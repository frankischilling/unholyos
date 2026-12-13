#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"
#include "CompilerB.hpp"
#include "RuntimeHeaders.hpp"

extern "C" int64_t LstMatchCpp(const uint8_t *needle, const uint8_t *list,
                               uint64_t flags);
static CHashTable *asm_hash;
static uint64_t asm_hash_lock;

static int64_t AsmLstMatch(const char *name, const char *lst)
{
  constexpr uint64_t LMF_EXACT = 2;
  return LstMatchCpp(reinterpret_cast<const uint8_t *>(name),
                     reinterpret_cast<const uint8_t *>(lst), LMF_EXACT);
}

static bool AsmPrsInsFlags(CCmpCtrl &cc, CInst &ins)
{
  static constexpr char modifiers[] = "NO\0CB\0CW\0CD\0CP\0IB\0IW\0ID\0";
  for (;;) {
    switch (cc.token) {
    case TK_IDENT: {
      auto modifier = AsmLstMatch(cc.cur_str, modifiers);
      if (modifier < 0)
        return true;
      ins.opcode_modifier = modifier;
      break;
    }
    case TK_I64:
      if (cc.cur_i64 == 16)
        ins.flags |= IEF_OP_SIZE16;
      else if (cc.cur_i64 == 32)
        ins.flags |= IEF_OP_SIZE32;
      else
        return true;
      break;
    case '+':
      ins.flags |= IEF_PLUS_OPCODE;
      [[fallthrough]];
    case '/':
      if (LexRaw(cc) == TK_I64 && uint64_t(cc.cur_i64) < 8)
        ins.slash_val = cc.cur_i64;
      else if (cc.token == TK_IDENT && cc.cur_str[1] == 0 &&
               (cc.cur_str[0] == 'I' || cc.cur_str[0] == 'R'))
        ins.slash_val = cc.cur_str[0] == 'R' ? SV_R_REG : SV_I_REG;
      else
        return false;
      break;
    case '!':
      ins.flags |= IEF_DONT_SWITCH_MODES;
      break;
    case '&':
      ins.flags |= IEF_DFT;
      break;
    case '%':
      ins.flags |= IEF_NOT_IN_64_BIT;
      break;
    case '=':
      ins.flags |= IEF_48_REX;
      break;
    case '`':
      ins.flags |= IEF_REX_ONLY_R8_R15;
      break;
    case '^':
      ins.flags |= IEF_REX_XOR_LIKE;
      break;
    case '*':
      ins.flags |= IEF_STI_LIKE;
      break;
    case '$':
      ins.flags |= IEF_ENDING_ZERO;
      break;
    default:
      return cc.token > TK_EOF;
    }
    LexRaw(cc);
  }
}

static bool AsmPrsArgType(CCmpCtrl &cc, uint8_t &arg, uint8_t &size)
{
  if (cc.token != TK_IDENT)
    return true;
  static constexpr char types[] =
      "NONE\0REL8\0REL16\0REL32\0IMM8\0IMM16\0IMM32\0IMM64\0"
      "UIMM8\0UIMM16\0UIMM32\0UIMM64\0R8\0R16\0R32\0R64\0"
      "RM8\0RM16\0RM32\0RM64\0M8\0M16\0M32\0M64\0"
      "M1632\0M16N32\0M16N16\0M32N32\0MOFFS8\0MOFFS16\0MOFFS32\0MOFFS64\0"
      "AL\0AX\0EAX\0RAX\0CL\0DX\0 \0SREG\0SS\0DS\0ES\0FS\0GS\0CS\0"
      "ST0\0STI\0MM\0MM32\0MM64\0XMM\0XMM32\0XMM64\0XMM128\0XMM0\0";
  auto type = AsmLstMatch(cc.cur_str, types);
  if (type < 0)
    return false;
  arg = type;
  constexpr uint64_t masks[]{0x1110111112, 0x2220222224, 0x0440444448,
                             0x0880888880};
  for (unsigned i = 0; i < 4; i++)
    if (masks[i] & (uint64_t{1} << type))
      size = 8U << i;
  return LexRaw(cc) > TK_EOF;
}

static bool AsmOpcodeAdd(CHashTable *table, CHeapCtrl *heap, const char *name,
                         const CInst *ins, unsigned count, unsigned flags)
{
  if (HashFind(name, table, HTT_OPCODE))
    return false;
  const size_t head = offsetof(CHashOpcode, ins);
  auto *op = reinterpret_cast<CHashOpcode *>(
      CAlloc(head + count * sizeof(*ins), heap));
  if (!op)
    return false;
  op->hash.str = StrNew(name, heap);
  if (!op->hash.str) {
    Free(op);
    return false;
  }
  op->hash.type = HTT_OPCODE;
  op->inst_entry_cnt = count;
  op->oc_flags = flags;
  MemCpy(reinterpret_cast<uint8_t *>(op) + head, ins, count * sizeof(*ins));
  HashAdd(&op->hash, table);
  return true;
}

static bool AsmPrsOpcode(CCmpCtrl &cc, CHashTable *table, CHeapCtrl *heap,
                         const char *name)
{
  CInst entries[32];
  MemSet(entries, 0, sizeof(entries));
  unsigned count = 0;
  if (LexRaw(cc) == ',') {
    if (LexRaw(cc) != TK_I64)
      return false;
    // The leading comma in REP_OUTSB contributes an empty sort entry.
    auto &ins = entries[count++];
    ins.slash_val = ins.uasm_slash_val = SV_NONE;
  }
  while (cc.token == TK_I64) {
    if (count == sizeof(entries) / sizeof(*entries))
      return false;
    auto &ins = entries[count];
    ins.ins_entry_num = count++;
    ins.slash_val = SV_NONE;
    while (cc.token == TK_I64) {
      if (ins.opcode_cnt == sizeof(ins.opcode) || uint64_t(cc.cur_i64) > 0xFF)
        return false;
      ins.opcode[ins.opcode_cnt++] = cc.cur_i64;
      LexRaw(cc);
    }
    if (cc.token == ',') {
      LexRaw(cc);
      if (!AsmPrsInsFlags(cc, ins) || !AsmPrsArgType(cc, ins.arg1, ins.size1) ||
          !AsmPrsArgType(cc, ins.arg2, ins.size2))
        return false;
    } else if (cc.token != ';')
      return false;
    ins.uasm_slash_val = (ins.flags & IEF_STI_LIKE) && ins.slash_val != SV_I_REG
                             ? uint8_t{SV_STI_LIKE}
                             : ins.slash_val;
  }
  if (!count || !AsmOpcodeAdd(table, heap, name, entries, count, 0))
    return false;
  if (cc.token == ':')
    while (LexRaw(cc) == TK_IDENT)
      if (!AsmOpcodeAdd(table, heap, cc.cur_str, entries, count, OCF_ALIAS))
        return false;
  return cc.token == ';';
}

static bool AsmPrsHashEntry(CCmpCtrl &cc, CHashTable *table, CHeapCtrl *heap)
{
  static constexpr char kinds[] = "NONE\0R8\0R16\0R32\0R64\0SEG\0FSTK\0MM\0XMM\0OPCODE"
                           "\0KEYWORD\0ASM_KEYWORD\0";
  constexpr int opcode = REGT_XMM + 1, keyword = opcode + 1;
  if (cc.token != TK_IDENT)
    return false;
  auto kind = AsmLstMatch(cc.cur_str, kinds);
  if (kind < REGT_R8 || LexRaw(cc) != TK_IDENT)
    return false;
  auto *name = const_cast<char *>(cc.cur_str);
  cc.cur_str = nullptr;
  if (kind == opcode) {
    bool okay = AsmPrsOpcode(cc, table, heap, name);
    Free(name);
    return okay;
  }
  if (LexRaw(cc) != TK_I64 || cc.cur_i64 < 0 ||
      (kind <= REGT_XMM && cc.cur_i64 > 255)) {
    Free(name);
    return false;
  }
  auto val = cc.cur_i64;
  uint32_t type = kind <= REGT_XMM  ? HTT_REG
                  : kind == keyword ? HTT_KEYWORD
                                    : HTT_ASM_KEYWORD;
  if (HashFind(name, table, type) || LexRaw(cc) != ';') {
    Free(name);
    return false;
  }
  auto *entry = reinterpret_cast<CHash *>(
      CAlloc(type == HTT_REG ? sizeof(CHashReg) : sizeof(CHashGeneric), heap));
  if (entry) {
    entry->str = StrNew(name, heap);
    if (!entry->str) {
      Free(entry);
      entry = nullptr;
    }
  }
  Free(name);
  if (!entry)
    return false;
  entry->type = type;
  if (type == HTT_REG) {
    auto *reg = reinterpret_cast<CHashReg *>(entry);
    reg->reg_num = val;
    reg->reg_type = kind;
  } else
    reinterpret_cast<CHashGeneric *>(entry)->user_data0 = val;
  HashAdd(entry, table);
  return true;
}

bool AsmHashLoad()
{
  CMemLock lock(asm_hash_lock);
  if (asm_hash)
    return true;
  auto *source = FileReadCpp("::/Compiler/OpCodes.DD", nullptr, nullptr);
  if (!source)
    return false;
  auto *heap = adam_task->data_heap;
  auto *table = HashTableNew(1024, heap);
  if (!table) {
    Free(source);
    return false;
  }
  CCmpCtrl cc;
  CLexFile file;
  LexSourceInit(cc, file, reinterpret_cast<const char *>(source), 0,
                "::/Compiler/OpCodes.DD");
  bool okay = true;
  while (LexRaw(cc) > TK_EOF)
    if (!AsmPrsHashEntry(cc, table, heap)) {
      okay = false;
      break;
    }
  okay = okay && cc.token == TK_EOF;
  LexSourceDel(cc);
  Free(source);
  if (okay)
    okay=UAsmHashLoad(*table,heap);
  if (okay)
    asm_hash = table;
  else
    HashTableDelCpp(table);
  return okay;
}

const CHash *AsmHashFind(const char *name, uint32_t mask)
{
  CMemLock lock(asm_hash_lock);
  return HashFind(name, asm_hash, mask);
}

static bool CmpIntMembers(CHashTable *table, CHashClass &cls)
{
  static constexpr struct
  {
    const char *name, *type;
    unsigned size;
  } views[]{{"i8", "I8i", 1},  {"u8", "U8i", 1},  {"i16", "I16", 2},
            {"u16", "U16", 2}, {"i32", "I32", 4}, {"u32", "U32", 4}};
  auto *heap = CurrentTask()->data_heap;
  for (const auto &view : views) {
    if (view.size >= cls.size)
      break;
    auto *type = FindType(view.type, table);
    auto *name = StrNew(view.name, heap);
    auto *member = name ? MemberAdd(cls, name, *type, 0) : nullptr;
    if (!member) {
      Free(name);
      return false;
    }
    auto count = cls.size / view.size;
    auto *dim = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
    if (!dim)
      return false;
    dim->cnt = count;
    dim->total_cnt = 1;
    member->dim = {dim, 0, count};
    member->size = cls.size;
  }
  return true;
}

bool CmpDefine(CHashTable *table, const char *name, const char *value)
{
  auto *heap = CurrentTask()->data_heap;
  auto *entry = reinterpret_cast<CHashDefineStr *>(
      CAlloc(sizeof(CHashDefineStr), heap));
  if (!entry)
    return false;
  entry->sym.hash.str = StrNew(name, heap);
  entry->sym.hash.type = HTT_DEFINE_STR;
  entry->data = StrNew(value, heap);
  entry->cnt = -1;
  if (!entry->sym.hash.str || !entry->data) {
    HashDel(&entry->sym.hash);
    return false;
  }
  HashAdd(&entry->sym.hash, table);
  return true;
}

static bool CmpFillHash(CHashTable *table)
{
  if (!AsmHashLoad())
    return false;
  auto *heap = CurrentTask()->data_heap;
  bool seen[KW_NOARGPOP + 1]{};
  for (int64_t bucket = 0; bucket <= asm_hash->mask; bucket++)
    for (auto *hash = asm_hash->body[bucket]; hash; hash = hash->next) {
      if (hash->type != HTT_KEYWORD)
        continue;
      auto value = reinterpret_cast<const CHashGeneric *>(hash)->user_data0;
      if (value > KW_NOARGPOP || seen[value])
        return false;
      auto *entry =
          reinterpret_cast<CHashGeneric *>(CAlloc(sizeof(CHashGeneric), heap));
      auto *name = entry ? StrNew(hash->str, heap) : nullptr;
      if (!name) {
        Free(entry);
        return false;
      }
      entry->hash.str = name;
      entry->hash.type = HTT_KEYWORD;
      entry->user_data0 = value;
      HashAdd(&entry->hash, table);
      seen[value] = true;
    }
  for (bool defined : seen)
    if (!defined)
      return false;
  for (const auto &type : internal_types_table) {
    auto *entry = PrsClassNew();
    auto *name = entry ? StrNew(reinterpret_cast<const char *>(type.name), heap)
                       : nullptr;
    if (!name) {
      Free(entry);
      return false;
    }
    entry->sym.hash.str = name;
    entry->sym.hash.type = HTT_INTERNAL_TYPE;
    entry->raw_type = type.type;
    entry->flags |= CF_INTERNAL_TYPE;
    entry->size = type.size;
    HashAdd(&entry->sym.hash, table);
  }
  static constexpr struct
  {
    const char *name;
    CRawType type;
  } types[]{{"U16", RT_U16}, {"I16", RT_I16}, {"U32", RT_U32},
            {"I32", RT_I32}, {"U64", RT_U64}, {"I64", RT_I64}};
  for (const auto &type : types) {
    auto *entry = PrsClassNew();
    auto *name = entry ? StrNew(type.name, heap) : nullptr;
    if (!name) {
      Free(entry);
      return false;
    }
    entry->sym.hash.str = name;
    entry->size = TypeSize(type.type);
    HashAdd(&entry->sym.hash, table);
  }
  for (const auto &type : types) {
    char name[6];
    auto len = StrLen(type.name);
    MemCpy(name, type.name, len);
    name[len] = 'i';
    name[len + 1] = 0;
    auto *cls = FindType(type.name, table);
    cls->fwd_class = FindType(name, table);
    if (!CmpIntMembers(table, *cls))
      return false;
  }
  constexpr struct {
    const char *name;
    uint64_t value;
  } constants[]{{"SF_RBP",0},{"SF_RIP",8},{"SF_ARG1",16},{"SF_ARG2",24},
                {"SF_ARG3",32},{"SF_ARG4",40},{"SF_ARG5",48},{"SF_ARG6",56},
                {"SF_ARG7",64},{"SF_ARG8",72},{"CH_SPACE",' '}};
  for (const auto &v : constants) {
    auto *entry = reinterpret_cast<CHashExport *>(CAlloc(sizeof(CHashExport), heap));
    auto *name = entry ? StrNew(v.name, heap) : nullptr;
    if (!name) {
      Free(entry);
      return false;
    }
    entry->sym.hash.str = name;
    entry->sym.hash.type = HTT_EXPORT_SYS_SYM | HTF_IMM;
    entry->val = v.value;
    HashAdd(&entry->sym.hash, table);
  }
  constexpr struct {
    const char *name, *data;
  } defines[]{
      {"NULL", "0"}, {"TRUE", "1"}, {"FALSE", "0"}, {"ON", "1"}, {"OFF", "0"},
      {"OPTf_ECHO", "0x00"}, {"OPTf_TRACE", "0x01"},
      {"OPTf_WARN_UNUSED_VAR", "0x10"}, {"OPTf_WARN_PAREN", "0x11"},
      {"OPTf_WARN_DUP_TYPES", "0x12"}, {"OPTf_WARN_HEADER_MISMATCH", "0x13"},
      {"OPTf_EXTERNS_TO_IMPORTS", "0x20"}, {"OPTf_KEEP_PRIVATE", "0x21"},
      {"OPTf_NO_REG_VAR", "0x22"}, {"OPTf_GLBLS_ON_DATA_HEAP", "0x23"},
      {"OPTf_NO_BUILTIN_CONST", "0x24"}, {"OPTf_USE_IMM64", "0x25"},
      {"IDTET_TASK", "0x05"}, {"IDTET_IRQ", "0x0E"}, {"IDTET_TRAP", "0x0F"},
      {"I_DIV_ZERO", "0x00"}, {"I_SINGLE_STEP", "0x01"}, {"I_NMI", "0x02"},
      {"I_BPT", "0x03"}, {"I_PAGE_FAULT", "0x0E"}, {"I_TIMER", "0x20"},
      {"I_MP_CRASH", "0x30"}, {"I_WAKE", "0x31"}, {"I_DBG", "0x32"},
      {"I_USER", "0x40"},
      {"RFLAGf_CARRY", "0"}, {"RFLAGf_PARITY", "2"}, {"RFLAGf_AUX_CARRY", "4"},
      {"RFLAGf_ZERO", "6"}, {"RFLAGf_SIGN", "7"}, {"RFLAGf_TRAP", "8"},
      {"RFLAGf_INT", "9"}, {"RFLAGf_DIR", "10"}, {"RFLAGf_OVERFLOW", "11"},
      {"RFLAGf_IOPL0", "12"}, {"RFLAGf_IOPL1", "13"}, {"RFLAGf_NESTED_TASK", "14"},
      {"RFLAGf_RESUME", "16"}, {"RFLAGf_V8086", "17"}, {"RFLAGf_ALIGN_CHECK", "18"},
      {"RFLAGf_VINT", "19"}, {"RFLAGf_VINT_PENDING", "20"}, {"RFLAGf_ID", "21"},
      {"RFLAGG_START", "0x0000"}, {"RFLAGG_NORMAL", "(1<<RFLAGf_INT)"},
      {"LAPIC_BASE", "0xFEE00000"}, {"LAPIC_EOI", "(LAPIC_BASE+0x0B0)"},
      {"IOAPIC_REG", "0xFEC00000"}, {"IOAPIC_DATA", "0xFEC00010"},
      {"IOAPICID", "0x00"}, {"IOAPICVER", "0x01"},
      {"IOAPICARB", "0x02"}, {"IOREDTAB", "0x10"},
      {"Ff_INTERRUPT", "8"}, {"Ff_HASERRCODE", "9"},
      {"Ff_INTERNAL", "12"}, {"Ff__EXTERN", "13"},
      {"CCF_CMD_LINE", "0x001"}, {"CCF_PMT", "0x002"}, {"CCF_QUESTION_HELP", "0x004"},
      {"CCf_PMT", "1"},
      {"CCF_JUST_LOAD", "0x040"}, {"CCF_KEEP_NEW_LINES", "0x080"},
      {"CMPF_ASM_BLK", "1"}, {"CMPF_ONE_ASM_INS", "2"},
      {"CMPF_LEX_FIRST", "4"}, {"CMPF_PRS_SEMICOLON", "8"},
      {"QUE_VECT_U8_CNT", "512"},
      {"KW_INCLUDE", "0"}, {"KW_DEFINE", "1"}, {"KW_UNION", "2"}, {"KW_CATCH", "3"},
      {"KW_CLASS", "4"}, {"KW_TRY", "5"}, {"KW_IF", "6"}, {"KW_ELSE", "7"},
      {"KW_FOR", "8"}, {"KW_WHILE", "9"}, {"KW_EXTERN", "10"}, {"KW__EXTERN", "11"},
      {"KW_RETURN", "12"}, {"KW_SIZEOF", "13"}, {"KW__INTERN", "14"}, {"KW_DO", "15"},
      {"KW_ASM", "16"}, {"KW_GOTO", "17"}, {"KW_EXE", "18"}, {"KW_BREAK", "19"},
      {"KW_SWITCH", "20"}, {"KW_START", "21"}, {"KW_END", "22"}, {"KW_CASE", "23"},
      {"KW_DFT", "24"}, {"KW_PUBLIC", "25"}, {"KW_OFFSET", "26"}, {"KW_IMPORT", "27"},
      {"KW__IMPORT", "28"}, {"KW_IFDEF", "29"}, {"KW_IFNDEF", "30"},
      {"KW_IFAOT", "31"}, {"KW_IFJIT", "32"}, {"KW_ENDIF", "33"}, {"KW_ASSERT", "34"},
      {"KW_REG", "35"}, {"KW_NOREG", "36"}, {"KW_LASTCLASS", "37"},
      {"KW_NO_WARN", "38"}, {"KW_HELP_INDEX", "39"}, {"KW_HELP_FILE", "40"},
      {"KW_STATIC", "41"}, {"KW_LOCK", "42"}, {"KW_DEFINED", "43"},
      {"KW_INTERRUPT", "44"}, {"KW_HASERRCODE", "45"}, {"KW_ARGPOP", "46"},
      {"KW_NOARGPOP", "47"},
      {"_CFG_HEAP_DBG", "FALSE"},
      {"MEM_PAG_BITS", "9"},
      {"MEM_PAG_SIZE", "(1<<MEM_PAG_BITS)"},
      {"MEM_HEAP_HASH_SIZE", "1024"},
      {"MEM_FREE_PAG_HASH_SIZE", "0x100"},
      {"MEM_EXTRA_HASH2_PAGS", "2"},
      {"BPlf_LOCKED", "0"}, {"HClf_LOCKED", "0"},
      {"MBS_USED_SIGNATURE_VAL", "'MBUs'"}, {"MBS_UNUSED_SIGNATURE_VAL", "'MBUn'"},
      {"HEAP_CTRL_SIGNATURE_VAL", "'HcSV'"},
      {"__DATE__", R"HC(#exe{StreamPrint("\"%D\"",Now);})HC"},
      {"__TIME__", R"HC(#exe{StreamPrint("\"%T\"",Now);})HC"},
      {"__LINE__", "#exe{StreamPrint(\"%d\",Fs->last_cc->lex_include_stk->line_num);}"},
      {"__CMD_LINE__", "#exe{StreamPrint(\"%d\",Fs->last_cc->flags&CCF_CMD_LINE &&"
                         " Fs->last_cc->lex_include_stk->depth<1);}"},
      {"__FILE__", R"HC(#exe{StreamPrint("\"%s\"",Fs->last_cc->lex_include_stk->full_name);})HC"},
      {"__DIR__", "#exe{StreamDir;}"},
      {"I8_MIN", "(-0x80)"}, {"I8_MAX", "0x7F"},
      {"REG_NONE", "32"}, {"REG_REGS_NUM", "16"},
      {"U8_MIN", "0"}, {"U8_MAX", "0xFF"},
      {"I16_MIN", "(-0x8000)"}, {"I16_MAX", "0x7FFF"},
      {"U16_MIN", "0"}, {"U16_MAX", "0xFFFF"},
      {"I32_MIN", "(-0x80000000)"}, {"I32_MAX", "0x7FFFFFFF"},
      {"U32_MIN", "0"}, {"U32_MAX", "0xFFFFFFFF"},
      {"I64_MIN", "(-0x8000000000000000)"}, {"I64_MAX", "0x7FFFFFFFFFFFFFFF"},
      {"U64_MIN", "0"}, {"U64_MAX", "0xFFFFFFFFFFFFFFFF"},
      {"INVALID_PTR", "I64_MAX"},
      {"LDF_NO_ABSS", "1"}, {"LDF_JUST_LOAD", "2"}, {"LDF_SILENT", "4"},
      {"BIN_SIGNATURE_VAL", "'TOSB'"},
      {"IET_END", "0"},
      {"IET_REL_I0", "2"}, {"IET_IMM_U0", "3"},
      {"IET_REL_I8", "4"}, {"IET_IMM_U8", "5"},
      {"IET_REL_I16", "6"}, {"IET_IMM_U16", "7"},
      {"IET_REL_I32", "8"}, {"IET_IMM_U32", "9"},
      {"IET_REL_I64", "10"}, {"IET_IMM_I64", "11"},
      {"IEF_IMM_NOT_REL", "1"},
      {"IET_REL32_EXPORT", "16"}, {"IET_IMM32_EXPORT", "17"},
      {"IET_REL64_EXPORT", "18"}, {"IET_IMM64_EXPORT", "19"},
      {"IET_ABS_ADDR", "20"},
      {"IET_CODE_HEAP", "21"}, {"IET_ZEROED_CODE_HEAP", "22"},
      {"IET_DATA_HEAP", "23"}, {"IET_ZEROED_DATA_HEAP", "24"},
      {"IET_MAIN", "25"},
      {"U64_F64_MAX", "(0x43F0000000000000(F64))"},
      {"F64_MIN", "(0xFFEFFFFFFFFFFFFF(F64))"},
      {"F64_MAX", "(0x7FEFFFFFFFFFFFFF(F64))"},
      {"inf", "(0x7FF0000000000000(F64))"},
      {"\xEC", "(0x7FF0000000000000(F64))"},
      {"exp_1", "(0x4005BF0A8B145769(F64))"},
      {"log2_10", "(0x400A934F0979A371(F64))"},
      {"log2_e", "(0x3FF71547652B82FE(F64))"},
      {"log10_2", "(0x3FD34413509F79FF(F64))"},
      {"loge_2", "(0x3FE62E42FEFA39EF(F64))"},
      {"sqrt2", "(0x3FF6A09E667F3BCD(F64))"},
      {"eps", "(0x3CB0000000000000(F64))"},
      {"HTt_EXPORT_SYS_SYM", "0"}, {"HTt_IMPORT_SYS_SYM", "1"},
      {"HTt_DEFINE_STR", "2"}, {"HTt_GLBL_VAR", "3"}, {"HTt_CLASS", "4"},
      {"HTt_INTERNAL_TYPE", "5"}, {"HTt_FUN", "6"}, {"HTt_WORD", "7"},
      {"HTt_DICT_WORD", "8"}, {"HTt_KEYWORD", "9"}, {"HTt_ASM_KEYWORD", "10"},
      {"HTt_OPCODE", "11"}, {"HTt_REG", "12"}, {"HTt_FILE", "13"},
      {"HTt_MODULE", "14"}, {"HTt_HELP_FILE", "15"}, {"HTt_FRAME_PTR", "16"},
      {"HTt_TYPES_NUM", "17"}, {"HTf_PRIVATE", "23"}, {"HTf_PUBLIC", "24"},
      {"HTf_EXPORT", "25"}, {"HTf_IMPORT", "26"}, {"HTf_IMM", "27"},
      {"HTf_GOTO_LABEL", "28"}, {"HTf_RESOLVED", "29"}, {"HTf_UNRESOLVED", "30"},
      {"HTf_LOCAL", "31"}, {"HTT_INVALID", "0"},
      {"HTT_EXPORT_SYS_SYM", "0x00001"}, {"HTT_IMPORT_SYS_SYM", "0x00002"},
      {"HTT_DEFINE_STR", "0x00004"}, {"HTT_GLBL_VAR", "0x00008"},
      {"HTT_CLASS", "0x00010"}, {"HTT_INTERNAL_TYPE", "0x00020"},
      {"HTT_FUN", "0x00040"}, {"HTT_WORD", "0x00080"},
      {"HTT_DICT_WORD", "0x00100"}, {"HTT_KEYWORD", "0x00200"},
      {"HTT_ASM_KEYWORD", "0x00400"}, {"HTT_OPCODE", "0x00800"},
      {"HTT_REG", "0x01000"}, {"HTT_FILE", "0x02000"}, {"HTT_MODULE", "0x04000"},
      {"HTT_HELP_FILE", "0x08000"}, {"HTT_FRAME_PTR", "0x10000"},
      {"HTG_TYPE_MASK", "0x1FFFF"}, {"HTF_PRIVATE", "0x00800000"},
      {"HTF_PUBLIC", "0x01000000"}, {"HTF_EXPORT", "0x02000000"},
      {"HTF_IMPORT", "0x04000000"}, {"HTF_IMM", "0x08000000"},
      {"HTF_GOTO_LABEL", "0x10000000"}, {"HTF_RESOLVE", "0x20000000"},
      {"HTF_UNRESOLVED", "0x40000000"}, {"HTF_LOCAL", "0x80000000"},
      {"HTG_FLAGS_MASK", "0xFF000000"},
      {"HTG_SRC_SYM", "(HTT_DEFINE_STR|HTT_GLBL_VAR|HTT_FUN|HTT_CLASS|HTT_EXPORT_SYS_SYM|HTT_HELP_FILE)"},
      {"HTG_ALL", "-1"},
      {"SE_NOISE", "0"}, {"SE_SWEEP", "1"},
      {"MV_FILE_MAX", "0x007FF000"},
      {"WF_NULL", "0"}, {"WF_SQUARE", "1"}, {"WF_SINE", "2"}, {"WF_TRI", "3"},
      {"WF_SAWTOOTH", "4"}, {"WF_NOISE", "5"}, {"WF_WAVEFORMS_NUM", "6"},
      {"LMF_IGNORE_CASE", "1"}, {"LMF_EXACT", "2"},
      {"MLMF_IS_STR", "1"},
      {"SUF_REM_CTRL_CHARS", "0x001"}, {"SUF_REM_LEADING", "0x002"},
      {"SUF_REM_TRAILING", "0x004"}, {"SUF_REM_SPACES", "0x008"},
      {"SUF_SINGLE_SPACE", "0x010"}, {"SUF_TO_UPPER", "0x020"},
      {"SUF_TO_LOWER", "0x040"}, {"SUF_S2T", "0x080"},
      {"SUF_T2S", "0x100"}, {"SUF_SCALE_INDENT", "0x200"},
      {"SUF_SAFE_DOLLAR", "0x400"}, {"SFF_IGNORE_CASE", "1"},
      {"SFF_WHOLE_LABELS_BEFORE", "2"}, {"SFF_WHOLE_LABELS_AFTER", "4"},
      {"SFG_WHOLE_LABELS", "6"},
      {"pi", "(0x400921FB54442D18(F64))"},
      {"BLACK","0"}, {"BLUE","1"}, {"GREEN","2"}, {"CYAN","3"},
      {"RED","4"}, {"PURPLE","5"}, {"BROWN","6"}, {"LTGRAY","7"},
      {"DKGRAY","8"}, {"LTBLUE","9"}, {"LTGREEN","10"}, {"LTCYAN","11"},
      {"LTRED","12"}, {"LTPURPLE","13"}, {"YELLOW","14"}, {"WHITE","15"},
      {"COLORS_NUM","16"},
      {"BMP_COLORS_NUM","16"},
      {"TRANSPARENT","0xFF"}, {"COLOR_INVALID","16"}, {"COLOR_MONO","0xFF"},
      {"\xE3", "(0x400921FB54442D18(F64))"},
      {"GR_SCALE","(1<<32)"},
      {"GR_Z_ALL","0x3FFFFFFF"},
      {"VGAM_GRAPHICS","0xA0000"}, {"VGAM_TEXT","0xB8000"},
      {"VGAP_ATTR_INDEX","0x03C0"}, {"VGAP_ATTR_DATA_WRITE","0x03C0"},
      {"VGAP_ATTR_DATA_READ","0x03C1"}, {"VGAP_MISC_OUTPUT","0x03C2"},
      {"VGAP_IDX","0x03C4"}, {"VGAP_DATA","0x03C5"},
      {"VGAP_PALETTE_MASK","0x03C6"}, {"VGAP_REG_READ","0x03C7"},
      {"VGAP_REG_WRITE","0x03C8"}, {"VGAP_PALETTE_DATA","0x03C9"},
      {"VGAP_CRTC_INDEX","0x03D4"}, {"VGAP_CRTC_DATA","0x03D5"},
      {"VGAP_INPUT_STAT","0x03DA"}, {"VGAR_MAP_MASK","0x02"},
      {"SPG_TYPE_MASK","0x7F"}, {"SPF_SEL","0x80"}, {"SPf_SEL","7"},
      {"SPT_END","0"}, {"SPT_COLOR","1"}, {"SPT_DITHER_COLOR","2"},
      {"SPT_THICK","3"}, {"SPT_PLANAR_SYMMETRY","4"}, {"SPT_TRANSFORM_ON","5"},
      {"SPT_TRANSFORM_OFF","6"}, {"SPT_SHIFT","7"}, {"SPT_PT","8"},
      {"SPT_POLYPT","9"}, {"SPT_LINE","10"}, {"SPT_POLYLINE","11"},
      {"SPT_RECT","12"}, {"SPT_ROTATED_RECT","13"}, {"SPT_CIRCLE","14"},
      {"SPT_ELLIPSE","15"}, {"SPT_POLYGON","16"}, {"SPT_BSPLINE2","17"},
      {"SPT_BSPLINE2_CLOSED","18"}, {"SPT_BSPLINE3","19"},
      {"SPT_BSPLINE3_CLOSED","20"}, {"SPT_FLOOD_FILL","21"},
      {"SPT_FLOOD_FILL_NOT","22"},
      {"SPT_BITMAP","23"}, {"SPT_MESH","24"}, {"SPT_SHIFTABLE_MESH","25"},
      {"SPT_ARROW","26"}, {"SPT_TEXT","27"}, {"SPT_TEXT_BOX","28"},
      {"SPT_TEXT_DIAMOND","29"},
      {"JIFFY_FREQ","1000"}, {"TASKf_NONTIMER_RAND","14"},
      {"DYING_JIFFIES","ToI64(JIFFY_FREQ/5)"},
      {"CPUf_RAN_A_TASK","0"}, {"CPUf_DYING_TASK_QUE","1"},
      {"RLf_16BIT","0"}, {"RLf_VGA","1"}, {"RLf_32BIT","2"}, {"RLf_PATCHED","3"},
      {"RLf_16MEG_SYS_CODE_BP","4"}, {"RLf_64BIT","5"}, {"RLf_16MEG_ADAM_HEAP_CTRL","6"},
      {"RLf_FULL_HEAPS","7"}, {"RLf_RAW","8"}, {"RLf_INTERRUPTS","9"}, {"RLf_BLKDEV","10"},
      {"RLf_MP","11"}, {"RLf_COMPILER","12"}, {"RLf_DOC","13"}, {"RLf_WINMGR","14"},
      {"RLf_REGISTRY","15"}, {"RLf_HOME","16"}, {"RLf_AUTO_COMPLETE","17"},
      {"RLf_ADAM_SERVER","18"}, {"RLf_ONCE_ADAM","19"}, {"RLf_ONCE_USER","20"},
      {"RLF_16BIT","0x000001"}, {"RLF_VGA","0x000002"}, {"RLF_32BIT","0x000004"},
      {"RLF_PATCHED","0x000008"}, {"RLF_16MEG_SYS_CODE_BP","0x000010"},
      {"RLF_64BIT","0x000020"}, {"RLF_16MEG_ADAM_HEAP_CTRL","0x000040"},
      {"RLF_FULL_HEAPS","0x000050"}, {"RLF_RAW","0x000100"}, {"RLF_INTERRUPTS","0x000200"},
      {"RLF_BLKDEV","0x000400"}, {"RLF_MP","0x000800"}, {"RLF_COMPILER","0x001000"},
      {"RLF_DOC","0x002000"}, {"RLF_WINMGR","0x004000"}, {"RLF_REGISTRY","0x008000"},
      {"RLF_HOME","0x010000"}, {"RLF_AUTO_COMPLETE","0x020000"},
      {"RLF_ADAM_SERVER","0x040000"}, {"RLF_ONCE_ADAM","0x080000"}, {"RLF_ONCE_USER","0x100000"},
      {"RWF_IN_DOLLAR","1"}, {"RWF_LAST_DOLLAR","2"},
      {"RWF_SHOW_DOLLAR","4"}, {"RWF_SCROLL","8"},
      {"TASKf_TASK_LOCK","0"}, {"TASKf_CMD_LINE_PMT","4"},
      {"TASKf_INPUT_FILTER_TASK","5"}, {"TASKf_DISABLE_BPTS","8"},
      {"TASKf_AWAITING_MSG","9"}, {"TASKf_KILL_AFTER_DBG","13"},
      {"_RAX","Fs->rax"}, {"_RBX","Fs->rbx"}, {"_RCX","Fs->rcx"},
      {"_RDX","Fs->rdx"}, {"_RSI","Fs->rsi"}, {"_RDI","Fs->rdi"},
      {"_RBP","Fs->rbp"}, {"_RSP","Fs->rsp"}, {"_RIP","Fs->rip"},
      {"_R8","Fs->r8"}, {"_R9","Fs->r9"}, {"_R10","Fs->r10"},
      {"_R11","Fs->r11"}, {"_R12","Fs->r12"}, {"_R13","Fs->r13"},
      {"_R14","Fs->r14"}, {"_R15","Fs->r15"},
      {"TASKf_BREAK_LOCKED","10"}, {"TASKf_PENDING_BREAK","11"}, {"TASKf_BREAK_TO_SHIFT_ESC","12"},
      {"ATTRF_BLINK","0x10000000"}, {"ATTRF_INVERT","0x20000000"},
      {"ATTRF_SEL","0x40000000"}, {"ATTRF_UNDERLINE","0x80000000"},
      {"DOCET_SEL", "0x40000000"}, {"DOCEF_SEL", "0x40000000"},
      {"DOCEt_SEL", "30"}, {"DOCEf_SEL", "30"},
      {"ATTRf_BLINK","28"}, {"ATTRf_INVERT","29"},
      {"ATTRf_SEL","30"}, {"ATTRf_UNDERLINE","31"},
      {"FONT_WIDTH","8"}, {"FONT_HEIGHT","8"},
      {"WINMGR_FPS","(30000.0/1001)"}, {"WINMGR_PERIOD","(1001/30000.0)"},
      {"GR_WIDTH","640"}, {"GR_HEIGHT","480"},
      {"DCF_COMPRESSED","1"}, {"DCF_PALETTE","2"}, {"DCF_NO_TRANSPARENTS","4"},
      {"DCF_TRANSFORMATION","0x100"}, {"DCF_SYMMETRY","0x200"},
      {"DCF_JUST_MIRROR","0x400"}, {"DCF_LOCATE_NEAREST","0x800"},
      {"DCF_DONT_DRAW","0x1000"}, {"DCF_ALIAS","0x2000"},
      {"DCF_SCRN_BITMAP","0x4000"}, {"DCF_FILL_NOT_COLOR","0x8000"},
      {"DCF_RECORD_EXTENTS","0x10000"}, {"DCF_ON_TOP","0x20000"},
      {"DCSF_COMPRESSED","1"}, {"DCSF_PALETTE_GET","2"},
      {"DCS_SIGNATURE_VAL","0x53437644"},
      {"ROPB_EQU","0x00"}, {"ROPB_XOR","0x01"},
      {"ROPB_COLLISION","0x02"}, {"ROPB_MONO","0x03"},
      {"ROPBF_HALF_RANGE_COLOR","0x10"}, {"ROPBF_TWO_SIDED","0x20"},
      {"ROPBF_DITHER","0x40"}, {"ROPBF_PROBABILITY_DITHER","0x80"},
      {"ROP_EQU","0"}, {"ROP_XOR","0x100"}, {"ROP_COLLISION","0x200"},
      {"ROP_MONO","0x300"}, {"ROPF_HALF_RANGE_COLOR","0x1000"},
      {"ROPF_TWO_SIDED","0x2000"}, {"ROPF_DITHER","0x40000000"},
      {"ROPF_PROBABILITY_DITHER","0x80000000"},
      {"ARf_FLOODFILL","0"}, {"ARf_CSPRITE_INS_CLIP","1"},
      {"ARf_PLANAR_SYMMETRY","2"}, {"ARf_PSALMODY_JUKEBOX","3"},
      {"ARf_MESH_ED","4"}, {"ARf_CSPRITE_PTS_RECTANGLES","5"}, {"ARf_MANAGE_SLIDER","6"},
      {"ST_WARN_ST","\"$$RED$$$$BK,1$$WARNING:$$FG$$$$BK,0$$ \""},
      {"COLORROP_BITS","16"}, {"COLORROP_COLORS_MASK","0x00FF00FF"},
      {"COLORROP_NO_ROP0_MASK","0xFFFF00FF"},
      {"CH_CTRLA", "0x01"}, {"CH_CTRLB", "0x02"}, {"CH_CTRLC", "0x03"},
      {"CH_CTRLD", "0x04"}, {"CH_CTRLE", "0x05"}, {"CH_CTRLF", "0x06"},
      {"CH_CTRLG", "0x07"}, {"CH_CTRLH", "0x08"}, {"CH_CTRLI", "0x09"},
      {"CH_CTRLJ", "0x0A"}, {"CH_CTRLK", "0x0B"}, {"CH_CTRLL", "0x0C"},
      {"CH_CTRLM", "0x0D"}, {"CH_CTRLN", "0x0E"}, {"CH_CTRLO", "0x0F"},
      {"CH_CTRLP", "0x10"}, {"CH_CTRLQ", "0x11"}, {"CH_CTRLR", "0x12"},
      {"CH_CTRLS", "0x13"}, {"CH_CTRLT", "0x14"}, {"CH_CTRLU", "0x15"},
      {"CH_CTRLV", "0x16"}, {"CH_CTRLW", "0x17"}, {"CH_CTRLX", "0x18"},
      {"CH_CTRLY", "0x19"}, {"CH_CTRLZ", "0x1A"},
      {"CH_CURSOR", "0x05"}, {"CH_BACKSPACE", "0x08"},
      {"CH_ESC", "0x1B"},
      {"CH_SHIFT_ESC", "0x1C"},
      {"CH_SHIFT_SPACE", "0x1F"},
      {"GSF_SHIFT_ESC_EXIT", "1"},
      {"GSF_WITH_NEW_LINE", "2"},
      {"DOCF_NO_CURSOR", "0x8"}, {"DOCF_BORDER_DOC", "0x100"},
      {"DOCF_HIDE_CURSOR", "0x800"},
      {"DOCF_NO_SCROLL_BARS", "0x2000"}, {"DOCF_ALLOW_UNDO", "0x4000"},
      {"DOCf_HIDE_CURSOR", "11"}, {"DOCf_DONT_HIGHLIGHT_CURSOR", "12"},
      {"DOCf_NO_SCROLL_BARS", "13"},
      {"DOCf_AUTO_SAVE", "2"}, {"DOCF_AUTO_SAVE", "4"},
      {"DOCF_SUPERSCRIPT_MODE", "0x400000000"},
      {"DOCF_SUBSCRIPT_MODE", "0x800000000"}, {"DOCF_UNDO_DIRTY", "0x1000000000"},
      {"DOCf_SUPERSCRIPT_MODE", "34"}, {"DOCf_SUBSCRIPT_MODE", "35"},
      {"EF_REINDENT", "0"}, {"EF_CMP_CHK", "1"}, {"EF_RENUM_ASM", "2"},
      {"EF_CTRL_SLIDER", "3"}, {"EF_CH_SC", "4"},
      {"TSF_SAME_SONG", "1"},
      {"CDATE_FREQ", "49710"},
      {"STR_LEN", "144"}, {"CDIR_FILENAME_LEN", "38"}, {"CDIR_SIZE", "64"},
      {"ARC_BITS_MAX", "12"}, {"CT_NONE", "1"}, {"CT_7_BIT", "2"}, {"CT_8_BIT", "3"},
      {"BLK_SIZE_BITS", "9"}, {"BLK_SIZE", "512"}, {"DVD_BLK_SIZE", "2048"},
      {"DVD_BOOT_LOADER_SIZE", "2048"},
      {"STD_DISTRO_DVD_CFG", R"cfg("TB\nScale2Mem(2048,0x40000)\nT \n\n\n\n")cfg"},
      {"BOOT_RAM_BASE", "0x7C00"}, {"BOOT_RAM_LIMIT", "0x97000"},
      {"BOOT_STK_SIZE", "BLK_SIZE"},
      {"OC_NOP", "0x90"}, {"OC_JMP_REL8", "0xEB"},
      {"ISOT_BOOT_RECORD", "0"}, {"ISOT_PRI_VOL_DESC", "1"},
      {"ISOT_SUPPLEMENTARY_DESC", "2"}, {"ISOT_VOL_DRV_DESC", "3"},
      {"ISOT_TERMINATOR", "255"},
      {"BDT_NULL", "0"}, {"BDT_RAM", "1"}, {"BDT_ATA", "2"},
      {"BDT_ISO_FILE_READ", "3"}, {"BDT_ISO_FILE_WRITE", "4"}, {"BDT_ATAPI", "5"},
      {"MT_CD", "1"}, {"MT_DVD", "2"},
      {"BDT_TYPES_NUM", "6"}, {"DRVS_NUM", "26"}, {"BLKDEVS_NUM", "26"},
      {"BD_SIGNATURE_VAL", "0x56534442"}, {"DRV_SIGNATURE_VAL", "0x56535644"},
      {"SK_NAME", "0"}, {"SK_CLUS", "1"},
      {"BDF_INITIALIZED", "2"}, {"BDF_REMOVABLE", "1"}, {"BDF_READ_CACHE", "32"},
      {"DVlf_LOCKED", "0"}, {"BDlf_LOCKED", "0"},
      {"DSK_CACHE_HASH_SIZE", "0x2000"},
      {"DFT_CACHE_LINE_WIDTH", "128"},
      {"SEMA_DEBUG", "0"}, {"SEMA_RECORD_MACRO", "1"}, {"SEMA_SYS_TIMER", "2"},
      {"SEMA_SYS_DATE", "3"}, {"SEMA_DBG_MODE", "4"}, {"SEMA_SND", "5"},
      {"SEMA_HEAPLOG_ACTIVE", "6"}, {"SEMA_HEAPLOG_LOCK", "7"},
      {"SEMA_REFRESH_IN_PROGRESS", "8"}, {"SEMA_FLUSH_VGA_IMAGE", "9"},
      {"SEMA_SINGLE_USER", "10"}, {"SEMA_DSK_CACHE", "11"},
      {"SEMA_FAR_CALL32", "12"}, {"SEMA_DEV_MEM", "13"},
      {"SEMA_VGA", "14"}, {"SEMA_UPDATE_WIN_Z_BUF", "15"}, {"SEMA_TT", "16"},
      {"SEMA_MUTE", "17"}, {"SEMA_JUST_PUMP_MSGS", "18"},
      {"SEMA_TMBEAT", "19"}, {"SEMA_FIX", "20"}, {"SEMA_SEMAS_NUM", "21"},
      {"HPET_MAIN_CNT", "0xFED000F0"},
      {"EXT_WIN_TO_TOP", "0"}, {"EXT_WIN_FOCUS", "1"},
      {"EXT_HEAPLOG_MALLOC", "2"}, {"EXT_HEAPLOG_FREE", "3"},
      {"EXT_DBG_RESUME", "4"}, {"EXT_EXTS_NUM", "5"},
      {"MRT_UNUSED", "0"}, {"MRT_RAM", "1"}, {"MRT_DEV", "2"},
      {"MPN_VECT", "0x97"}, {"MP_VECT_ADDR", "(MPN_VECT*0x1000)"},
      {"CDATE_YEAR_DAYS", "365.24225"}, {"MEM_MIN_MEG", "512"},
      {"SYS_FIXED_AREA", "0x100000"}, {"SYS_16MEG_AREA_LIMIT", "0x1000000"},
      {"BDF_INIT_IN_PROGRESS", "128"},
      {"DOF_SIZE_MIN", "1"}, {"DOF_INTERCEPT_TASK_END", "2"},
      {"OS_OTHER", "0"}, {"OS_NATIVE", "1"}, {"OS_LINUX", "2"}, {"OS_WINDOWS", "3"},
      {"VM_OTHER", "0"}, {"VM_NATIVE", "1"}, {"VM_VMWARE", "2"},
      {"VM_QEMU", "3"}, {"VM_VIRTUALBOX", "4"},
      {"RR_UNREGISTER", "-1"}, {"RR_REGISTER", "0"}, {"RR_REREGISTER", "1"},
      {"DOCM_CANCEL", "-1"},
      {"DOC_DFT", "(-2147483648)"},
      {"DOF_DONT_HOME", "4"}, {"DOF_WIN_MAX", "8"}, {"DOF_DONT_TEXT_ATTR", "16"},
      {"DOF_DONT_WINMGR_SYNC", "32"}, {"DOF_DONT_SHOW", "64"},
      {"EDf_BAIL", "8"}, {"EDf_COLLAPSE", "9"}, {"EDf_UNCOLLAPSE", "10"},
      {"EDf_WAS_WRITE", "11"},
      {"EDF_BAIL", "(1<<8)"}, {"EDF_COLLAPSE", "(1<<9)"},
      {"EDF_UNCOLLAPSE", "(1<<10)"}, {"EDF_WAS_WRITE", "(1<<11)"},
      {"LK_FILE", "0"}, {"LK_FILE_ANCHOR", "1"}, {"LK_FILE_FIND", "2"},
      {"LK_FILE_LINE", "3"}, {"LK_MAN_PAGE", "4"}, {"LK_PLAIN", "5"},
      {"LK_PLAIN_FIND", "6"}, {"LK_PLAIN_LINE", "7"}, {"LK_BIBLE_FIND", "8"},
      {"LK_DEF", "9"}, {"LK_HELP_INDEX", "10"}, {"LK_ADDR", "11"},
      {"ACD_END_CHAR", "0"}, {"ACD_WORD_CHAR", "1"}, {"ACD_DEF_CHAR", "2"},
      {"ACD_PRONUNCIATION_CHAR", "3"}, {"ACD_POS_CHAR", "4"}, {"ACD_EXTRA_CHAR", "5"},
      {"AC_FILLINS_NUM", "10"}, {"ACD_BLK_SIZE", "0x4000"}, {"ACD_FILLINS_NUM", "10"},
      {"ACD_H1", "0"}, {"ACD_H1_END", "1"}, {"ACD_DEF", "2"}, {"ACD_DEF_END", "3"},
      {"ACD_PRONUNCIATION", "4"}, {"ACD_PRONUNCIATION_END", "5"},
      {"ACD_POS", "6"}, {"ACD_POS_END", "7"}, {"ACD_EXTRA", "8"}, {"ACD_EXTRA_END", "9"},
      {"ACD_WORD_FILENAME", "\"/Adam/AutoComplete/ACWords.DATA.Z\""},
      {"ACf_INIT_IN_PROGRESS", "0"},
      {"ACD_DEF_FILENAME", "\"/Adam/AutoComplete/ACDefs.DATA\""},
      {"ACD_DEF_FILENAME_Z", "\"/Adam/AutoComplete/ACDefs.DATA.Z\""},
      {"PROGRESS_BARS_NUM", "4"}, {"PROGRESS_DESC_LEN", "48"},
      {"LK_DOC", "12"}, {"LK_DOC_ANCHOR", "13"}, {"LK_DOC_FIND", "14"},
      {"LK_DOC_LINE", "15"}, {"LK_PLACE_ANCHOR", "16"},
      {"DOCf_FORM", "9"}, {"DOCF_FORM", "0x200"}, {"DOCF_SIZE_MIN", "0x400"},
      {"DOCF_PLAIN_TEXT", "1"}, {"DOCF_PLAIN_TEXT_TABS", "2"},
      {"DOCF_DBL_DOLLARS", "32"}, {"DOCf_COLOR_NAMES", "6"}, {"DOCF_COLOR_NAMES", "0x40"},
      {"DOCF_CARRIAGE_RETURN", "0x10"}, {"DOCF_DONT_SWAP_OUT", "0x100000"},
      {"DOCF_WORD_WRAP", "0x8000000"},
      {"DOCG_DBL_BUF_FLAGS", "(DOCF_OVERSTRIKE|DOCF_PLAIN_TEXT|DOCF_PLAIN_TEXT_TABS|"
          "DOCF_SIZE_MIN|DOCF_NO_CURSOR|DOCF_FORM|DOCF_DBL_DOLLARS|DOCF_DONT_SWAP_OUT|"
          "DOCF_DO_FULL_REFRESH|DOCF_BORDER_DOC|DOCF_HIDE_CURSOR|"
          "DOCF_DONT_HIGHLIGHT_CURSOR|DOCF_CARRIAGE_RETURN)"},
      {"CCF_DONT_FREE_BUF", "8"}, {"CCF_USE_LAST_U16", "0x0200000000"},
      {"CCf_USE_LAST_U16", "33"},
      {"TK_EOF", "0"}, {"TK_IDENT", "0x100"}, {"TK_STR", "0x101"}, {"TK_I64", "0x102"},
      {"TK_CHAR_CONST", "0x103"}, {"TK_F64", "0x104"},
      {"DOCF_OVERSTRIKE", "0x100000000"},
      {"RS_ATTR_DIR", "0x10"}, {"RS_ATTR_DELETED", "0x100"},
      {"BDF_READ_ONLY", "4"}, {"BDF_READ_ONLY_OVERRIDE", "8"},
      {"BDF_LAST_WAS_WRITE", "16"}, {"RS_ATTR_READ_ONLY", "1"},
      {"RS_ATTR_HIDDEN", "2"},
      {"FSt_FAT32", "2"}, {"FSt_REDSEA", "1"}, {"FSt_ISO9660", "3"},
      {"FSt_NTFS", "4"}, {"FSt_UNKNOWN", "5"},
      {"FStf_DISABLE", "15"}, {"FSG_TYPE_MASK", "0x7FFF"},
      {"RS_ATTR_RESIDENT", "0x200"}, {"RS_ATTR_COMPRESSED", "0x400"},
      {"RS_ATTR_CONTIGUOUS", "0x800"},
      {"FFB_NEXT_BLK", "0x7FFFFFFFFFFFFFFF"}, {"FF_WRITE", "1"},
      {"FF_NEW_FILE", "2"}, {"FF_BUF_DIRTY", "4"}, {"FF_NEEDS_WRITE", "8"},
      {"FF_CONTIGUOUS", "16"}, {"FF_USE_OLD_DATETIME", "32"},
      {"FUF_RECURSE", "1"}, {"FUF_DIFF", "2"}, {"FUF_DEL", "2"},
      {"FUF_IGNORE", "4"}, {"FUF_ALL", "8"}, {"FUF_CANCEL", "0x10"},
      {"FUF_REPLACE", "0x20"}, {"FUF_RISKY", "0x20"},
      {"FUF_PUBLIC", "0x40"}, {"FUF_MAP", "0x80"},
      {"FUf_RECURSE", "0"}, {"FUf_DIFF", "1"}, {"FUf_DEL", "1"},
      {"FUf_IGNORE", "2"}, {"FUf_ALL", "3"}, {"FUf_CANCEL", "4"},
      {"FUf_REPLACE", "5"}, {"FUf_RISKY", "5"}, {"FUf_PUBLIC", "6"}, {"FUf_MAP", "7"},
      {"DF_MODIFIED", "1"}, {"DF_DONT_MODIFIED", "2"},
      {"DF_REMAINDER_ALL_FILE1", "4"}, {"DF_REMAINDER_ALL_FILE2", "8"},
      {"DF_ABORT_FILE", "0x10"}, {"DF_ABORT_ALL_FILES", "0x20"},
      {"DF_NO_MORE_PMTS_THIS_FILE", "0x40"},
      {"FUf_EXPAND", "8"}, {"FUF_EXPAND", "0x100"},
      {"FUF_SINGLE", "0x200"},
      {"FUF_JUST_DIRS", "0x400"}, {"FUF_JUST_FILES", "0x800"},
      {"FUF_JUST_TXT", "0x1000"}, {"FUF_JUST_DD", "0x2000"},
      {"FUF_JUST_SRC", "0x4000"}, {"FUF_JUST_AOT", "0x8000"},
      {"FUF_JUST_JIT", "0x10000"}, {"FUF_JUST_GR", "0x20000"},
      {"FILEMASK_JIT", "\"*.HC*;*.HH*\""},
      {"FILEMASK_AOT", "\"*.HC*;*.HH*;*.PRJ*\""},
      {"FILEMASK_SRC", "\"*.HC*;*.HH*;*.IN*;*.PRJ*\""},
      {"FILEMASK_DD", "FILEMASK_SRC \";*.DD*\""},
      {"FILEMASK_TXT", "FILEMASK_DD \";*.TXT*\""},
      {"FILEMASK_GR", "\"*.GR*\""},
      {"ST_ERR_ST", "\"$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ \""},
      {"ST_WARN_ST", "\"$$RED$$$$BK,1$$WARNING:$$FG$$$$BK,0$$ \""},
      {"FUF_Z_OR_NOT_Z", "0x40000"}, {"FUF_CLUS_ORDER", "0x80000"},
      {"FUF_SCAN_PARENTS", "0x100000"}, {"FUF_FLATTEN_TREE", "0x200000"},
      {"FUF_WHOLE_LABELS", "0x400000"},
      {"FUF_WHOLE_LABELS_BEFORE", "0x800000"}, {"FUF_WHOLE_LABELS_AFTER", "0x1000000"},
      {"FUf_WHOLE_LABELS", "22"},
      {"FUf_WHOLE_LABELS_BEFORE", "23"}, {"FUf_WHOLE_LABELS_AFTER", "24"},
      {"FUG_FILES_FIND", "(FUF_RECURSE|FUF_SINGLE|FUF_CLUS_ORDER|"
          "FUF_JUST_DIRS|FUF_JUST_FILES|FUF_JUST_TXT|FUF_JUST_DD|"
          "FUF_JUST_SRC|FUF_JUST_AOT|FUF_JUST_JIT|FUF_JUST_GR|FUF_FLATTEN_TREE)"},
      {"DOCF_DONT_HIGHLIGHT_CURSOR", "0x1000"},
      {"DOC_SIGNATURE_VAL", "'DocS'"},
      {"DOCF_DONT_SHOW", "0x8000"},
      {"DOCF_BWD_MOVEMENT", "0x40000"},
      {"DOCf_IN_DOLLAR", "33"}, {"DOCF_IN_DOLLAR", "(1<<33)"},
      {"DOClf_LOCKED", "0"}, {"DOCf_BREAK_UNLOCKED", "22"},
      {"DOCF_BREAK_UNLOCKED", "0x400000"}, {"DOCSS_NORMAL", "0"},
      {"DOCSS_SINGLE_QUOTE", "1"}, {"DOCSS_DBL_QUOTE", "2"},
      {"DOCSS_COMMENT", "3"}, {"DOCSS_CPP_Z_COMMENT", "4"},
      {"DOC_COLOR_ALT_TEXT", "LTGRAY"}, {"DOC_COLOR_COMMENT", "GREEN"},
      {"DOC_COLOR_LINK", "RED"}, {"DOC_COLOR_MACRO", "LTBLUE"},
      {"DOC_COLOR_ANCHOR", "DKGRAY"}, {"DOC_COLOR_TREE", "PURPLE"},
      {"DOC_COLOR_PMT", "GREEN"}, {"DOC_COLOR_BIN", "LTGREEN"},
      {"DOC_COLOR_STR", "BROWN"}, {"DOC_COLOR_CHAR_CONST", "BROWN"},
      {"DOC_COLOR_EXPORT_SYS_SYM", "LTPURPLE"}, {"DOC_COLOR_DEFINE_STR", "CYAN"},
      {"DOC_COLOR_GLBL_VAR", "LTCYAN"}, {"DOC_COLOR_CLASS", "LTBLUE"},
      {"DOC_COLOR_FUN", "PURPLE"}, {"DOC_COLOR_KEYWORD", "BLUE"},
      {"DOC_COLOR_REG", "LTRED"},
      {"DOC_ATTR_DFT_TEXT", "(WHITE<<4+BLACK)"},
      {"DOCF_HAS_SONG", "0x10000"},
      {"DOCf_MORE", "17"}, {"DOCF_MORE", "0x20000"},
      {"DOCF_HIGHLIGHT", "DOCEF_HIGHLIGHT"},
      {"DOCF_BLINK", "ATTRF_BLINK"}, {"DOCF_INVERT", "ATTRF_INVERT"},
      {"DOCF_UNDERLINE", "ATTRF_UNDERLINE"}, {"DOC_SCROLL_SPEED", "8"},
      {"DOCf_DO_FULL_REFRESH", "21"}, {"DOCF_DO_FULL_REFRESH", "0x200000"},
      {"TASKf_IDLE", "3"}, {"TASKf_HAS_SONG", "7"},
      {"RECALCt_NORMAL", "0"}, {"RECALCt_FIND_CURSOR", "1"},
      {"DOCEF_FROM_START", "0x8000000000"},
      {"DOCEF_NO_CLICK_ON", "0x400000000000000"},
      {"DOCEF_DONT_DRAW", "0x800000000000000"},
      {"GOD_BAD_BITS", "4"}, {"GOD_GOOD_BITS", "24"},
      {"BIBLE_FILENAME", "\"::/Misc/Bible.TXT.Z\""}, {"LK_BIBLE_FIND", "8"},
      {"BOOT_SRC_NULL", "0"}, {"BOOT_SRC_ROM", "1"}, {"BOOT_SRC_RAM", "2"},
      {"BOOT_SRC_HARDDRV", "3"}, {"BOOT_SRC_DVD", "4"},
      {"DOCT_TEXT", "0"}, {"DOCT_NEW_LINE", "1"}, {"DOCT_SOFT_NEW_LINE", "2"},
      {"DOCT_TAB", "3"}, {"DOCT_PAGE_BREAK", "4"}, {"DOCT_CURSOR", "5"},
      {"DOCT_MARKER", "6"}, {"DOCT_PMT", "7"}, {"DOCT_CLEAR", "8"},
      {"DOCT_PAGE_LEN", "9"}, {"DOCT_LEFT_MARGIN", "10"}, {"DOCT_RIGHT_MARGIN", "11"},
      {"DOCT_HEADER", "12"}, {"DOCT_FOOTER", "13"}, {"DOCT_INDENT", "14"},
      {"DOCT_FOREGROUND", "15"}, {"DOCT_BACKGROUND", "16"},
      {"DOCT_DFT_FOREGROUND", "17"}, {"DOCT_DFT_BACKGROUND", "18"},
      {"DOCT_WORD_WRAP", "19"}, {"DOCT_HIGHLIGHT", "20"}, {"DOCT_BLINK", "21"},
      {"DOCT_INVERT", "22"}, {"DOCT_UNDERLINE", "23"},
      {"DOCT_SHIFTED_X", "24"}, {"DOCT_SHIFTED_Y", "25"},
      {"DOCT_CURSOR_MOVEMENT", "26"}, {"DOCT_ANCHOR", "27"},
      {"DOCT_LINK", "28"}, {"DOCT_BTTN", "29"}, {"DOCT_DATA", "30"},
      {"DOCT_CHECK_BOX", "31"}, {"DOCT_LST", "32"}, {"DOCT_MACRO", "33"},
      {"DOCT_MENU_VAL", "34"}, {"DOCT_HEX_ED", "35"}, {"DOCT_TREE", "36"},
      {"DOCT_SPRITE", "37"}, {"DOCT_INS_BIN", "38"}, {"DOCT_INS_BIN_SIZE", "39"},
      {"DOCT_SONG", "40"}, {"DOCT_HTML_CODE", "41"}, {"DOCT_ERROR", "42"},
      {"DOCT_TYPES_NUM", "43"},
      {"DOCE_LEN_DFT", "64"},
      {"DOCEF_TAG", "1"}, {"DOCEF_LEN", "2"}, {"DOCEF_AUX_STR", "4"}, {"DOCEF_DEFINE", "8"},
      {"DOCEF_HTML_LINK", "0x10"},
      {"DOCEF_LEFT_EXP", "0x20"}, {"DOCEF_LEFT_MACRO", "0x40"},
      {"DOCEF_RIGHT_EXP", "0x80"}, {"DOCEF_RIGHT_MACRO", "0x100"},
      {"DOCEF_HAS_BIN", "0x200"}, {"DOCEF_BIN_PTR_LINK", "0x400"},
      {"DOCEF_RAW_TYPE", "(1<<11)"}, {"DOCEF_SHIFTED_X", "(1<<12)"},
      {"DOCEF_SHIFTED_Y", "(1<<13)"}, {"DOCEF_SCROLLING_X", "(1<<14)"},
      {"DOCEF_USER_DATA", "(1<<15)"}, {"DOCEF_TAG_CB", "(1<<32)"},
      {"DOCEG_HAS_ARG", "0xFFFF"},
      {"DOCEG_DONT_EDIT", "(DOCEF_DEFINE|DOCEF_HTML_LINK|DOCEF_AUX_STR|"
          "DOCEF_BIN_PTR_LINK|DOCEF_SCROLLING_X|DOCEF_TAG_CB)"},
      {"DOCEF_LEFT_CB", "(1<<16)"}, {"DOCEF_LEFT_IN_STR", "(1<<17)"},
      {"DOCEF_RIGHT_CB", "(1<<18)"}, {"DOCEF_RIGHT_IN_STR", "(1<<19)"},
      {"DOCEF_LEFT_X", "(1<<20)"}, {"DOCEF_CENTER_X", "(1<<21)"},
      {"DOCEF_RIGHT_X", "(1<<22)"}, {"DOCEF_TOP_Y", "(1<<23)"},
      {"DOCEF_CENTER_Y", "(1<<24)"}, {"DOCEF_BOTTOM_Y", "(1<<25)"},
      {"DOCEF_HIGHLIGHT", "(1<<26)"}, {"DOCEF_WORD_WRAP", "(1<<27)"},
      {"DOCEG_HAS_ALLOC", "(DOCEF_TAG|DOCEF_AUX_STR|DOCEF_DEFINE|DOCEF_HTML_LINK|"
          "DOCEF_LEFT_MACRO|DOCEF_RIGHT_MACRO|DOCEF_BIN_PTR_LINK|DOCEF_REMALLOC_DATA)"},
      {"DOCEF_PAGE_REL_Y", "(1<<33)"}, {"DOCEF_MARGIN_REL_X", "(1<<34)"},
      {"DOCEF_WIN_REL", "(1<<35)"},
      {"DOCG_BL_IV_UL", "0xB0000000"}, {"DOCEF_LINK", "(1<<36)"},
      {"DOCEF_ESC", "(1<<37)"}, {"DOCEF_QUIT", "(1<<38)"},
      {"DOCEF_HAS_BORDER", "(1<<40)"}, {"DOCEF_SOLID_BORDER", "(1<<41)"},
      {"DOCEF_BORDER_PLOT", "0x40000000000"}, {"DOCEf_BORDER_PLOT", "42"},
      {"DOCEf_CHECKED_COLLAPSED", "43"}, {"DOCEF_CHECKED_COLLAPSED", "(1<<43)"},
      {"DOCEF_CHECK_COLLAPSABLE", "(1<<44)"}, {"DOCEF_TREE", "(1<<52)"},
      {"DOCEF_REFRESH_DATA", "(1<<45)"}, {"DOCEF_UPDATE_DATA", "(1<<46)"},
      {"DOCEF_DEREF_DATA", "(1<<47)"}, {"DOCEF_HAS_TERMINATOR", "(1<<49)"},
      {"DOCEF_REMALLOC_DATA", "(1<<48)"}, {"DOCEF_LST", "(1<<53)"},
      {"DOCEF_ZERO_BASED", "(1<<50)"}, {"DOCEF_HOLD", "(1<<51)"},
      {"DOCEF_SKIP", "(1<<54)"}, {"DOCEF_POPUP", "(1<<55)"},
      {"DOCEF_FILTER_SKIP", "(1<<57)"},
      {"DOCEt_BLINK", "28"}, {"DOCEt_INVERT", "29"}, {"DOCEt_UNDERLINE", "31"},
      {"DOCET_BLINK", "ATTRF_BLINK"}, {"DOCET_INVERT", "ATTRF_INVERT"},
      {"DOCET_UNDERLINE", "ATTRF_UNDERLINE"},
      {"DOCEf_BLINK", "28"}, {"DOCEf_INVERT", "29"}, {"DOCEf_UNDERLINE", "31"},
      {"DOCEf_TAG", "0"}, {"DOCEf_LEN", "1"}, {"DOCEf_AUX_STR", "2"},
      {"DOCEf_DEFINE", "3"}, {"DOCEf_HTML_LINK", "4"}, {"DOCEf_LEFT_EXP", "5"},
      {"DOCEf_LEFT_MACRO", "6"}, {"DOCEf_RIGHT_EXP", "7"}, {"DOCEf_RIGHT_MACRO", "8"},
      {"DOCEf_HAS_BIN", "9"}, {"DOCEf_BIN_PTR_LINK", "10"}, {"DOCEf_RAW_TYPE", "11"},
      {"DOCEf_SHIFTED_X", "12"}, {"DOCEf_SHIFTED_Y", "13"},
      {"DOCEf_SCROLLING_X", "14"}, {"DOCEf_USER_DATA", "15"},
      {"DOCEf_SKIP_IN_FORM", "56"}, {"DOCEF_SKIP_IN_FORM", "(1<<56)"},
      {"DOCEf_DFT_LEN", "60"}, {"DOCEF_DFT_LEN", "(1<<60)"},
      {"DOCEf_DFT_RAW_TYPE", "61"}, {"DOCEF_DFT_RAW_TYPE", "(1<<61)"},
      {"DOCEf_FLAGS_NUM", "62"},
      {"RT_I0", "2"}, {"RT_U0", "3"},
      {"RT_I8", "4"}, {"RT_U8", "5"}, {"RT_I16", "6"}, {"RT_U16", "7"},
      {"RT_I32", "8"}, {"RT_U32", "9"}, {"RT_I64", "10"}, {"RT_PTR", "10"},
      {"RT_U64", "11"}, {"RT_F32", "12"}, {"RT_UF32", "13"},
      {"RT_F64", "14"}, {"RT_UF64", "15"},
      {"RECALCt_TO_SCRN", "2"},
      {"RECALCG_MASK", "0xFF"}, {"RECALCF_HAS_CURSOR", "0x100"},
      {"RECALCF_ADD_CURSOR", "0x200"}, {"RECALCF_TO_HTML", "0x400"},
      {"DISPLAYf_SHOW", "0"}, {"DISPLAYf_NOT_RAW", "1"}, {"DISPLAYf_SILENT", "2"},
      {"DISPLAYf_NO_BORDER", "3"}, {"DISPLAYf_WIN_ON_TOP", "4"},
      {"DISPLAYf_CHILDREN_NOT_ON_TOP", "5"}, {"BDS_CONST", "0"},
      {"BDS_CUR_DRV", "1"}, {"BDS_ED_FILENAME_DRV", "2"},
      {"TTS_CONST", "0"}, {"TTS_LOCKED_CONST", "1"},
      {"TTS_TASK_NAME", "2"}, {"TTS_ED_FILENAME", "3"},
      {"WIF_SELF_FOCUS", "0x1"},
      {"WIF_SELF_CTRLS", "0x4"},
      {"WIF_SELF_MS_L", "0x8"},
      {"WIF_SELF_MS_R", "0x20"},
      {"WIF_SELF_MS_WHEEL", "0x80"},
      {"CTRLT_GENERIC", "0"},
      {"CTRLT_WIN_HSCROLL", "1"},
      {"CTRLT_WIN_VSCROLL", "2"},
      {"CTRLT_VIEWING_ANGLES", "3"},
      {"VIEWANGLES_SPACING", "22"}, {"VIEWANGLES_RANGE", "48"},
      {"VIEWANGLES_BORDER", "2"}, {"VIEWANGLES_SNAP", "2"},
      {"BTTN_BORDER", "2"}, {"BTF_DONT_FREE", "1"},
      {"CTRLF_SHOW", "1"},
      {"CTRLF_BORDER", "2"},
      {"CTRLF_CAPTURE_LEFT_MS", "4"},
      {"CTRLF_CAPTURE_RIGHT_MS", "8"},
      {"CTRLF_CLICKED", "16"},
      {"WSSf_SET_TO_POS", "0"},
      {"WIF_SELF_BORDER", "0x100"},
      {"WIF_SELF_GRAB_SCROLL", "0x200"},
      {"WIF_SELF_DOC", "0x400"},
      {"WIF_SELF_ODE", "0x800"},
      {"MSF_INACTIVE", "1"}, {"MSF_FIXED", "2"},
      {"SSF_INACTIVE", "1"}, {"SSF_NO_COMPRESSION", "2"}, {"SSF_NO_TENSION", "4"},
      {"ODEF_HAS_MASSES", "1"}, {"ODEF_PAUSED", "2"},
      {"ODEF_STARTED", "4"}, {"ODEF_BUSY", "8"},
      {"ODEf_HAS_MASSES", "0"}, {"ODEf_PAUSED", "1"},
      {"ODEf_STARTED", "2"}, {"ODEf_BUSY", "3"},
      {"WIF_SELF_KEY_DESC", "0x1000"},
      {"WIF_FOCUS_TASK_MENU", "0x20000"},
      {"WIF_FOCUS_TASK_CTRLS", "0x40000"},
      {"WIF_FOCUS_TASK_MS_L", "0x80000"},
      {"WIF_FOCUS_TASK_MS_L_D", "0x100000"},
      {"WIF_FOCUS_TASK_MS_R", "0x200000"},
      {"WIF_FOCUS_TASK_MS_R_D", "0x400000"},
      {"WIF_FOCUS_TASK_MS_WHEEL", "0x800000"},
      {"WIF_FOCUS_TASK_BORDER", "0x1000000"},
      {"WIF_FOCUS_TASK_GRAB_SCROLL", "0x2000000"},
      {"WIG_DBL_CLICK", "(WIF_FOCUS_TASK_MS_L_D|WIF_FOCUS_TASK_MS_R_D)"},
      {"WIG_TASK_DFT", "(WIF_FOCUS_TASK_MENU|WIG_DBL_CLICK|0xFFFF-WIF_SELF_DOC-WIF_SELF_ODE)"},
      {"WIG_NO_FOCUS_TASK_DFT",
       "(WIG_TASK_DFT-WIF_SELF_BORDER-WIF_SELF_MS_L-WIF_SELF_MS_R-WIG_DBL_CLICK)"},
      {"WIG_USER_TASK_DFT", "WIF_SELF_KEY_DESC"},
      {"WIf_SELF_FOCUS", "0"},
      {"WIf_SELF_CTRLS", "2"},
      {"WIf_SELF_MS_L", "3"},
      {"WIf_SELF_MS_R", "5"},
      {"WIf_SELF_MS_WHEEL", "7"},
      {"WIf_SELF_BORDER", "8"},
      {"WIf_SELF_GRAB_SCROLL", "9"},
      {"WIf_SELF_DOC", "10"},
      {"WIf_SELF_ODE", "11"},
      {"WIf_SELF_KEY_DESC", "12"},
      {"WIf_FOCUS_TASK_MENU", "17"},
      {"WIf_FOCUS_TASK_CTRLS", "18"},
      {"WIf_FOCUS_TASK_MS_L", "19"},
      {"WIf_FOCUS_TASK_MS_L_D", "20"},
      {"WIf_FOCUS_TASK_MS_R", "21"},
      {"WIf_FOCUS_TASK_MS_R_D", "22"},
      {"WIf_FOCUS_TASK_MS_WHEEL", "23"},
      {"WIf_FOCUS_TASK_BORDER", "24"},
      {"WIf_FOCUS_TASK_GRAB_SCROLL", "25"},
      {"SC_ESC", "0x01"}, {"SC_BACKSPACE", "0x0E"}, {"SC_TAB", "0x0F"},
      {"SC_CTRL", "0x1D"}, {"SC_SHIFT", "0x2A"}, {"SC_ALT", "0x38"},
      {"SC_PRTSCRN1", "0xAA"}, {"SC_PRTSCRN2", "0xB7"},
      {"SC_CAPS", "0x3A"}, {"SC_NUM", "0x45"}, {"SC_SCROLL", "0x46"},
      {"SC_F1", "0x3B"}, {"SC_F2", "0x3C"}, {"SC_F3", "0x3D"},
      {"SC_F4", "0x3E"}, {"SC_F5", "0x3F"},
      {"FM_NORMAL", "0"}, {"FM_PICK_FILE", "1"}, {"FM_PICK_DIR", "2"},
      {"SC_F6", "0x40"}, {"SC_F7", "0x41"}, {"SC_F8", "0x42"},
      {"SC_F9", "0x43"}, {"SC_F10", "0x44"},
      {"SC_F11", "0x57"}, {"SC_F12", "0x58"},
      {"SC_HOME", "0x47"}, {"SC_CURSOR_UP", "0x48"}, {"SC_PAGE_UP", "0x49"},
      {"SC_CURSOR_LEFT", "0x4B"},
      {"SC_CURSOR_RIGHT", "0x4D"},
      {"SC_END", "0x4F"}, {"SC_CURSOR_DOWN", "0x50"}, {"SC_PAGE_DOWN", "0x51"},
      {"SC_INS", "0x52"},
      {"SC_DELETE", "0x53"},
      {"SC_GUI", "0xDB"},
      {"SCF_NO_SHIFT", "(1<<30)"},
      {"SCF_KEY_DESC", "(1<<31)"},
      {"KDF_HAS_DESCS", "1"},
      {"SCF_MS_L_DOWN", "(1<<16)"},
      {"SCF_MS_R_DOWN", "(1<<17)"},
      {"SCF_E0_PREFIX", "(1<<7)"},
      {"SCF_KEY_UP", "(1<<8)"},
      {"SCF_SHIFT", "(1<<9)"},
      {"SCF_CTRL", "(1<<10)"},
      {"SCF_ALT", "(1<<11)"},
      {"SCF_CAPS", "(1<<12)"},
      {"SCF_NUM", "(1<<13)"},
      {"SCF_SCROLL", "(1<<14)"},
      {"MSG_NULL", "0"},
      {"MSG_CMD", "1"},
      {"MSG_KEY_DOWN", "2"},
      {"MSG_KEY_UP", "3"},
      {"MSG_MS_MOVE", "4"},
      {"MSG_MS_L_DOWN", "5"},
      {"MSG_MS_L_UP", "6"},
      {"MSG_MS_L_D_DOWN", "7"},
      {"MSG_MS_L_D_UP", "8"},
      {"MSG_MS_R_DOWN", "9"},
      {"MSG_MS_R_UP", "10"},
      {"MSG_MS_R_D_DOWN", "11"},
      {"MSG_MS_R_D_UP", "12"},
      {"JOBf_WAKE_MASTER", "0"},
      {"JOBf_FOCUS_MASTER", "1"},
      {"JOBf_EXIT_ON_COMPLETE", "2"},
      {"JOBf_DONT_FILTER", "3"},
      {"JOBf_HIGHEST_PRIORITY", "4"},
      {"JOBf_DONE", "5"},
      {"JOBf_DISPATCHED", "6"},
      {"JOBf_FREE_ON_COMPLETE", "7"},
      {"JOBf_ADD_TO_QUE", "8"},
      {"JOBCf_LOCKED", "0"},
      {"JOBT_TEXT_INPUT", "0"},
      {"JOBT_MSG", "1"},
      {"JOBT_EXE_STR", "2"},
      {"JOBT_CALL", "3"},
      {"MP_PROCESSORS_NUM", "128"},
      {"JOBT_SPAWN_TASK", "4"},
      {"MSG_KEY_DOWN_UP", "-2"},
      {"MSG_MS_L_DOWN_UP", "-5"},
      {"MSG_MS_L_D_DOWN_UP", "-7"},
      {"MSG_MS_R_DOWN_UP", "-9"},
      {"MSG_MS_R_D_DOWN_UP", "-11"},
      {"PUSH_C_REGS","PUSH RAX PUSH RCX PUSH RDX PUSH RBX PUSH R8 PUSH R9"},
      {"POP_C_REGS","POP R9 POP R8 POP RBX POP RDX POP RCX POP RAX"},
  };
  for (const auto &v : defines)
    if (!CmpDefine(table, v.name, v.data))
      return false;
  auto *task = CmpKernelClass(table, "CTask", sizeof(CTask));
  return task && CmpKernelRecords(table, task) && CmpAdamRecords(table, task) &&
         CmpGlblsInit(table) && CmpLexData(table, task) && CmpRuntimeHeaders(table);
}

CHashTable *CmpAsmHashNew()
{
  auto *table = HashTableNew(1024, CurrentTask()->data_heap);
  if (!table)
    return nullptr;
  if (CmpFillHash(table))
    return table;
  HashTableDelCpp(table);
  return nullptr;
}

bool CmpAsmHashLoad(CHashTable *table)
{
  if (FindType("I64i", table))
    return true;
  auto *asm_hash = CmpAsmHashNew();
  if (!asm_hash)
    return false;
  if (!CmpAdamSourceLinks(asm_hash)) {
    HashTableDelCpp(asm_hash);
    return false;
  }
  // Keep typed kernel headers with the task's symbols and internal
  // types and keywords in the compiler table.
  for (int64_t i = 0; i <= asm_hash->mask; ++i) {
    auto **link = &asm_hash->body[i];
    while (auto *entry = *link) {
      if (entry->type & (HTT_FUN | HTT_GLBL_VAR)) {
        *link = entry->next;
        HashAdd(entry, table);
      } else
        link = &entry->next;
    }
  }
  asm_hash->next = table->next;
  table->next = asm_hash;
  return true;
}
