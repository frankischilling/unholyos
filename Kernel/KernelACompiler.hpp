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
};

// The prefix through opts is shared with HolyC code. Reserve the remainder of
// KernelA.HH's CCmpCtrl before storing native compiler state.
constexpr size_t HOLYC_CMP_CTRL_SIZE = 472;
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
  int64_t pass, opts;
  uint8_t holy_c_tail[136];
  int64_t pmt_line;
  int64_t jit_exception;
  const char *parse_error;
  unsigned parse_error_count, warning_cnt;
  bool expression_error;
  CExeCode **retained_code;
  const CExeGlblAlias *glbl_alias;
  CAsm *asm_blk;
};

static_assert(sizeof(CLexFile) == 80 && offsetof(CLexFile, next) == 0 &&
              offsetof(CLexFile, buf) == 8 &&
              offsetof(CLexFile, full_name) == 40 && offsetof(CLexFile, doc) == 56 &&
              offsetof(CLexFile, cur_entry) == 64 && offsetof(CLexFile, last_U16) == 76 &&
              offsetof(CLexFile, pad) == 77);
static_assert(offsetof(CCmpCtrl, cur_help_idx) == 88 &&
              offsetof(CCmpCtrl, last_U16) == 96 &&
              offsetof(CCmpCtrl, hash_entry) == 216 &&
              offsetof(CCmpCtrl, cur_buf_ptr) == 256 &&
              offsetof(CCmpCtrl, lex_include_stk) == 264 &&
              offsetof(CCmpCtrl, lex_prs_stk) == 272 &&
              offsetof(CCmpCtrl, opts) == 320 &&
              offsetof(CCmpCtrl, holy_c_tail) == 328 &&
              offsetof(CCmpCtrl, pmt_line) == 464 &&
              offsetof(CCmpCtrl, jit_exception) == HOLYC_CMP_CTRL_SIZE);
