#pragma once

struct [[gnu::packed]] CTSS
{
  uint32_t res1;
  uint64_t rsp0, rsp1, rsp2, res2, ist1, ist2, ist3, ist4, ist5, ist6, ist7, res3;
  uint16_t res4, io_map_offset;
  uint8_t io_map[0x10000 / 8];
  uint8_t *st0, *st1, *st2;
  uint16_t tr, tr_ring3;
};

static_assert(offsetof(CTSS, rsp0) == 4 &&
              offsetof(CTSS, io_map_offset) == 102 &&
              offsetof(CTSS, io_map) == 104 &&
              offsetof(CTSS, tr) == 8320 && sizeof(CTSS) == 8324);

struct [[gnu::may_alias]] CTaskDying
{
  CTaskDying *next, *last;
  int64_t wake_jiffy;
};
static_assert(sizeof(CTaskDying) == 24 && offsetof(CTaskDying, wake_jiffy) == 16);

struct CCPU
{
  CCPU *addr;
  int64_t num, cpu_flags, startup_rip, idle_pt_hits;
  double idle_factor;
  int64_t total_jiffies;
  CTask *seth_task, *idle_task;
  int64_t tr, swap_cnter;
  void (*profiler_timer_irq)(CTask *task);
  CTaskDying *next_dying, *last_dying;
  int64_t kill_jiffy;
  CTSS *tss;
  int64_t start_stk[16];
};

static_assert(sizeof(CCPU) == 0x100 && offsetof(CCPU, num) == 8);
static_assert(offsetof(CCPU, seth_task) == 0x38 &&
              offsetof(CCPU, idle_task) == 0x40 &&
              offsetof(CCPU, profiler_timer_irq) == 0x58 &&
              offsetof(CCPU, start_stk) == 0x80);
static_assert(offsetof(CCPU, next_dying) == 0x60 &&
              offsetof(CCPU, last_dying) == 0x68 &&
              offsetof(CCPU, kill_jiffy) == 0x70);
