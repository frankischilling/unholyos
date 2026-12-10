#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"
#include "RuntimeHeaders.hpp"

extern "C" {
CCmpGlbls cmp;
}

// Diagnostic names from Terry A. Davis's Compiler/CInit.HC.
static constexpr const char *intermediate_code_names[]{
    "END","NOP1","END_EXP","NOP2","LABEL",
    "CALL_START","CALL_END","CALL_END2","RETURN_VAL","RETURN_VAL2",
    "IMM_I64","IMM_F64","STR_CONST","ABS_ADDR","ADDR_IMPORT",
    "HEAP_GLBL","SIZEOF","TYPE","GET_LABEL","RBP",
    "REG","FS","MOV_FS","GS","MOV_GS",
    "LEA","MOV","TO_I64","TO_F64","TO_BOOL",
    "TOUPPER","HOLYC_TYPECAST","ADDR","COM","NOT",
    "UNARY_MINUS","DEREF","DEREF_PP","DEREF_MM","_PP",
    "_MM","PP_","MM_","SHL","SHR",
    "SHL_CONST","SHR_CONST","POWER","MUL","DIV",
    "MOD","AND","OR","XOR","ADD",
    "SUB","ADD_CONST","SUB_CONST","EQU_EQU","NOT_EQU",
    "LESS","GREATER_EQU","GREATER","LESS_EQU","PUSH_CMP",
    "AND_AND","OR_OR","XOR_XOR","ASSIGN","ASSIGN_PP",
    "ASSIGN_MM","SHL_EQU","SHR_EQU","MUL_EQU","DIV_EQU",
    "MOD_EQU","AND_EQU","OR_EQU","XOR_EQU","ADD_EQU",
    "SUB_EQU","JMP","SUB_CALL","SWITCH","NOBOUND_SWITCH",
    "ADD_RSP","ADD_RSP1","ENTER","PUSH_REGS","POP_REGS",
    "LEAVE","RET","CALL","CALL_INDIRECT","CALL_INDIRECT2",
    "CALL_IMPORT","CALL_EXTERN","ASM","PUSH","POP",
    "CLFLUSH","INVLPG","IN_U8","IN_U16","IN_U32",
    "OUT_U8","OUT_U16","OUT_U32","GET_RFLAGS","CARRY",
    "SET_RFLAGS","GET_RAX","SET_RAX","GET_RBP","SET_RBP",
    "GET_RSP","SET_RSP","RIP","RDTSC","BT",
    "BTS","BTR","BTC","LBTS","LBTR",
    "LBTC","BSF","BSR","QUE_INIT","QUE_INS",
    "QUE_INS_REV","QUE_REM","STRLEN","BR_ZERO","BR_NOT_ZERO",
    "BR_CARRY","BR_NOT_CARRY","BR_EQU_EQU","BR_NOT_EQU","BR_LESS",
    "BR_GREATER_EQU","BR_GREATER","BR_LESS_EQU","BR_2EQU_EQU","BR_2NOT_EQU",
    "BR_2LESS","BR_2GREATER_EQU","BR_2GREATER","BR_2LESS_EQU","BR_AND_ZERO",
    "BR_AND_NOT_ZERO","BR_MM_ZERO","BR_MM_NOT_ZERO","BR_AND_AND_ZERO","BR_AND_AND_NOT_ZERO",
    "BR_OR_OR_ZERO","BR_OR_OR_NOT_ZERO","BR_BT","BR_BTS","BR_BTR",
    "BR_BTC","BR_NOT_BT","BR_NOT_BTS","BR_NOT_BTR","BR_NOT_BTC",
    "SWAP_U8","SWAP_U16","SWAP_U32","SWAP_U64","ABS_I64",
    "SIGN_I64","I64_MIN","U64_MIN","I64_MAX","U64_MAX",
    "MOD_U64","SQRI64","SQRU64","SQR","ABS",
    "SQRT","SIN","COS","TAN","ATAN",
};
static_assert(sizeof(intermediate_code_names)/sizeof(*intermediate_code_names)==IC_ATAN+1);

const char *ICName(CICode code)
{
  if (code<=IC_ATAN)
    return intermediate_code_names[code];
  static constexpr const char *native_names[]{
      "SUB_ENTRY","CALL_TRY","CATCH_ENTRY","DATA_ADDR","GLBL_ADDR","ASM_ADDR",
      "F64_IDENTITY","F64_PROMOTE","F64_SUBR_CONST","F64_MUL_CONST",
      "ABS_ADDR","ASM_ADDR_SLOT",
  };
  if (IC_SUB_ENTRY<=code && code<=IC_ASM_ADDR_SLOT)
    return native_names[code-IC_SUB_ENTRY];
  return "";
}

bool CmpGlblsInit(CHashTable *table)
{
  auto *record = CmpKernelClass(table, "CCmpGlbls", sizeof(CCmpGlbls));
  if (!record)
    return false;
  auto *name = StrNew("compiled_lines", CurrentTask()->data_heap);
  if (!name || !MemberAdd(*record, name, *FindType("I64", table),
                         offsetof(CCmpGlbls, compiled_lines))) {
    Free(name);
    return false;
  }
  return CmpKernelGlobal(table, "cmp", record, &cmp);
}

bool CmpLexData(CHashTable *table, CHashClass *task)
{
  auto *cc=CmpKernelClass(table,"CCmpCtrl",sizeof(CCmpCtrl));
  auto *file=CmpKernelClass(table,"CLexFile",sizeof(CLexFile),false);
  auto *htc=CmpKernelClass(table,"CLexHashTableContext",sizeof(CLexHashTableContext),false);
  if (!cc || !file || !htc)
    return false;
  auto *i64=FindType("I64",table);
  auto *i32=FindType("I32",table);
  auto *u8=FindType("U8",table);
  auto *hash=FindType("CHashTable",table)+1;
  auto *generic=FindType("CHashGeneric",table)+1;
  auto *doc=FindType("CDoc",table)+1;
  auto *entry=FindType("CDocEntry",table)+1;
  auto *heap=CurrentTask()->data_heap;
  const struct
  {
    const char *name;
    CHashClass *record,*type;
    size_t offset,count=0;
  } members[]{
    {"next",file,file+1,offsetof(CLexFile,next)},
    {"buf",file,u8+1,offsetof(CLexFile,buf)},
    {"buf_ptr",file,u8+1,offsetof(CLexFile,buf_ptr)},
    {"line_num",file,i64,offsetof(CLexFile,line_num)},
    {"flags",file,i64,offsetof(CLexFile,flags)},
    {"full_name",file,u8+1,offsetof(CLexFile,full_name)},
    {"line_start",file,u8+1,offsetof(CLexFile,line_start)},
    {"doc",file,doc,offsetof(CLexFile,doc)},
    {"cur_entry",file,entry,offsetof(CLexFile,cur_entry)},
    {"depth",file,i32,offsetof(CLexFile,depth)},
    {"last_U16",file,u8,offsetof(CLexFile,last_U16)},
    {"pad",file,u8,offsetof(CLexFile,pad),sizeof(CLexFile::pad)},
    {"hash_table_lst",htc,hash,offsetof(CLexHashTableContext,hash_table_lst)},
    {"define_hash_table",htc,hash,offsetof(CLexHashTableContext,define_hash_table)},
    {"local_hash_table",htc,hash,offsetof(CLexHashTableContext,local_hash_table)},
    {"glbl_hash_table",htc,hash,offsetof(CLexHashTableContext,glbl_hash_table)},
    {"next",cc,cc+1,offsetof(CCmpCtrl,next)},
    {"last",cc,cc+1,offsetof(CCmpCtrl,last)},
    {"token",cc,i64,offsetof(CCmpCtrl,token)},
    {"flags",cc,i64,offsetof(CCmpCtrl,flags)},
    {"cur_i64",cc,i64,offsetof(CCmpCtrl,cur_i64)},
    {"cur_f64",cc,FindType("F64",table),offsetof(CCmpCtrl,cur_f64)},
    {"cur_str",cc,u8+1,offsetof(CCmpCtrl,cur_str)},
    {"cur_str_len",cc,i64,offsetof(CCmpCtrl,cur_str_len)},
    {"class_dol_offset",cc,i64,offsetof(CCmpCtrl,class_dol_offset)},
    {"dollar_buf",cc,u8+1,offsetof(CCmpCtrl,dollar_buf)},
    {"dollar_cnt",cc,i64,offsetof(CCmpCtrl,dollar_cnt)},
    {"cur_help_idx",cc,u8+1,offsetof(CCmpCtrl,cur_help_idx)},
    {"last_U16",cc,i64,offsetof(CCmpCtrl,last_U16)},
    {"htc",cc,htc,offsetof(CCmpCtrl,htc)},
    {"hash_entry",cc,generic,offsetof(CCmpCtrl,hash_entry)},
    {"cur_buf_ptr",cc,u8+1,offsetof(CCmpCtrl,cur_buf_ptr)},
    {"lex_include_stk",cc,file+1,offsetof(CCmpCtrl,lex_include_stk)},
    {"lex_prs_stk",cc,file+1,offsetof(CCmpCtrl,lex_prs_stk)},
    {"pass",cc,i64,offsetof(CCmpCtrl,pass)},
    {"opts",cc,i64,offsetof(CCmpCtrl,opts)},
    {"pass_trace",cc,i64,offsetof(CCmpCtrl,pass_trace)},
    {"saved_pass_trace",cc,i64,offsetof(CCmpCtrl,saved_pass_trace)},
    {"error_cnt",cc,i64,offsetof(CCmpCtrl,error_cnt)},
    {"warning_cnt",cc,i64,offsetof(CCmpCtrl,warning_cnt)},
    {"aot_depth",cc,i64,offsetof(CCmpCtrl,aot_depth)},
    {"pmt_line",cc,i64,offsetof(CCmpCtrl,pmt_line)},
    {"next_cc",task,cc+1,offsetof(CTask,next_cc)},
    {"last_cc",task,cc+1,offsetof(CTask,last_cc)},
  };
  for (const auto &member : members) {
    auto *name=StrNew(member.name,heap);
    auto *m=name ? MemberAdd(*member.record,name,*member.type,member.offset) : nullptr;
    if (!m) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis=reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim),heap));
      if (!axis)
        return false;
      axis->cnt=member.count;
      axis->total_cnt=1;
      m->dim.next=axis;
      m->dim.total_cnt=member.count;
      m->size=member.count*member.type->size;
    }
  }
  return true;
}

// TempleOS Compiler/CInit.HC, internal_types_table (Terry A. Davis).
CInternalType internal_types_table[INTERNAL_TYPES_NUM] = {
    {RT_I0, 0, "I0i"},   {RT_I0, 0, "I0"},    {RT_U0, 0, "U0i"},
    {RT_U0, 0, "U0"},    {RT_I8, 1, "I8i"},   {RT_I8, 1, "I8"},
    {RT_I8, 1, "Bool"},  {RT_U8, 1, "U8i"},   {RT_U8, 1, "U8"},
    {RT_I16, 2, "I16i"}, {RT_U16, 2, "U16i"}, {RT_I32, 4, "I32i"},
    {RT_U32, 4, "U32i"}, {RT_I64, 8, "I64i"}, {RT_U64, 8, "U64i"},
    {RT_F64, 8, "F64i"}, {RT_F64, 8, "F64"},
};

// TempleOS Compiler/CInit.HC, CmpLoadDefines (Terry A. Davis).
bool CmpLoadDefines()
{
  // Native boot definitions use a null caller frame, recording AD:0x0.
  if (!DefineLstLoadCpp("ST_RAW_TYPES",
                        " \0 \0I0\0U0\0I8\0U8\0I16\0U16\0I32\0U32\0I64\0U64\0"
                        "F32\0UF32\0F64\0UF64\0",
                        nullptr))
    return false;
  if (!DefineLstLoadCpp("ST_NATURAL_TYPES",
                        "I8\0U8\0I16\0U16\0I32\0U32\0I64\0U64\0F64\0String\0",
                        nullptr))
    return false;
  if (!DefineLstLoadCpp("ST_INT_SIZE_TYPES",
                        "I8\0U8\0I16\0U16\0I32\0U32\0I64\0U64\0", nullptr))
    return false;
  if (!DefineLstLoadCpp("ST_TY_TYPES", "NULL\0STK\0IMM\0REG\0DISP\0SIB\0RIP\0",
                        nullptr))
    return false;
  if (!DefineLstLoadCpp(
          "ST_U8_REGS",
          "AL\0CL\0DL\0BL\0AH\0CH\0DH\0BH\0"
          "R8u8\0R9u8\0R10u8\0R11u8\0R12u8\0R13u8\0R14u8\0R15u8\0",
          nullptr))
    return false;
  if (!DefineLstLoadCpp(
          "ST_U8_REX_REGS",
          "AL\0CL\0DL\0BL\0RSPu8\0RBPu8\0RSIu8\0RDIu8\0"
          "R8u8\0R9u8\0R10u8\0R11u8\0R12u8\0R13u8\0R14u8\0R15u8\0",
          nullptr))
    return false;
  if (!DefineLstLoadCpp(
          "ST_U16_REGS",
          "AX\0CX\0DX\0BX\0SP\0BP\0SI\0DI\0"
          "R8u16\0R9u16\0R10u16\0R11u16\0R12u16\0R13u16\0R14u16\0R15u16\0",
          nullptr))
    return false;
  if (!DefineLstLoadCpp(
          "ST_U32_REGS",
          "EAX\0ECX\0EDX\0EBX\0ESP\0EBP\0ESI\0EDI\0"
          "R8u32\0R9u32\0R10u32\0R11u32\0R12u32\0R13u32\0R14u32\0R15u32\0",
          nullptr))
    return false;
  if (!DefineLstLoadCpp("ST_U64_REGS",
                        "RAX\0RCX\0RDX\0RBX\0RSP\0RBP\0RSI\0RDI\0"
                        "R8\0R9\0R10\0R11\0R12\0R13\0R14\0R15\0",
                        nullptr))
    return false;
  if (!DefineLstLoadCpp("ST_MM_REGS",
                        "MM0\0MM1\0MM2\0MM3\0MM4\0MM5\0MM6\0MM7\0", nullptr))
    return false;
  if (!DefineLstLoadCpp("ST_XMM_REGS",
                        "XMM0\0XMM1\0XMM2\0XMM3\0XMM4\0XMM5\0XMM6\0XMM7\0",
                        nullptr))
    return false;
  if (!DefineLstLoadCpp(
          "ST_ARG_TYPES",
          "NONE\0REL8\0REL16\0REL32\0"
          "IMM8\0IMM16\0IMM32\0IMM64\0UIMM8\0UIMM16\0UIMM32\0UIMM64\0"
          "R8\0R16\0R32\0R64\0RM8\0RM16\0RM32\0RM64\0"
          "M8\0M16\0M32\0M64\0M1632\0M16N32\0M16N16\0M32N32\0"
          "MOFFS8\0MOFFS16\0MOFFS32\0MOFFS64\0"
          "AL\0AX\0EAX\0RAX\0CL\0DX\0 \0SREG\0"
          "SS\0DS\0ES\0FS\0GS\0CS\0ST0\0STI\0"
          "MM\0MM32\0MM64\0XMM\0XMM32\0XMM64\0XMM128\0XMM0\0",
          nullptr))
    return false;
  if (!DefineLstLoadCpp("ST_SEG_REGS", "ES\0CS\0SS\0DS\0FS\0GS\0", nullptr))
    return false;
  return DefineLstLoadCpp("ST_FSTK_REGS",
                          "ST0\0ST1\0ST2\0ST3\0ST4\0ST5\0ST6\0ST7\0", nullptr);
}
