#include "../Kernel/KExts.hpp"
#include "Ctrls/CtrlsA.hpp"
#include "Gr/Gr.hpp"
#include "Gr/GrExt.hpp"
#include "Gr/GrGlbls.hpp"

#include <bit>

extern "C" uint64_t NowCpp();
extern "C" int64_t UnusedStkCpp(const CTask *task, uintptr_t rsp);
extern "C" uint8_t *TaskCallerCpp(CTask *task, int64_t num,
                                  uint8_t saved_context, const uintptr_t *frame);
extern "C" void SpriteExtentsCpp(const uint8_t *elems, int64_t *min_x,
                                  int64_t *max_x, int64_t *min_y, int64_t *max_y);
extern "C" void WallPaperHC(), DrawTermBttnHC(), LeftClickTermBttnHC();

struct CWallPaperGlbls
{
  int64_t last_calc_idle_cnt, last_swap_cnter[MP_PROCESSORS_NUM];
  uint64_t last_calc_idle_delta_time;
  char top_line[sizeof(CTask::wallpaper_data)];
};

struct CTaskWallPaperData
{
  int64_t alloced_u8s, used_u8s;
  char caller_stk[sizeof(CTask::wallpaper_data) - 2 * sizeof(int64_t)];
};

static_assert(sizeof(CWallPaperGlbls) == 1184 &&
              offsetof(CWallPaperGlbls, last_calc_idle_delta_time) == 1032 &&
              offsetof(CWallPaperGlbls, top_line) == 1040);
static_assert(sizeof(CTaskWallPaperData) == sizeof(CTask::wallpaper_data) &&
              offsetof(CTaskWallPaperData, caller_stk) == 16);

static CWallPaperGlbls *wall;
static constexpr unsigned white = BLUE << 4 | WHITE;
static constexpr unsigned yellow = BLUE << 4 | YELLOW;
static constexpr unsigned brown = BLUE << 4 | BROWN;
static constexpr unsigned red = BLUE << 4 | RED;

template <class... T> static void TextPrint(CTask *task, int64_t x, int64_t y,
                                            int64_t attr, const char *fmt,
                                            T... args)
{
  if (y < 0 || x >= TEXT_COLS)
    return;
  uint64_t words[]{sizeof...(args), uint64_t(args)...};
  TextPrintCpp(task, x, y, attr, fmt, words);
}

static uint64_t WallPaperLoad(const CCPU &cpu)
{
  constexpr auto sign = uint64_t{1} << 63;
  auto idle = std::bit_cast<uint64_t>(cpu.idle_factor);
  return F64MulBits(F64AddBits(std::bit_cast<uint64_t>(1.0), idle ^ sign),
                    std::bit_cast<uint64_t>(100.0));
}

extern "C" void WallPaper(CTask *_task)
{
  int64_t l = gr_text_rows - 1;
  auto *fs = CurrentTask();
  auto *old_hash = fs->hash_table;
  auto *t = winmgr.t;
  const bool update = !(winmgr.updates & 31);
  const auto lines = __atomic_load_n(&compiler_imports->cmp->compiled_lines,
                                     __ATOMIC_RELAXED);
  _task->text_attr = white;
  if (SYS_DATA_BP) {
    TextPrint(fs, 0, l--, yellow, "%010X/%010X %010X/%010X%12td%12td%12td",
              SYS_DATA_BP->used_u8s, SYS_DATA_BP->alloced_u8s,
              SYS_CODE_BP->used_u8s, SYS_CODE_BP->alloced_u8s,
              lines, blkdev.read_cnt, blkdev.write_cnt);
    TextPrint(fs, 0, l--, white, "______Data_Heap______ ______Code_Heap______ "
                                "___Lines___ ___Reads___ __Writes___");
  } else {
    TextPrint(fs, 0, l--, white, "%010X/%010X%12td%12td%12td",
              SYS_CODE_BP->used_u8s, SYS_CODE_BP->alloced_u8s,
              lines, blkdev.read_cnt, blkdev.write_cnt);
    TextPrint(fs, 0, l--, white, "____CodeData_Heap____ "
                                "___Lines___ ___Reads___ ___Writes__");
  }
  TextPrint(fs, 0, l--, white, "ProgressBars:%016X %016X %016X %016X",
            sys_progresses[0].val, sys_progresses[1].val,
            sys_progresses[2].val, sys_progresses[3].val);

  uintptr_t rsp;
  asm volatile("movq %%rsp,%0" : "=r"(rsp));
  const auto *frame = static_cast<const uintptr_t *>(__builtin_frame_address(0));
  const auto count = __atomic_load_n(&mp_cnt, __ATOMIC_ACQUIRE);
  for (int64_t i = 0; i < count; i++) {
    auto *c = &cpu_structs[i];
    if (t->calc_idle_cnt != wall->last_calc_idle_cnt) {
      wall->last_calc_idle_delta_time = t->calc_idle_delta_time;
      wall->last_swap_cnter[i] = t->last_swap_cnter[i];
      t->last_swap_cnter[i] = __atomic_load_n(&c->swap_cnter, __ATOMIC_RELAXED);
    }
    auto *task = c->seth_task;
    do {
      if (!ChkPtrRange(task, sizeof(*task)) || !TaskValidateCpp(task))
        break;
      CTaskWallPaperData wpd;
      MemCpy(&wpd, task->wallpaper_data, sizeof(wpd));
      if (update) {
        fs->hash_table = c == CurrentCPU() ? task->hash_table : old_hash;
        uint64_t callers[4];
        for (int64_t j = 0; j < 4; j++)
          callers[j] = reinterpret_cast<uintptr_t>(TaskCallerCpp(task, j, false, frame));
        StrPrintJoin(wpd.caller_stk, "    %-18tp %-18tp %-18tp %-18tp", 4, callers);
      }
      TextPrint(fs, 0, l--, yellow, "%s", wpd.caller_stk);
      auto j = UnusedStkCpp(task, rsp);
      if (j < 0)
        PanicCpp("Stk Overflow", reinterpret_cast<uintptr_t>(task), true);
      if (update) {
        wpd.alloced_u8s = task->code_heap->alloced_u8s;
        wpd.used_u8s = task->code_heap->used_u8s;
        if (task->data_heap != task->code_heap) {
          wpd.alloced_u8s += task->data_heap->alloced_u8s;
          wpd.used_u8s += task->data_heap->used_u8s;
        }
        MemCpy(task->wallpaper_data, &wpd, sizeof(wpd));
      }
      TextPrint(fs, 0, l--, brown, "  %-18ts #%08X %010X %010X/%010X %04X:%02tX:%08X",
                task->task_title, task, j, wpd.used_u8s, wpd.alloced_u8s,
                task->task_flags, task->display_flags, task->win_inhibit);
      if (!TaskValidateCpp(task))
        break;
      task = task->next_task;
    } while (task != c->seth_task);

    auto swaps = t->last_swap_cnter[i] - wall->last_swap_cnter[i];
    auto rate = F64DivBits(F64FromI64(swaps), wall->last_calc_idle_delta_time);
    TextPrint(fs, 0, l--, white, "CPU%02X %2tf%% ContextSwaps/s:%9,d",
              i, WallPaperLoad(*c), F64ToI64(rate, 0xC00));
  }
  TextPrint(fs, 0, l--, white, "  ___Description____ #__Task__ UnusedStk_"
                               " _UsedMem__/_AllocMem_ ______Flags_____");

  if (update || !*wall->top_line) {
    CDateStruct ds;
    Date2Struct(ds, DateFromBits(NowCpp() + DateBits(local_time_offset)));
    auto i = SYS_CODE_BP->alloced_u8s - SYS_CODE_BP->used_u8s;
    if (SYS_DATA_BP)
      i += SYS_DATA_BP->alloced_u8s - SYS_DATA_BP->used_u8s;
    uint64_t args[]{uint64_t(ds.day_of_week), uint64_t("ST_DAYS_OF_WEEK"),
                    uint64_t(ds.mon), uint64_t(ds.day_of_mon), uint64_t(ds.hour),
                    uint64_t(ds.min), uint64_t(ds.sec), winmgr.fps, uint64_t(i)};
    StrPrintJoin(wall->top_line, "%3tZ %02d/%02d %02d:%02d:%02d FPS:%2tf Mem:%010X CPU",
                 sizeof(args) / sizeof(*args), args);
  }
  TextPrint(fs, 0, 0, white, "%s", wall->top_line);
  if (scrncast.record)
    TextPrint(fs, 44 - 4, 0, red, "*");
  for (int64_t i = 0; i < count; i++)
    TextPrint(fs, 44 + i * 2, 0, i & 1 ? white : yellow, "%2tf",
              WallPaperLoad(cpu_structs[i]));
  auto *st = ScanCode2KeyNameCpp(kbd.last_down_scan_code);
  TextPrint(fs, 80 - 18, 0, yellow, "%18ts", st);
  Free(st);
  fs->hash_table = old_hash;
  wall->last_calc_idle_cnt = t->calc_idle_cnt;
}

// Sprite 1 from Adam/WallPaper.HC by Terry A. Davis.
static constexpr uint8_t term_bttn[]{
    SPT_COLOR, YELLOW, SPT_RECT, 0, 0, 0, 0, 0, 0, 0, 0, 40, 0, 0, 0, 24, 0, 0, 0,
    SPT_COLOR, LTBLUE, SPT_RECT, 4, 0, 0, 0, 4, 0, 0, 0, 36, 0, 0, 0, 20, 0, 0, 0,
    SPT_COLOR, WHITE, SPT_TEXT, 4, 0, 0, 0, 8, 0, 0, 0, 'T', 'e', 'r', 'm', 0,
    SPT_END};
static_assert(sizeof(term_bttn) == 55);

extern "C" void DrawTermBttn(CDC *dc, CCtrl *c)
{
  if (BlinkCpp(std::bit_cast<uint64_t>(2.5)))
    Sprite3(*dc, c->left, c->top, 0, term_bttn, sizeof(term_bttn));
}

extern "C" void LeftClickTermBttn(CCtrl *, int64_t, int64_t, uint8_t down)
{
  if (down)
    UserCpp(nullptr, 0, nullptr);
}

static CCtrl *TermBttnNew()
{
  int64_t min_x, max_x, min_y, max_y;
  SpriteExtentsCpp(term_bttn, &min_x, &max_x, &min_y, &max_y);
  if (min_x != 0 || min_y != 0 || max_x < 0 || max_y < 0)
    return nullptr;
  auto *c = reinterpret_cast<CCtrl *>(ACAllocCpp(sizeof(CCtrl)));
  if (!c)
    return nullptr;
  auto *task = sys_winmgr_task;
  c->win_task = task;
  c->flags = CTRLF_SHOW;
  c->type = CTRLT_GENERIC;
  c->draw_it = reinterpret_cast<uintptr_t>(DrawTermBttnHC);
  c->left_click = reinterpret_cast<uintptr_t>(LeftClickTermBttnHC);
  c->left = task->pix_width - max_x - 1;
  c->right = c->left + max_x;
  c->top = task->pix_height - max_y - 1;
  c->bottom = c->top + max_y;
  auto flags = GetRFlags();
  asm volatile("cli" ::: "memory");
  QueIns(*c, *task->last_ctrl);
  TaskDerivedValsUpdateCpp(task, true);
  SetRFlags(flags);
  return c;
}

bool WallPaperInit()
{
  if (!compiler_imports->cmp)
    return false;
  wall = reinterpret_cast<CWallPaperGlbls *>(ACAllocCpp(sizeof(CWallPaperGlbls)));
  if (!wall)
    return false;
  if (!TermBttnNew()) {
    Free(wall);
    wall = nullptr;
    return false;
  }
  wall->last_calc_idle_delta_time = std::bit_cast<uint64_t>(1.0);
  sys_winmgr_task->text_attr = white;
  gr.fp_wall_paper = reinterpret_cast<uintptr_t>(WallPaperHC);
  return true;
}
