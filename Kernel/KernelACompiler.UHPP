#pragma once

#include <stddef.h>
#include <stdint.h>

struct CAOT;
class CAsm;
struct CDoc;
struct CDocEntryBase;
struct CHash;
struct CHashFun;
struct CHashTable;
struct CMemberLst;

struct CLexFile
{
  CLexFile *next;
  const char *buf, *buf_ptr;
  int64_t line_num, flags;
  const char *full_name, *line_start;
  CDoc *doc;
  CDocEntryBase *cur_entry;
  int32_t depth;
  uint8_t last_U16, pad[3];
};

struct CLexHashTableContext
{
  CLexHashTableContext *next;
  int64_t old_flags, hash_mask;
  CHashFun *local_var_lst, *fun;
  CHashTable *hash_table_lst, *define_hash_table, *local_hash_table,
      *glbl_hash_table;
};

struct CStreamBlk
{
  CStreamBlk *next, *last;
  char *body;
  bool error;
};

struct CAOTHeapGlblRef
{
  CAOTHeapGlblRef *next;
  int64_t rip;
};

struct CAOTHeapGlbl
{
  CAOTHeapGlbl *next;
  char *str;
  int64_t size;
  CAOTHeapGlblRef *references;
};

static_assert(sizeof(CAOTHeapGlblRef) == 16 &&
              offsetof(CAOTHeapGlblRef, rip) == 8);
static_assert(sizeof(CAOTHeapGlbl) == 32 && offsetof(CAOTHeapGlbl, str) == 8 &&
              offsetof(CAOTHeapGlbl, size) == 16 &&
              offsetof(CAOTHeapGlbl, references) == 24);

struct CExeCode
{
  CExeCode *next;
  uint8_t *machine;
};

static_assert(sizeof(CExeCode) == 16 && offsetof(CExeCode, machine) == 8);

struct CExeGlblAlias
{
  const char *name;
  uint8_t *data;
  int64_t size;
  const CExeGlblAlias *next = nullptr;
};

struct CIntermediateCode;
constexpr uint32_t CMF_I8_JMP_TABLE=0x04, CMF_U8_JMP_TABLE=0x08,
                   CMF_I16_JMP_TABLE=0x10, CMF_U16_JMP_TABLE=0x20;

struct CCodeMisc;
class CPrsStk;
struct CAOTCtrl;

struct CIntermediateCodeBase
{
  CIntermediateCode *next,*last;
  uint16_t ic_code,ic_precedence;
  int16_t ic_cnt,ic_last_start;
};

struct CCodeCtrlABI
{
  CCodeCtrlABI *coc_next;
  CCodeMisc *coc_next_misc,*coc_last_misc;
  CIntermediateCodeBase coc_head;
};
struct CCmpCtrl
{
  CCmpCtrl *next, *last;
  int64_t token, flags, cur_i64;
  uint64_t cur_f64;
  const char *cur_str;
  int64_t cur_str_len, class_dol_offset;
  const char *dollar_buf;
  int64_t dollar_cnt;
  const char *cur_help_idx;
  int64_t last_U16, min_line, max_line, last_line_num, lock_cnt;
  const uint32_t *char_bmp_alpha_numeric;
  CLexHashTableContext htc;
  CHash *hash_entry;
  uint64_t abs_cnts;
  void *asm_undef_hash;
  CMemberLst *local_var_entry;
  void *lb_leave;
  const char *cur_buf_ptr;
  CLexFile *lex_include_stk, *lex_prs_stk, *fun_lex_file;
  CStreamBlk *next_stream_blk, *last_stream_blk;
  CAOT *aot;
  int64_t pass,opts,pass_trace,saved_pass_trace,error_cnt,warning_cnt;
  int64_t cur_ic_float_op_num,last_ic_float_op_num;
  CIntermediateCode *last_float_op_ic;
  bool last_dont_pushable,last_dont_popable,last_float_op_pos,dont_push_float;
  uint8_t pad[4];
  CCodeCtrlABI coc;
  CPrsStk *ps;
  CAOTCtrl *aotc;
  int64_t aot_depth,pmt_line;
};

// State used by the native parser and code emitter for one operation.
struct CCmpState
{
  CCmpCtrl &cc;
  int64_t jit_exception=0;
  const char *parse_error=nullptr;
  bool expression_error=false;
  CExeCode **retained_code=nullptr;
  const CExeGlblAlias *glbl_alias=nullptr;
  CAsm *asm_blk=nullptr;
};

static_assert(sizeof(CLexFile) == 80 && offsetof(CLexFile, next) == 0 &&
              offsetof(CLexFile, buf) == 8 &&
              offsetof(CLexFile, full_name) == 40 && offsetof(CLexFile, doc) == 56 &&
              offsetof(CLexFile, cur_entry) == 64 && offsetof(CLexFile, last_U16) == 76 &&
              offsetof(CLexFile, pad) == 77);
static_assert(offsetof(CCmpCtrl, class_dol_offset) == 64 &&
              offsetof(CCmpCtrl, dollar_buf) == 72 &&
              offsetof(CCmpCtrl, dollar_cnt) == 80 &&
              offsetof(CCmpCtrl, cur_help_idx) == 88 &&
              offsetof(CCmpCtrl, last_U16) == 96 &&
              offsetof(CCmpCtrl, hash_entry) == 216 &&
              offsetof(CCmpCtrl, cur_buf_ptr) == 256 &&
              offsetof(CCmpCtrl, lex_include_stk) == 264 &&
              offsetof(CCmpCtrl, lex_prs_stk) == 272 &&
              offsetof(CCmpCtrl, opts) == 320 &&
              offsetof(CCmpCtrl, pass_trace) == 328 &&
              offsetof(CCmpCtrl, error_cnt) == 344 &&
              offsetof(CCmpCtrl, warning_cnt) == 352 &&
              offsetof(CCmpCtrl, coc) == 392 &&
              offsetof(CCmpCtrl, ps) == 440 &&
              offsetof(CCmpCtrl, aotc) == 448 &&
              offsetof(CCmpCtrl, pmt_line) == 464 &&
              sizeof(CCmpCtrl) == 472);
static_assert(sizeof(CIntermediateCodeBase) == 24 &&
              sizeof(CCodeCtrlABI) == 48);
