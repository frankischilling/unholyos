#pragma once

#include "../Kernel/KernelA.hpp"

enum CLexToken : int64_t
{
  TK_ERROR = -1,
  TK_EOF = 0,
  TK_SUPERSCRIPT,
  TK_SUBSCRIPT,
  TK_NORMALSCRIPT,
  TK_IDENT = 0x100,
  TK_STR,
  TK_I64,
  TK_CHAR_CONST,
  TK_F64,
  TK_PLUS_PLUS,
  TK_MINUS_MINUS,
  TK_DEREFERENCE,
  TK_DBL_COLON,
  TK_SHL,
  TK_SHR,
  TK_EQU_EQU,
  TK_NOT_EQU,
  TK_LESS_EQU,
  TK_GREATER_EQU,
  TK_AND_AND,
  TK_OR_OR,
  TK_XOR_XOR,
  TK_SHL_EQU,
  TK_SHR_EQU,
  TK_MUL_EQU,
  TK_DIV_EQU,
  TK_AND_EQU,
  TK_OR_EQU,
  TK_XOR_EQU,
  TK_ADD_EQU,
  TK_SUB_EQU,
  TK_IF,
  TK_IFDEF,
  TK_IFNDEF,
  TK_IFAOT,
  TK_IFJIT,
  TK_ENDIF,
  TK_ELSE,
  TK_MOD_EQU = 0x122,
  TK_DOT_DOT,
  TK_ELLIPSIS,
  TK_INS_BIN,
  TK_INS_BIN_SIZE,
};

enum CKeyword : int64_t
{
  KW_INCLUDE,
  KW_DEFINE,
  KW_UNION,
  KW_CATCH,
  KW_CLASS,
  KW_TRY,
  KW_IF,
  KW_ELSE,
  KW_FOR,
  KW_WHILE,
  KW_EXTERN,
  KW__EXTERN,
  KW_RETURN,
  KW_SIZEOF,
  KW__INTERN,
  KW_DO,
  KW_ASM,
  KW_GOTO,
  KW_EXE,
  KW_BREAK,
  KW_SWITCH,
  KW_START,
  KW_END,
  KW_CASE,
  KW_DFT,
  KW_PUBLIC,
  KW_OFFSET,
  KW_IMPORT,
  KW__IMPORT,
  KW_IFDEF,
  KW_IFNDEF,
  KW_IFAOT,
  KW_IFJIT,
  KW_ENDIF,
  KW_ASSERT,
  KW_REG,
  KW_NOREG,
  KW_LASTCLASS,
  KW_NO_WARN,
  KW_HELP_INDEX,
  KW_HELP_FILE,
  KW_STATIC,
  KW_LOCK,
  KW_DEFINED,
  KW_INTERRUPT,
  KW_HASERRCODE,
  KW_ARGPOP,
  KW_NOARGPOP,
};

constexpr int64_t CCF_CMD_LINE = 0x001, CCF_PMT = 0x002, CCF_QUESTION_HELP = 0x004,
                  CCF_DONT_FREE_BUF = 0x008,
                  CCF_NO_DEFINES = 0x010,
                  CCF_IN_IF = 0x020, CCF_JUST_LOAD = 0x040,
                  CCF_KEEP_NEW_LINES = 0x080, CCF_KEEP_DOT = 0x100,
                  CCF_KEEP_SIGN_NUM = 0x200, CCF_KEEP_AT_SIGN = 0x400,
                  CCF_NO_CHAR_CONST = 0x800, CCF_PASS_TRACE_PRESENT = 0x1000,
                  CCF_IN_QUOTES = 0x0000080000,
                  CCF_EXE_BLK = 0x0000100000, CCF_HAS_MISC_DATA = 0x0000200000,
                  CCF_ASM_EXPRESSIONS = 0x0000800000,
                  CCF_USE_LAST_U16 = 0x0200000000,
                  CCF_LAST_WAS_DOT = 0x0400000000,
                  CCF_AOT_COMPILE = 0x0800000000,
                  CCF_CLASS_DOL_OFFSET = 0x4000000000;
constexpr int64_t CMPF_ONE_ASM_INS = 2, CMPF_PRS_SEMICOLON = 8;
constexpr int64_t LFSF_DOC = 1, LFSF_DEFINE = 2;
constexpr int64_t COMPILER_ERROR = 0x72656C69706D6F43; // Compiler
constexpr int64_t OPTf_ECHO = 0, OPTf_TRACE = 1;
constexpr int64_t OPTF_ECHO = 1 << OPTf_ECHO, OPTF_TRACE = 1 << OPTf_TRACE,
                  OPTF_WARN_UNUSED_VAR = 1 << 0x10,
                  OPTF_WARN_PAREN = 1 << 0x11,
                  OPTF_WARN_DUP_TYPES = 1 << 0x12,
                  OPTF_WARN_HEADER_MISMATCH = 1 << 0x13;
constexpr int64_t OPTf_EXTERNS_TO_IMPORTS = 0x20, OPTf_NO_REG_VAR = 0x22;
constexpr int64_t OPTf_GLBLS_ON_DATA_HEAP = 0x23, OPTf_NO_BUILTIN_CONST = 0x24;
constexpr int64_t OPTf_USE_IMM64 = 0x25;
extern "C" uint64_t GetOptionCpp(int64_t num);
void TraceCode(const uint8_t *code,size_t bytes);
char *CmdLinePmt();

// The caller owns the root source and filename. The lexer owns nested sources
// and token text. The caller owns the symbol table.
void LexSourceInit(CCmpCtrl &cc, CLexFile &file, const char *src,
                   int64_t flags = 0, const char *filename = nullptr,
                   CHashTable *table = nullptr);
// The control takes ownership of filename.
CCmpCtrl *CmpCtrlNew(const char *buf,int64_t flags,char *filename=nullptr,
                    CHashTable *table=nullptr);
extern "C" void CmpCtrlDelCpp(CCmpCtrl *cc);
void LexSourceDel(CCmpCtrl &cc);
void LexBackupLastChar(CCmpCtrl &cc);
// An attached include owns the document. The caller owns a root document.
bool LexAttachDoc(CCmpCtrl &cc, CDoc &doc, CLexFile *root = nullptr,
                  CDocEntryBase *entry = nullptr, uint32_t col = 0);
int64_t LexGetChar(CCmpCtrl &cc);
const char *LexPutLine(const CLexFile &file, const char *start);
void LexPutPos(const CCmpCtrl &cc);
void LexWarn(CCmpCtrl &cc, const char *message = nullptr);
void ParenWarning(CCmpCtrl &cc);
void LexExceptReport(const CCmpCtrl &cc, const char *message);
void UnusedExternWarning(CCmpCtrl &cc, const CHashClass &cls);
void NarrowRegWarning(const CCmpCtrl &cc,const CMemberLst &member,const CHashFun &fun);
int64_t LexRaw(CCmpCtrl &cc);
int64_t Lex(CCmpState &state);
[[gnu::noinline]] inline int64_t Lex(CCmpCtrl &cc)
{
  CCmpState state{cc};
  return Lex(state);
}
int64_t PrsKeyWord(const CCmpCtrl &cc);
char *LexExtStr(CCmpCtrl &cc, size_t &size, bool lex_next = true);
extern "C" [[noreturn]] void LexExceptCpp(CCmpCtrl &cc, const char *message);
extern "C" int64_t LexExpressionI64Cpp(CCmpCtrl &cc);
extern "C" uint64_t LexExpressionF64Cpp(CCmpCtrl &cc);
extern "C" CD2I32 *LexD2I32Cpp(CCmpCtrl &cc, CD2I32 *point);
extern "C" CD3I32 *LexD3I32Cpp(CCmpCtrl &cc, CD3I32 *point);
bool LexIncludeStr(CCmpCtrl &cc, char *name, char *src, int64_t flags);
enum : uint16_t
{
  IEF_OP_SIZE16 = 0x001,
  IEF_OP_SIZE32 = 0x002,
  IEF_PLUS_OPCODE = 0x004,
  IEF_DONT_SWITCH_MODES = 0x008,
  IEF_DFT = 0x010,
  IEF_NOT_IN_64_BIT = 0x020,
  IEF_48_REX = 0x040,
  IEF_REX_ONLY_R8_R15 = 0x080,
  IEF_REX_XOR_LIKE = 0x100,
  IEF_STI_LIKE = 0x200,
  IEF_ENDING_ZERO = 0x400,
};

enum : uint8_t
{
  SV_R_REG = 8,
  SV_I_REG,
  SV_STI_LIKE,
  SV_NONE,
  OM_NO = 0,
  OM_CB,
  OM_CW,
  OM_CD,
  OM_CP,
  OM_IB,
  OM_IW,
  OM_ID,
  ARGT_NONE = 0,
  ARGT_REL8,
  ARGT_REL16,
  ARGT_REL32,
  ARGT_IMM8,
  ARGT_IMM16,
  ARGT_IMM32,
  ARGT_IMM64,
  ARGT_UIMM8,
  ARGT_UIMM16,
  ARGT_UIMM32,
  ARGT_UIMM64,
  ARGT_R8,
  ARGT_R16,
  ARGT_R32,
  ARGT_R64,
  ARGT_RM8,
  ARGT_RM16,
  ARGT_RM32,
  ARGT_RM64,
  ARGT_M8,
  ARGT_M16,
  ARGT_M32,
  ARGT_M64,
  ARGT_MOFFS8 = 28,
  ARGT_MOFFS64 = 31,
  ARGT_AL = 32,
  ARGT_AX,
  ARGT_EAX,
  ARGT_RAX,
  ARGT_CL,
  ARGT_DX,
  ARGT_SREG = 39,
  ARGT_SS,
  ARGT_DS,
  ARGT_ES,
  ARGT_FS,
  ARGT_GS,
  ARGT_CS,
  ARGT_ST0,
  ARGT_STI,
  OCF_ALIAS = 1,
  AKW_ALIGN = 64,
  AKW_ORG,
  AKW_I8 = 67,
  AKW_I16,
  AKW_I32,
  AKW_I64,
  AKW_U8 = 72,
  AKW_U16,
  AKW_U32,
  AKW_U64,
  AKW_DU8 = 77,
  AKW_DU16,
  AKW_DU32,
  AKW_DU64,
  AKW_DUP,
  AKW_USE16,
  AKW_USE32,
  AKW_USE64,
  AKW_IMPORT,
  AKW_LIST,
  AKW_NOLIST,
  AKW_BINFILE,
};

inline const CInst *AsmInstEntries(const CHashOpcode &op)
{
  return reinterpret_cast<const CInst *>(
      reinterpret_cast<const uint8_t *>(&op) + offsetof(CHashOpcode, ins));
}

bool AsmHashLoad();
bool UAsmHashLoad(const CHashTable &table, CHeapCtrl *heap);
const CHash *AsmHashFind(const char *name, uint32_t mask);
bool CmpAsmHashLoad(CHashTable *table);
CHashTable *CmpAsmHashNew();
CMemberLst *MemberFind(const char *name, CHashClass *cls);
bool MemberLstCmp(const CMemberLst *left, const CMemberLst *right, int64_t count);
extern "C" CMemberLstMeta *MemberMetaFindCpp(const char *name, CMemberLst *member);
extern "C" uint64_t MemberMetaDataCpp(const char *name, CMemberLst *member);
extern "C" CMemberLst *MemberFindCpp(const char *name, CHashClass *cls);
bool PrsMemberMeta(CCmpState &state, CMemberLst &member);
static_assert(offsetof(CMemberLst, next) == 0 &&
              offsetof(CHashClass, last_in_member_lst) == 104);
CMemberLst *MemberAdd(CHashClass &owner, const char *name, CHashClass &cls,
                      int64_t offset, CCmpState *state = nullptr,
                      bool first_local = false);
CHashClass *PrsClass(const CCmpCtrl &cc);
CHashClass *PrsStars(CCmpCtrl &cc, CHashClass *cls);
CHashClass *PrsClassNew();
static_assert(sizeof(CHashFun) == 168 && offsetof(CHashFun, cls) == 0 &&
              offsetof(CHashFun, return_class) == 128 &&
              offsetof(CHashFun, arg_cnt) == 136 &&
              offsetof(CHashFun, pad) == 140 &&
              offsetof(CHashFun, used_reg_mask) == 144 &&
              offsetof(CHashFun, clobbered_reg_mask) == 148 &&
              offsetof(CHashFun, exe_addr) == 152 &&
              offsetof(CHashFun, ext_lst) == 160);
CHashFun *PrsFunNew();
static_assert(offsetof(CHashGlblVar,size)==offsetof(CHashClass,size) &&
              offsetof(CHashGlblVar,flags)==72 && offsetof(CHashGlblVar,var_class)==80 &&
              offsetof(CHashGlblVar,fun_ptr)==88 && offsetof(CHashGlblVar,dim)==96 &&
              offsetof(CHashGlblVar,data_addr_rip)==offsetof(CHashGlblVar,heap_glbl));
constexpr int8_t REG_REGS_NUM = 16;
constexpr int8_t REG_UNDEF = INT8_MIN, REG_NONE = 32, REG_ALLOC = 33;
bool PrsReg(CCmpState &state, int8_t &reg);
void LexSavePosition(CCmpCtrl &cc,CLexFile &saved);
void LexRestorePosition(CCmpCtrl &cc,const CLexFile &saved);

struct CPrsDeclarator
{
  CPrsDeclarator() = default;
  CPrsDeclarator(const CPrsDeclarator &) = delete;
  CPrsDeclarator &operator=(const CPrsDeclarator &) = delete;
  ~CPrsDeclarator();

  char *TakeName();
  CHashFun *TakeFun();
  void Bind(CMemberLst &member);

  CHashClass *cls = nullptr;
  const char *name = nullptr;
  CHashFun *fun_ptr = nullptr;
  int8_t reg = REG_UNDEF;
  bool named_export = false;
  CLexFile *local_start=nullptr;
};

inline CHashFun *FunPtrBase(CHashFun *fun)
{
  return fun ? fun - fun->cls.ptr_stars_cnt : nullptr;
}

CHashFun *PrsFunPtrNew(CHashClass &result, unsigned stars, uint16_t flags);
CHashClass *PrsClassDef(CCmpState &state, bool overlay, bool forward,
                        uint32_t visibility, CHashClass *fwd = nullptr);
enum class CPrsDeclScope { Member, Local, Global, Cast };
bool PrsType(CCmpState &state, CHashClass *&base, CPrsDeclarator &decl,
             uint16_t flags = 0, CPrsDeclScope scope = CPrsDeclScope::Member,
             unsigned depth = 0,
             uint32_t visibility = 0, bool forward = false);
bool PrsFunArgs(CCmpState &state, CHashFun &fun, unsigned depth = 0);
bool PrsDotDotDot(CHashTable *table,CHashFun &fun,int8_t reg=REG_UNDEF,
                  CCmpState *state=nullptr);
bool PrsSizeOf(CCmpState &state, bool offset, uint64_t &result);
bool PrsOffsetOf(CCmpState &state, uint64_t &result);
bool PrsMemberPath(CCmpState &state, CHashClass *&cls, uint64_t &offset,
                   uint64_t &count);
bool PrsArrayDims(CCmpState &state, CArrayDim &dim, size_t item_size);
uint8_t *PrsVarAlloc(CCmpState &state, CHashClass &cls, const CArrayDim &dim,
                     CHeapCtrl *heap, uint64_t align = 1);
struct CAOTBinBlk;
bool PrsVarInit(CCmpState &state, CHashClass &cls, const CArrayDim &dim,
                uint8_t *data, const CAOTBinBlk *slot = nullptr);
constexpr unsigned PTR_STARS_NUM = 4;

enum CRawType : uint8_t
{
  RT_I0 = 2,
  RT_U0 = 3,
  RT_I8 = 4,
  RT_U8,
  RT_I16,
  RT_U16,
  RT_I32,
  RT_U32,
  RT_I64 = 10,
  RT_U64 = 11,
  RT_F64 = 14,
  RT_AGGREGATE = 255, // Intermediate code only.
};

constexpr unsigned INTERNAL_TYPES_NUM = 17;

struct CInternalType
{
  uint8_t type, size, name[8];
};

static_assert(sizeof(CInternalType) == 10 &&
              offsetof(CInternalType, type) == 0 &&
              offsetof(CInternalType, size) == 1 &&
              offsetof(CInternalType, name) == 2);
extern CInternalType internal_types_table[INTERNAL_TYPES_NUM];

inline CRawType ClassRawType(const CHashClass &cls)
{
  auto *type = &cls;
  while (type->fwd_class)
    type = type->fwd_class;
  if (type->ptr_stars_cnt || (type->flags & CF_INTERNAL_TYPE))
    return static_cast<CRawType>(type->raw_type);
  return RT_AGGREGATE;
}

inline CRawType ClassValueType(const CHashClass &cls)
{
  const auto type=ClassRawType(cls);
  return type==RT_AGGREGATE ? static_cast<CRawType>(cls.raw_type) : type;
}

inline bool ClassComplete(const CHashClass &cls)
{
  return cls.size >= 0 && !(cls.flags & CF_EXTERN);
}

constexpr bool IsVoid(CRawType type)
{
  return type == RT_I0 || type == RT_U0;
}

constexpr bool IsInt(CRawType type)
{
  return RT_I8 <= type && type <= RT_U64;
}

constexpr bool IsUnsigned(CRawType type)
{
  return IsInt(type) && (type & 1);
}

constexpr size_t TypeSize(CRawType type)
{
  return IsInt(type)      ? size_t{1} << ((type - RT_I8) / 2)
         : type == RT_F64 ? sizeof(uint64_t)
                          : 0;
}

enum CICode : uint8_t
{
  IC_END_EXP = 0x02,
  IC_LABEL = 0x04,
  IC_RETURN_VAL = 0x08,
  IC_IMM_I64 = 0x0A,
  IC_IMM_F64,
  IC_STR_CONST,
  IC_GET_LABEL = 0x12,
  IC_RBP = 0x13,
  IC_FS = 0x15,
  IC_MOV_FS = 0x16,
  IC_GS = 0x17,
  IC_MOV_GS = 0x18,
  IC_TO_I64 = 0x1B,
  IC_TO_F64 = 0x1C,
  IC_TO_BOOL = 0x1D,
  IC_TOUPPER = 0x1E,
  IC_HOLYC_TYPECAST = 0x1F,
  IC_ADDR = 0x20,
  IC_DEREF = 0x24,
  IC__PP = 0x27,
  IC__MM,
  IC_PP_,
  IC_MM_,
  IC_COM = 0x21,
  IC_NOT,
  IC_UNARY_MINUS,
  IC_SHL = 0x2B,
  IC_SHR,
  IC_SHL_CONST,
  IC_SHR_CONST,
  IC_POWER = 0x2F,
  IC_MUL,
  IC_DIV,
  IC_MOD,
  IC_AND,
  IC_OR,
  IC_XOR,
  IC_ADD,
  IC_SUB,
  IC_ADD_CONST,
  IC_SUB_CONST,
  IC_EQU_EQU = 0x3A,
  IC_NOT_EQU,
  IC_LESS,
  IC_GREATER_EQU,
  IC_GREATER,
  IC_LESS_EQU,
  IC_AND_AND = 0x41,
  IC_OR_OR,
  IC_XOR_XOR,
  IC_ASSIGN = 0x44,
  IC_SHL_EQU = 0x47,
  IC_SHR_EQU,
  IC_MUL_EQU,
  IC_DIV_EQU,
  IC_MOD_EQU,
  IC_AND_EQU,
  IC_OR_EQU,
  IC_XOR_EQU,
  IC_ADD_EQU,
  IC_SUB_EQU,
  IC_JMP = 0x51,
  IC_SUB_CALL,
  IC_SWITCH,
  IC_NOBOUND_SWITCH,
  IC_RET = 0x5B,
  IC_CALL = 0x5C,
  IC_CALL_INDIRECT,
  IC_ASM = 0x61,
  IC_PUSH = 0x62,
  IC_POP,
  IC_CLFLUSH,
  IC_INVLPG,
  IC_IN_U8 = 0x66,
  IC_IN_U16,
  IC_IN_U32,
  IC_OUT_U8,
  IC_OUT_U16,
  IC_OUT_U32,
  IC_GET_RFLAGS = 0x6C,
  IC_CARRY,
  IC_SET_RFLAGS,
  IC_GET_RAX,
  IC_SET_RAX,
  IC_GET_RBP,
  IC_SET_RBP,
  IC_GET_RSP,
  IC_SET_RSP,
  IC_RIP = 0x75,
  IC_RDTSC = 0x76,
  IC_BT = 0x77,
  IC_BTS,
  IC_BTR,
  IC_BTC,
  IC_LBTS,
  IC_LBTR,
  IC_LBTC,
  IC_BSF = 0x7E,
  IC_BSR = 0x7F,
  IC_QUE_INIT = 0x80,
  IC_QUE_INS,
  IC_QUE_INS_REV,
  IC_QUE_REM,
  IC_STRLEN,
  IC_BR_ZERO = 0x85,
  IC_BR_NOT_ZERO,
  IC_SWAP_U8 = 0xA5,
  IC_SWAP_U16,
  IC_SWAP_U32,
  IC_SWAP_I64,
  IC_ABS_I64 = 0xA9,
  IC_SIGN_I64 = 0xAA,
  IC_MIN_I64 = 0xAB,
  IC_MIN_U64 = 0xAC,
  IC_MAX_I64 = 0xAD,
  IC_MAX_U64 = 0xAE,
  IC_MOD_U64 = 0xAF,
  IC_SQR_I64 = 0xB0,
  IC_SQR_U64,
  IC_SQR,
  IC_ABS,
  IC_SQRT = 0xB4,
  IC_SIN,
  IC_COS,
  IC_TAN,
  IC_ATAN,
  IC_SUB_ENTRY = 0xF0,
  IC_CALL_TRY,
  IC_CATCH_ENTRY,
  IC_DATA_ADDR,
  IC_GLBL_ADDR,
  IC_ASM_ADDR,
  // Native lowering of the reference's rewritten floating operand trees.
  IC_F64_IDENTITY,
  IC_F64_PROMOTE,
  IC_F64_SUBR_CONST,
  IC_F64_MUL_CONST,
  IC_ABS_ADDR,
  IC_ASM_ADDR_SLOT,
};

constexpr bool ICIsComparison(CICode code)
{
  return IC_EQU_EQU <= code && code <= IC_LESS_EQU;
}

constexpr bool ICIsAsmAddr(CICode code)
{
  return code==IC_ABS_ADDR || code==IC_ASM_ADDR_SLOT;
}

constexpr bool ICIsCompoundAssign(CICode code)
{
  return IC_SHL_EQU <= code && code <= IC_SUB_EQU;
}

constexpr bool ICIsBitwiseAssign(CICode code)
{
  return code==IC_SHL_EQU || code==IC_SHR_EQU ||
         (IC_AND_EQU<=code && code<=IC_XOR_EQU);
}

constexpr CICode ICCompoundOp(CICode code)
{
  constexpr CICode ops[]{IC_SHL,IC_SHR,IC_MUL,IC_DIV,IC_MOD,
                         IC_AND,IC_OR,IC_XOR,IC_ADD,IC_SUB};
  return ops[code-IC_SHL_EQU];
}

constexpr uint32_t NO_IC = UINT32_MAX;

struct COptAddress
{
  uint32_t base=NO_IC,index=NO_IC;
  int32_t disp=0;
  uint8_t shift=0;
  bool valid=false;
};

enum class COptRhsKind : uint8_t { Stack, Imm32, Reg, Memory };
struct COptRhs
{
  COptRhsKind kind=COptRhsKind::Stack;
  int32_t disp=0;
  uint8_t reg=0,index=16,shift=0;
  bool from_left=false; // The right expression supplies RAX.
};
static_assert(sizeof(COptRhs)==12);

struct CDirectAddress
{
  uint8_t base,index,shift;
  int32_t disp;
};

struct CCodeBytes
{
  uint8_t bytes[16]{};
  uint8_t count=0;
};

enum class CMemOp : uint8_t {
  Lea, Load, Store, Push, Pop, FltLoad, FltArith, FltStore, CmpImm8, CmpImmFull,
  IncDec, Update, StoreImm, CmpRegMem, CmpMemReg, TestBit, TestReg,
  UpdateImm8, UpdateImmFull, UpdateBit
};
constexpr uint8_t CMEM_RIP=16;

struct CCmpGlbls
{
  // The native optimizer uses the CIntermediateCode below. Keep the
  // original space for the compiler tables so compiled_lines retains its ABI.
  uint8_t tables[528];
  int64_t compiled_lines;
};

static_assert(sizeof(CCmpGlbls) == 536 &&
              offsetof(CCmpGlbls, compiled_lines) == 528);
extern "C" CCmpGlbls cmp;
bool CmpGlblsInit(CHashTable *table);
int64_t HashEntrySize2(const CHash &entry);
int64_t MemberLstSize(const CHashClass &cls);

struct CIntermediateCode
{
  uint64_t data; // Logical ops keep the left IC_NOP1 line, then a right line override.
  uint32_t left, right;
  CICode code;
  CRawType type;
  bool chain, grouped, runtime;
  uint32_t next = NO_IC;
  CHashClass *cls = nullptr;
  const CArrayDim *dim = nullptr;
  const CHashFun *fun_ptr = nullptr;
  uint32_t call_target = NO_IC;
  bool cmp_link = false;
  bool cmp_f64_zero = false;
  bool cmp_unsigned = false;
  uint8_t local_reg = 0; // Promoted IC_DEREF operand; zero uses memory.
  COptAddress address{};
  COptRhs rhs{};
  bool stack_reg=false; // The left result can remain in R9 during RHS evaluation.
  bool short_branch=false;
  bool elide_branch=false;
  bool trace=false;
  uint32_t branch_end=0;
  uint32_t line_num = 0;
  uint32_t ptr_from_right = NO_IC; // Original right-side pointer used for sizing.
  bool locked = false;
  bool to_i64_call = false;
  bool asm_distance = false;
  bool subarray:1 = false;
  bool asm_reg_safe:1 = false;
};

struct CICTraceSpan
{
  const CIntermediateCode *node;
  size_t start,bytes;
};

constexpr uint16_t OPT_LOCAL_REGS=0xFCC0; // REGG_LOCAL_* in KernelA.HH.

constexpr uint8_t ICLocalReg(const CIntermediateCode &node)
{
  const auto reg=node.local_reg;
  return node.code==IC_DEREF && IsInt(node.type) && reg<16 &&
         (OPT_LOCAL_REGS&(1U<<reg))?reg:0;
}

inline uint32_t ICF64Value(const CIntermediateCode *code,uint32_t index)
{
  while (code[index].code==IC_F64_IDENTITY)
    index=code[index].left;
  return index;
}

constexpr bool ICExplicitProcessorState(const CIntermediateCode &node)
{
  switch (node.code) {
  case IC_PUSH:
    return node.runtime;
  case IC_POP: case IC_GET_RFLAGS: case IC_CARRY: case IC_SET_RFLAGS:
  case IC_GET_RAX: case IC_SET_RAX: case IC_SET_RBP: case IC_SET_RSP:
    return true;
  default:
    return false;
  }
}

struct COptMemberVar
{
  int64_t score,offset_start,offset_end,lea_balance;
  CMemberLst *m;
};
static_assert(sizeof(COptMemberVar)==40 && __builtin_offsetof(COptMemberVar,m)==32);
int64_t OptMVCompare(const void *a,const void *b);

struct COptReg
{
  CMemberLst *m;
  int64_t offset;
  uint8_t reg;
  bool automatic;
};

struct COptRegPlan
{
  COptReg regs[8];
  unsigned count = 0;
};

class CAsm;

struct CCodeLabel
{
  CCodeLabel *next;
  char *name;
  uint32_t ic;
  bool defined;
};

struct CSwitchTable
{
  int64_t lo;
  uint32_t range, dft, begin;
  uint32_t flags=0, addr=0;

  const uint32_t *Targets() const
  {
    return reinterpret_cast<const uint32_t *>(this+1);
  }

  unsigned Width() const
  {
    if (flags&(CMF_I8_JMP_TABLE|CMF_U8_JMP_TABLE))
      return 1;
    return flags&(CMF_I16_JMP_TABLE|CMF_U16_JMP_TABLE) ? 2 : 4;
  }
};

struct CCodeArrayDim
{
  CCodeArrayDim *next;
  CArrayDim dim;
};

struct CCodeCtrl
{
  CCodeCtrl() = default;
  CCodeCtrl(const CCodeCtrl &) = delete;
  CCodeCtrl &operator=(const CCodeCtrl &) = delete;
  ~CCodeCtrl();

  uint32_t Add(const CIntermediateCode &entry);
  void Append(uint32_t index);
  void Append(CICode op, uint32_t left = NO_IC, uint32_t right = NO_IC);
  uint32_t LabelNew(uint32_t use_cnt=0);
  CCodeLabel *GoToLabelFind(const char *name, bool create = false);
  bool GoToLabelsDefined() const;
  void WarnUnusedLabels() const;
  CArrayDim *ArrayDimNew();
  CHashFun *TakeCastFun(CPrsDeclarator &decl);
  uint32_t LValue(uint32_t address, CHashClass &cls,
                  const CArrayDim *dim = nullptr,
                  const CHashFun *fun_ptr = nullptr);
  uint32_t LocalLValue(const CMemberLst &member);
  uint32_t Count() const
  {
    return used;
  }

  CIntermediateCode *code = nullptr;
  CAsm *asm_first = nullptr;
  CCmpCtrl *cmp = nullptr;
  uint32_t min_line = 0, max_line = 0, enter_line = 0, lock_cnt = 0;
  uint32_t first = NO_IC, last = NO_IC;
  bool failed = false, has_misc_data = false, trace_present = false;

private:
  CCodeLabel *labels = nullptr;
  CCodeArrayDim *array_dims = nullptr;
  CHash *cast_funs = nullptr;
  uint32_t used = 0, capacity = 0;
};

struct CAOTBinBlk
{
  CAOTBinBlk *next;
  const void *symbol;
  const char *name;
  size_t rip, size;
  bool main;
  CAOTBinBlk *export_next = nullptr;
};

struct CAOTImportExport;
struct CAsmAOTRef;
struct CAsmDeferredExpr;

struct CAOT
{
  CHashTable *glbl_hash_table = nullptr;
  CAOTBinBlk *first = nullptr, *last = nullptr;
  CAOTImportExport *first_ie = nullptr, *last_ie = nullptr;
  CAOTHeapGlbl *heap_glbls = nullptr;
  CAsmAOTRef *asm_unresolved = nullptr;
  const char *asm_last_label = nullptr;
  CAsmDeferredExpr *asm_expressions = nullptr;
  size_t size = 0, warning_cnt = 0;
  uint8_t max_align_bits = 0;
  bool has_module_imports = false;
  uint64_t org = INVALID_PTR;
  unsigned lst_col = 0;
};

struct CAsmListing
{
  const CLexFile *lst_last_lfn = nullptr;
  const void *lst_last_source = nullptr;
  size_t lst_last_line = SIZE_MAX, lst_last_rip = 0;
  unsigned lst_col = 0;
  bool lst = false;
};

struct CAsmSymbol
{
  CAsmSymbol *next;
  CAsm *block;
  char *name;
  CHashExport *entry;
  CCodeLabel *label;
  const CHashGlblVar *var;
  size_t offset;
  unsigned scope;
  bool exported, imported;
  CAsmSymbol *import_next, *import_bucket_next;
  CHashSrcSym *import_decl;
  CAOTImportExport *import_sites;
};

struct CAsmNum
{
  uint64_t addend = 0;
  CAsmSymbol *plus = nullptr, *minus = nullptr;
  bool c_address = false;
  CRawType type = RT_I64;
  uint32_t value = NO_IC;
  CAsmDeferredExpr *deferred = nullptr;
  bool label_absolute = false;
};

struct CAsmLabelPart
{
  CAsmSymbol *symbol=nullptr;
  char *name=nullptr;
  uint64_t value=0;
  int bases=0;
};

struct CAsmLabelDistance
{
  CAsmLabelDistance *next;
  CAsmLabelPart plus,minus;
};

struct CAsmUnresolvedRef
{
  CAsmUnresolvedRef *next;
  CAsmNum num;
  size_t offset, line_num;
  unsigned width;
  bool relative, short_form;
  const char *scope_label;
};

constexpr bool AsmShortDisp(int64_t displacement)
{
  return -124 <= displacement && displacement <= 123;
}

size_t AsmOrigin(const CAsm &as);
const CHashExport *AsmExternal(const CCmpCtrl &cc, const CAOT *aot,
                               const char *name);
bool AsmGlobalAddress(const CHashGlblVar &var, const CAOT *aot, uint64_t &address);
bool AsmResolve(CCmpState &state, CAOT *aot, CCodeCtrl *coc, size_t origin,
                const CAsmUnresolvedRef &fix, uint8_t *dest, uintptr_t base);
void AsmLabelDistancesDel(CAsmLabelDistance *distances);
CAsmDeferredExpr *AsmDeferExpression(CAsmDeferredExpr *&expressions,uint8_t *machine,
                                      CAsmLabelDistance *&distances);
void AsmDeferredExpressionsDel(CAsmDeferredExpr *expressions);
bool AOTAsmImportAdd(CAsmSymbol &symbol, size_t rip, uint8_t type);
bool AOTAsmImports(CAOT &aot, const CHashTable &table, CAsmSymbol *imports,
                   bool in_fun);
bool AsmUnresolvedAdd(CCmpCtrl &cc, CHeapCtrl *hc, CAsmUnresolvedRef *&fixups,
                      const CAsmNum &n, size_t offset, unsigned width,
                      bool relative, unsigned tail, bool short_form,
                      const char *scope_label);
bool AOTAsmBind(CAOT &aot, CAOTBinBlk &block);
bool AOTGlblsResolve(CCmpState &state, CAOT &aot);
void AOTAsmRefsDel(CAOT &aot);

void AsmLineLst(CCmpCtrl &cc, CAsmListing &listing, size_t rip);
void AsmListCode(CAsmListing &listing, uint64_t value, unsigned width);
bool MapFileWrite(const CHashTable &table, const char *name, uint8_t drv_let);
void AOTFill(CAOTBinBlk &block, const uint8_t *body);
CAOTBinBlk *AOTStore(CAOT &aot, const void *symbol, const char *name,
                     const uint8_t *body, size_t size, bool main = false,
                     size_t align = 8);
const CAOTBinBlk *AOTBinBlkFind(const CAOT &aot, const void *symbol);
bool AOTLabel(CAOT &aot, const void *symbol, const char *name, size_t rip);
bool AOTRelAdd(CAOT &aot, size_t rip, const void *symbol, const char *name,
                uint8_t type = IET_IMM_I64, int32_t addend = 0);
void AOTAsmAbsOrder(CAOT &aot,CAOTImportExport *previous);
bool AOTImportAdd(CAOT &aot, CHashSrcSym &sym, size_t rip, uint8_t type);
CHashExport *AOTSystemSymbol(CAOT &aot, const char *name);
bool AOTHeapGlblRefAdd(CAOTHeapGlbl &glbl, int64_t rip);
bool IsAsmStatement(const CCmpCtrl &cc);
bool AsmExpressionValue(const CCmpState &state, uint64_t &value);
bool PrsAsmBlk(CCmpState &state, CAOT *aot, CCodeCtrl *coc = nullptr,
               bool bare = false);
size_t AsmLayout(CAsm &as, size_t offset);
const uint8_t *AsmBytes(const CAsm &as);
void AsmLabelsLayout(CAsm &as);
void AsmLabelUses(CAsm &as);
bool AsmEmit(CAsm &as, uint8_t *buf, size_t offset);
bool AsmPublish(CAsm &as, const uint8_t *buf);
void AsmDel(CAsm *as);
void AOTRelResolve(CAOT &aot, const void *before, const void *after);

// The returned code belongs to the current task's executable heap.
// Parsing starts at cc.token and leaves the first token after the expression.
uint8_t *LexExpression2Bin(CCmpCtrl &cc, CRawType &type);
CRawType PrsStmtResultType(const CIntermediateCode &node);
uint8_t *LexStatementExpression2Bin(CCmpState &state, CRawType &type,
                                    CAOT *aot = nullptr, size_t *size = nullptr);
uint8_t *LexTypedExpression2Bin(CCmpState &state, CRawType type,
                                bool strings = false);
enum CPrecedence : uint8_t
{
  PREC_TERM = 0x04,
  PREC_UNARY_PRE = 0x0C,
  PREC_EXP = 0x10,
  PREC_MUL = 0x14,
  PREC_AND = 0x18,
  PREC_XOR = 0x1C,
  PREC_OR = 0x20,
  PREC_ADD = 0x24,
  PREC_CMP = 0x28,
  PREC_CMP2 = 0x2C,
  PREC_AND_AND = 0x30,
  PREC_XOR_XOR = 0x34,
  PREC_OR_OR = 0x38,
  PREC_ASSIGN = 0x3C,
  PREC_MAX = 0x40,
};

struct CBinaryOp
{
  CICode code;
  uint8_t precedence;
  bool right_assoc;
};

CBinaryOp PrsBinaryOp(int64_t token);
uint32_t PrsBinaryValue(CCodeCtrl &coc, CHashTable *table, uint32_t left,
                        uint32_t right, CICode op);
uint32_t PrsCastValue(CCmpState &state, CCodeCtrl &coc, uint32_t value,
                      unsigned depth);
uint32_t PrsExpression(CCmpState &state, CCodeCtrl &coc);
uint32_t PrsLocalAssignment(CCmpState &state,CCodeCtrl &coc,const CMemberLst &member);
uint32_t PrsVarExpression(CCmpState &state, CCodeCtrl &coc);
uint32_t PrsPrint(CCmpState &state, CCodeCtrl &coc);
const char *ICName(CICode code);
void COCTracePass(const CCodeCtrl &coc,unsigned pass);
void COCTraceCode(unsigned pass,const CICTraceSpan *spans,size_t count,
                  const uint8_t *image=nullptr);
void OptPass01(CIntermediateCode *code,uint32_t count);
CICode OptSegmentLoad(const CIntermediateCode *code,const CIntermediateCode &load);
void OptLabelLinks(CIntermediateCode *code,uint32_t first);
void OptPass02(CIntermediateCode *code,uint32_t count);

inline void OptPass012(CIntermediateCode *code,uint32_t count)
{
  OptPass01(code,count);
  OptPass02(code,count);
}
bool OptIntBinary(CICode op, uint64_t a, uint64_t b, bool uns, uint64_t &res);
bool OptAsmRegSafe(const uint8_t *bytes,size_t size);
bool OptArgFrame(const CHashFun &fun);
void OptPass3(CIntermediateCode *code, uint32_t count, CHashFun &fun,
              COptRegPlan &plan, bool no_reg_var);
bool OptAddress(const CIntermediateCode *code,uint32_t root,COptAddress &addr,
                int64_t *frame_base=nullptr);
void OptLabelUses(CIntermediateCode *code,uint32_t count);
void OptDeadCode(CIntermediateCode *code,uint32_t first,uint32_t &last);
void OptPass4(CCodeCtrl &coc);
void OptPass4(CIntermediateCode *code,uint32_t count);
void OptPass5(CIntermediateCode *code,uint32_t count);
void OptPass6(CIntermediateCode *code,uint32_t count,CHashFun *fun,
              bool no_reg_var = false);
bool OptContextTransfer(const CIntermediateCode &node);
bool OptSubSwitch(const CIntermediateCode *code,uint32_t count,
                  const CIntermediateCode &node,unsigned &depth);
bool OptPass789A(CIntermediateCode *code,uint32_t count);
bool COCMiscLayout(CIntermediateCode *code,uint32_t count,size_t &end,bool reserve_wide);
bool COCMiscEmit(const CIntermediateCode *code,uint32_t count,uint8_t *buf,CAOT *aot);
extern "C" CHashClass *OptClassFwd(CHashClass *type);
bool DirectAddress(const CIntermediateCode *code,const CIntermediateCode &node,
                    CDirectAddress &direct);
const void *RipSymbol(const CIntermediateCode *code,uint32_t index,bool aot);
CCodeBytes ICBitMemory(CICode op,uint8_t base,uint8_t index,bool immediate,int64_t bit);
CCodeBytes ICBitMemory(CICode op,const CDirectAddress &addr,uint8_t index,
                       bool immediate,int64_t bit,bool branch);
CCodeBytes ICBitTestReg(CRawType type,uint8_t reg,unsigned bit);
constexpr CRawType ICBitTestType(CRawType type,unsigned bit)
{
  // ICBrBitOps only requests REX.W for a full-width operand at bit 32 or above.
  return bit<8?RT_U8:bit<32 || TypeSize(type)<8?RT_U32:RT_U64;
}

CCodeBytes ICModr1(CMemOp op,CRawType type,uint8_t base,
                    uint8_t index=16,uint8_t shift=0,int32_t disp=0,
                    uint8_t group=0,uint8_t update_reg=0);
CCodeBytes ICBinaryRhs(CICode op,const COptRhs &rhs,uint8_t left_reg=0);
CCodeBytes ICUpdateReg(CICode op,uint8_t dst,uint8_t src);
CCodeBytes ICTestReg(CRawType type,uint8_t r1,uint8_t r2);
constexpr bool ICSingleBit(uint64_t mask)
{
  return mask && !(mask&(mask-1));
}

bool OptAndBranchImm(const CIntermediateCode *code,const CIntermediateCode &node,
                    uint32_t &operand,uint64_t &mask);
bool OptStableStoreValue(const CIntermediateCode *code,uint32_t index,unsigned &budget);
uint32_t ICLine(const CCmpCtrl *cc);
bool OptBranch(CCodeCtrl &coc, uint32_t value, CICode branch, uint32_t target,
               unsigned depth = 0,uint32_t line = 0);
bool LexExpression(CCmpState &state, uint64_t &result);
bool LexAsmCall(CCmpState &state, const CHashFun &fun, CRawType &type, uint64_t &result);
uint8_t *COCCompile(CCodeCtrl &coc, uint32_t root, CRawType type,
                    CHashFun *fun = nullptr, CAOT *aot = nullptr,
                    size_t *size = nullptr);
bool LexStmt2Bin(CCmpState &state,uint8_t *&machine,CRawType &type);
bool PrsStreamBlk(CCmpState &state);
bool CmpCall(CCmpState &state, const uint8_t *machine, uint64_t &result);
bool ExeCmdLine(CCmpState &state,uint64_t &result);
extern "C" bool ExeCmdLineRun(CCmpCtrl &cc,uint64_t &result,int64_t *exception,
                              bool lex_first);
struct CExeResult
{
  uint64_t value;
  int64_t exception;
  bool okay, parse_error;
};

CExeResult ExePutS(const char *src, const char *filename, int64_t flags,
                   const CLexHashTableContext *htc = nullptr);
CExeResult ExePutSRetained(const char *src, const char *filename, int64_t flags,
                           const CLexHashTableContext *htc, CExeCode **retained_code,
                           const CExeGlblAlias *glbl_alias = nullptr);
bool AdamAOTHeaders(CHashTable *table);
CExeResult ExeFile(const char *name, int64_t flags = 0,
                   const CExeGlblAlias *glbl_alias = nullptr);
CExeResult ExeDoc(CDoc &doc, int64_t flags = 0);
uint64_t DocResult(CExeResult result);
CExeResult DocTreeExe(CDoc *doc, const char *path);
int64_t ExeAnswer(const CExeResult &result);
extern "C" int64_t ExeFileCpp(const char *name, int64_t flags);

bool CmpLoadDefines();
extern "C" int64_t CInitStatus;
extern "C" void CInitCpp();
