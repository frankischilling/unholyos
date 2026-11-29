#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr unsigned ARC_BITS_MAX = 12;
constexpr unsigned ARC_TABLE_SIZE = 1 << ARC_BITS_MAX;
constexpr uint8_t CT_NONE = 1, CT_7_BIT = 2, CT_8_BIT = 3;

struct [[gnu::packed]] CArcCompress
{
  uint64_t compressed_size, expanded_size;
  uint8_t compression_type;
};

static_assert(sizeof(CArcCompress) == 17 &&
              offsetof(CArcCompress, compressed_size) == 0 &&
              offsetof(CArcCompress, expanded_size) == 8 &&
              offsetof(CArcCompress, compression_type) == 16);

struct CArcEntry
{
  CArcEntry *next;
  uint16_t basecode;
  uint8_t ch, pad;
  uint32_t pad2;
};

struct CArcCtrl
{
  int64_t src_pos, src_size, dst_pos, dst_size;
  const uint8_t *src_buf;
  uint8_t *dst_buf;
  int64_t min_bits, min_table_entry;
  CArcEntry *cur_entry, *next_entry;
  int64_t cur_bits_in_use, next_bits_in_use;
  uint8_t *stk_ptr, *stk_base;
  int64_t free_idx, free_limit, saved_basecode, entry_used, last_ch;
  CArcEntry compress[ARC_TABLE_SIZE];
  CArcEntry *hash[ARC_TABLE_SIZE];
};

static_assert(sizeof(CArcEntry) == 16 && offsetof(CArcEntry, basecode) == 8 &&
              offsetof(CArcEntry, ch) == 10 && offsetof(CArcEntry, pad) == 11 &&
              offsetof(CArcEntry, pad2) == 12);
static_assert(sizeof(CArcCtrl) == 98456 &&
              offsetof(CArcCtrl, min_table_entry) == 56 &&
              offsetof(CArcCtrl, cur_entry) == 64 &&
              offsetof(CArcCtrl, next_entry) == 72 &&
              offsetof(CArcCtrl, cur_bits_in_use) == 80 &&
              offsetof(CArcCtrl, next_bits_in_use) == 88 &&
              offsetof(CArcCtrl, free_idx) == 112 &&
              offsetof(CArcCtrl, free_limit) == 120 &&
              offsetof(CArcCtrl, entry_used) == 136 &&
              offsetof(CArcCtrl, compress) == 152 &&
              offsetof(CArcCtrl, hash) == 65688);

struct CArcDecodeEntry
{
  uint16_t basecode, children;
  uint8_t ch;
  bool linked, assigned;
};

struct CArcDecodeCtrl
{
  unsigned min_table_entry, free_idx, free_limit, next_bits_in_use;
  unsigned cur_entry, next_entry;
  CArcDecodeEntry compress[ARC_TABLE_SIZE];
  uint8_t stack[ARC_TABLE_SIZE];
};

struct CArcEncodeCtrl
{
  CArcDecodeCtrl state;
  uint16_t heads[ARC_TABLE_SIZE], links[ARC_TABLE_SIZE];
};

// Allow one byte beyond the stored size for a final code-width transition.
constexpr size_t ARC_WRITE_OVERHEAD = sizeof(CArcCompress) + 1;

bool ArcReadHeader(const uint8_t *src, size_t src_size, CArcCompress &arc);
bool ArcExpandBuf(const uint8_t *src, size_t src_size, uint8_t *dst,
                  size_t dst_size, CArcDecodeCtrl *ctrl);
size_t ArcCompressBuf(const uint8_t *src, size_t size, uint8_t *dst,
                      size_t dst_size, CArcEncodeCtrl &ctrl);

#if !__STDC_HOSTED__
struct CHeapCtrl;
uint8_t *ExpandBuf(const uint8_t *data, size_t size, size_t &expanded,
                   CHeapCtrl *hc);
#endif
