#include "../Kernel/KernelB.hpp"
#include "Gr/GrGlbls.hpp"
#include "Gr/GrExt.hpp"
#include "Menu.hpp"
#include "Ctrls/CtrlsA.hpp"
#include "DolDoc/DolDoc.hpp"

#include <bit>

alignas(8) CWinMgrGlbls winmgr{0, 0, 0, std::bit_cast<uint64_t>(WINMGR_FPS),
                   0, 0, nullptr, false, false, false};

extern "C" uint64_t RegWriteCpp(const char *path, const char *fmt, int64_t argc,
                                const uint64_t *argv);
extern "C" void WinToTopHC(),WinFocusHC();

void ProgressBarsRegTf(const char *path)
{
  if (!path)
    return;
  auto t = tSCpp();
  uint64_t args[PROGRESS_BARS_NUM];
  for (int64_t i = 0; i < PROGRESS_BARS_NUM; i++) {
    auto t0 = sys_progresses[i].t0;
    args[i] = t0 ? F64AddBits(t, t0 ^ (1ULL << 63)) : 0;
  }
  RegWriteCpp(path,
              "progress1_tf=%0.3f;progress2_tf=%0.3f;\n"
              "progress3_tf=%0.3f;progress4_tf=%0.3f;\n",
              PROGRESS_BARS_NUM, args);
}

constexpr int64_t PROGRESS_BAR_HEIGHT = 20,
                  PROGRESS_BAR_WIDTH = 3 * GR_WIDTH / 4;

static void DrawProgressBars(CDC *dc)
{
  constexpr auto x = (GR_WIDTH - PROGRESS_BAR_WIDTH) / 2;
  for (int64_t i = 0; i < PROGRESS_BARS_NUM; i++) {
    const auto &progress = sys_progresses[i];
    auto m = progress.max;
    if (!m)
      continue;
    auto y = (GR_HEIGHT -
              (PROGRESS_BARS_NUM * 2 - 1 - i * 4) * PROGRESS_BAR_HEIGHT) /
             2;
    dc->color = {{BLACK, 0}, {0, 0}};
    GrRectCpp(dc, x, y, PROGRESS_BAR_WIDTH, PROGRESS_BAR_HEIGHT);

    dc->color = {{LTGREEN, 0}, {0, 0}};
    auto n = progress.val;
    if (n > m)
      n = m;
    GrRectCpp(dc, x + 2, y + 2,
              int64_t(uint64_t(n) * (PROGRESS_BAR_WIDTH - 4)) / m,
              PROGRESS_BAR_HEIGHT - 4);

    if (m > 1) {
      dc->color = {{BLACK, 0}, {0, 0}};
      auto k = m > 20 ? 20 : m;
      for (int64_t j = 0; j < k; j++) {
        auto tick = x + 1 + j * (PROGRESS_BAR_WIDTH - 4) / k;
        GrLineCpp(dc, tick, y + 4, tick, y + PROGRESS_BAR_HEIGHT - 4, 1, 0);
      }
    }

    dc->color = {{GREEN, 0}, {0, 0}};
    const uint64_t values[]{uint64_t(n), uint64_t(m)};
    char *st = *progress.desc ? StrNew(progress.desc, CurrentTask()->data_heap)
                              : MStrPrintCpp("%d/%d", 2, values);
    if (st && progress.t0) {
      const uint64_t args[]{reinterpret_cast<uintptr_t>(st),
                            F64AddBits(tSCpp(), progress.t0 ^ (1ULL << 63))};
      auto *st2 = MStrPrintCpp("%s %fs", 2, args);
      Free(st);
      st = st2;
    }
    if (st && progress.tf) {
      const uint64_t args[]{reinterpret_cast<uintptr_t>(st), progress.tf};
      auto *st2 = MStrPrintCpp("%s/%fs", 2, args);
      Free(st);
      st = st2;
    }
    if (st) {
      const uint64_t arg = reinterpret_cast<uintptr_t>(st);
      GrPrintCpp(dc, (GR_WIDTH - FONT_WIDTH * StrLen(st)) / 2,
                 y + (PROGRESS_BAR_HEIGHT - FONT_HEIGHT) / 2, "%s", 1, &arg);
      Free(st);
    }
  }
}

static void DrawWinGrid(CDC *dc)
{
  constexpr auto width = std::bit_cast<uint64_t>(double(GR_WIDTH));
  constexpr auto height = std::bit_cast<uint64_t>(double(GR_HEIGHT));
  dc->color = {{BLACK, 0}, {0, 0}};
  dc->thick = 1;
  for (auto d = ms_grid.x_offset; F64CompareBits(d, width) < 0;
       d = F64AddBits(d, ms_grid.x)) {
    auto x = F64ToI64(d, 0x0C00);
    GrLineCpp(dc, x, 0, x, GR_HEIGHT - 1, 1, 0);
  }
  for (auto d = ms_grid.y_offset; F64CompareBits(d, height) < 0;
       d = F64AddBits(d, ms_grid.y)) {
    auto y = F64ToI64(d, 0x0C00);
    GrLineCpp(dc, 0, y, GR_WIDTH - 1, y, 1, 0);
  }
}

extern "C" void WinGridCpp(uint8_t val)
{
  const auto last_grid = ms_grid;
  if (!val || PopUpFormCpp(reinterpret_cast<uint8_t *>(&ms_grid), "CGridGlbls",
                         DOF_SIZE_MIN, nullptr, nullptr)) {
    if (!val)
      GridInitCpp();
    const auto rescale = [](int64_t prescale, uint64_t last, uint64_t speed) {
      return F64ToI64(F64MulBits(F64FromI64(prescale), F64DivBits(last, speed)),
                      0x0C00);
    };
    ms_hard.prescale.x = rescale(ms_hard.prescale.x, last_grid.x_speed,
                                ms_grid.x_speed);
    ms_hard.prescale.y = rescale(ms_hard.prescale.y, last_grid.y_speed,
                                ms_grid.y_speed);
    ms_hard.prescale.z = rescale(ms_hard.prescale.z, last_grid.z_speed,
                                ms_grid.z_speed);
  } else
    ms_grid = last_grid;
}

extern "C" int64_t PopUpCpp(const char *src, CTask *parent, CTask **popup);
extern "C" void CtrlAltGHC();

extern "C" void CtrlAltGCpp(int64_t sc)
{
  PopUpCpp(sc & SCF_SHIFT ? "WinGrid(OFF);" : "WinGrid(ON);", nullptr, nullptr);
}

static CTask *ext_ASCII_task;
extern "C" void ExtendedASCIIHC();
extern "C" void CtrlAltAHC();
extern "C" void PostMsgCpp(CTask *task, int64_t msg_code, int64_t arg1,
                          int64_t arg2, int64_t flags);

extern "C" void ExtendedASCIICpp(int64_t)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return;
  constexpr char header[] = "Sel Char and Press <ESC>\n$LTBLUE$";
  DocPutS(*doc, header, sizeof(header) - 1);
  for (uint64_t i = 0; i < 256; ++i) {
    if (i >= CH_SHIFT_SPACE && i != 0x7F) {
      char literal[]{char(i), 0};
      const char *label = literal;
      switch (i) {
        case CH_SHIFT_SPACE: label = R"(\x1F)"; break;
        case '$': label = R"(\x24)"; break;
        case '"': label = R"(\")"; break;
        case '\\': label = R"(\\)"; break;
      }
      const uint64_t args[]{reinterpret_cast<uintptr_t>(label), i};
      DocPrintCpp(doc, R"($MU-UL,"%s",LE=%d$)", 2, args);
    } else
      DocPutS(*doc, " ", 1);
    if ((i & 15) == 15)
      DocPutS(*doc, "\n", 1);
  }
  const auto ch = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  if (ch >= 0)
    PostMsgCpp(ext_ASCII_task, MSG_KEY_DOWN_UP, ch, Char2ScanCodeCpp(ch, 0), 0);
}

extern "C" void CtrlAltACpp(int64_t)
{
  if ((ext_ASCII_task = sys_focus_task))
    SpawnCpp(reinterpret_cast<uintptr_t>(ExtendedASCIIHC), nullptr, nullptr, -1,
             nullptr, 0, JOBF_ADD_TO_QUE);
}

bool WinInit()
{
  winmgr.ideal_refresh_tS = tSCpp();
  winmgr.last_refresh_tS = tSCpp();
  winmgr.t = reinterpret_cast<CWinMgrTimingGlbls *>(
      CAlloc(sizeof(CWinMgrTimingGlbls), CurrentTask()->data_heap));
  if (!winmgr.t)
    return false;
  ext[EXT_WIN_TO_TOP]=reinterpret_cast<CExt>(WinToTopHC);
  ext[EXT_WIN_FOCUS]=reinterpret_cast<CExt>(WinFocusHC);
  winmgr.t->last_calc_idle_time = tSCpp();
  CtrlAltCBSetCpp('G', reinterpret_cast<uintptr_t>(CtrlAltGHC),
                  "Cmd /Grid On", "Cmd /Grid Off", false);
  CtrlAltCBSetCpp('A', reinterpret_cast<uintptr_t>(CtrlAltAHC),
                  "Cmd /Extended ASCII", nullptr, false);
  return true;
}

extern "C" CTask *WinRefocusCpp(CTask *task)
{
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  if (!task && sys_winmgr_task)
    for (task = sys_winmgr_task->last_task;
         task != sys_winmgr_task && TaskValidateCpp(task);
         task = task->last_task)
      if (!(task->win_inhibit & WIF_SELF_FOCUS)) {
        sys_focus_task = task;
        break;
      }
  SetRFlags(flags);
  return sys_focus_task;
}

static int64_t WinOnTopWindows()
{
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  int64_t res = 0;
  CTask *first_moved_fwd = nullptr;
  for (auto *task = sys_winmgr_task->next_task;
       task != sys_winmgr_task && task != first_moved_fwd &&
       TaskValidateCpp(task);) {
    auto *next = task->next_task;
    if ((task->display_flags & DISPLAYF_WIN_ON_TOP) &&
        task != sys_winmgr_task->last_task) {
      TaskQueRemCpp(task);
      TaskQueInsCpp(task, sys_winmgr_task);
      ++res;
      if (!first_moved_fwd)
        first_moved_fwd = task;
    }
    task = next;
  }
  SetRFlags(flags);
  return res;
}

extern "C" int64_t WinToTopCpp(CTask *task, uint8_t update_z_buf)
{
  if (!task)
    task = CurrentTask();
  if (!TaskValidateCpp(task) || task->gs->num)
    return 0;
  WinDerivedValsUpdate(task);
  CtrlsUpdate(task);
  if (!sys_winmgr_task || task == sys_winmgr_task)
    return 0;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  int64_t res = 0;
  if (task != sys_winmgr_task->last_task) {
    TaskQueRemCpp(task);
    TaskQueInsCpp(task, sys_winmgr_task);
    ++res;
  }
  if (!(task->win_inhibit & WIF_SELF_FOCUS))
    sys_focus_task = task;
  if (res && !(task->display_flags & DISPLAYF_CHILDREN_NOT_ON_TOP)) {
    auto *head = reinterpret_cast<CTask *>(
        reinterpret_cast<uintptr_t>(&task->next_child_task) -
        offsetof(CTask, next_sibling_task));
    for (auto *child = task->next_child_task;
         child != head && TaskValidateCpp(child);
         child = child->next_sibling_task)
      res += WinToTopCpp(child, false);
    if (task->popup_task && task->popup_task->parent_task == task)
      res += WinToTopCpp(task->popup_task, false);
  }
  SetRFlags(flags);
  res += WinOnTopWindows();
  if (res && update_z_buf)
    WinZBufUpdateCpp();
  return res;
}

extern "C" CTask *WinFocusCpp(CTask *task)
{
  if (!task)
    task = CurrentTask();
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  if (!TaskValidateCpp(task) || (task->win_inhibit & WIF_SELF_FOCUS))
    task = WinRefocusCpp(sys_focus_task);
  if (task) {
    sys_focus_task = task;
    WinToTopCpp(task, true);
  }
  SetRFlags(flags);
  return sys_focus_task;
}

extern "C" bool WinHorzCpp(int64_t left, int64_t right, CTask *task)
{
  auto width = static_cast<int64_t>(uint64_t(right) - left);
  if (!task)
    task = CurrentTask();
  if (!TaskValidateCpp(task))
    return false;
  if (width < 0)
    width = 0;
  if (left >= TEXT_COLS) {
    left = TEXT_COLS - 1;
    right = uint64_t(left) + width;
  }
  if (right < 0) {
    right = 0;
    left = -width;
  }
  if (left > right) {
    if (left > 0)
      right = left;
    else
      left = right;
  }
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  bool changed = task->win_left != left || task->win_right != right;
  if (changed) {
    task->win_left = left;
    task->win_right = right;
    WinDerivedValsUpdate(task);
    if (task->display_flags & DISPLAYF_SHOW)
      __atomic_fetch_or(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, 1,
                        __ATOMIC_RELAXED);
  }
  SetRFlags(flags);
  if (changed)
    CtrlsUpdate(task);
  return changed;
}

extern "C" bool WinVertCpp(int64_t top, int64_t bottom, CTask *task)
{
  auto height = static_cast<int64_t>(uint64_t(bottom) - top);
  if (!task)
    task = CurrentTask();
  if (!TaskValidateCpp(task))
    return false;
  if (height < 0)
    height = 0;
  if (top >= gr_text_rows) {
    top = gr_text_rows - 1;
    bottom = uint64_t(top) + height;
  }
  if (bottom <= 0) {
    bottom = 1;
    top = bottom - height;
  }
  if (top > bottom) {
    if (top >= 0)
      bottom = top;
    else
      top = bottom;
  }
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  bool changed = task->win_top != top || task->win_bottom != bottom;
  if (changed) {
    task->win_top = top;
    task->win_bottom = bottom;
    WinDerivedValsUpdate(task);
    if (task->display_flags & DISPLAYF_SHOW)
      __atomic_fetch_or(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, 1,
                        __ATOMIC_RELAXED);
  }
  SetRFlags(flags);
  if (changed)
    CtrlsUpdate(task);
  return changed;
}

static void WinTile(bool vert)
{
  if (!sys_winmgr_task)
    return;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  auto *task = sys_winmgr_task;
  int64_t cnt = 0;
  do {
    if (!(task->win_inhibit & WIF_SELF_FOCUS))
      ++cnt;
    task = task->last_task;
  } while (task != sys_winmgr_task);

  int64_t i = 0;
  CTask *last_task = nullptr;
  do {
    if (!(task->win_inhibit & WIF_SELF_FOCUS)) {
      int64_t no_border = !!(task->display_flags & DISPLAYF_NO_BORDER);
      int64_t c = cnt - (i & ~3);
      if (c > 4)
        c = 4;
      if (vert) {
        auto horz_size = TEXT_COLS / c;
        WinHorzCpp((i & 3) * horz_size + 1 - no_border,
                   (i & 3) == 3 ? TEXT_COLS - 2 :
                                  ((i & 3) + 1) * horz_size - 1 + no_border,
                   task);
        WinVertCpp(2 - no_border, gr_text_rows - 2 + no_border, task);
      } else {
        auto vert_size = (gr_text_rows - 1) / c;
        WinHorzCpp(1 - no_border, TEXT_COLS - 2 + no_border, task);
        WinVertCpp((i & 3) * vert_size + 2 - no_border,
                   (i & 3) == 3 ? gr_text_rows - 2 :
                                  ((i & 3) + 1) * vert_size + no_border,
                   task);
      }
      last_task = task;
      ++i;
    }
    task = task->last_task;
  } while (task != sys_winmgr_task);
  if (last_task) {
    if (vert)
      WinHorzCpp(last_task->win_left, TEXT_COLS - 2, last_task);
    else
      WinVertCpp(last_task->win_top, gr_text_rows - 2, last_task);
  }
  SetRFlags(flags);
}

extern "C" void WinTileHorzCpp()
{
  WinTile(false);
}

extern "C" void WinTileVertCpp()
{
  WinTile(true);
}

extern "C" void WinMaxCpp(CTask *task)
{
  if (!task)
    task = CurrentTask();
  if (!TaskValidateCpp(task))
    return;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  int64_t no_border = !!(task->display_flags & DISPLAYF_NO_BORDER);
  WinHorzCpp(1 - no_border, TEXT_COLS - 2 + no_border, task);
  WinVertCpp(2 - no_border, gr_text_rows - 2 + no_border, task);
  WinToTopCpp(task, true);
  SetRFlags(flags);
}

extern "C" bool WinBorderCpp(uint8_t val, CTask *task)
{
  if (!task)
    task = CurrentTask();
  if (!TaskValidateCpp(task))
    return false;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  bool old_has_border = !(task->display_flags & DISPLAYF_NO_BORDER);
  if (bool(val) != old_has_border) {
    task->display_flags ^= DISPLAYF_NO_BORDER;
    uint64_t delta = val ? 1 : -1;
    task->win_left += delta;
    task->win_right -= delta;
    task->win_top += delta;
    task->win_bottom -= delta;
    WinDerivedValsUpdate(task);
  }
  SetRFlags(flags);
  if (bool(val) != old_has_border)
    CtrlsUpdate(task);
  return old_has_border;
}

extern "C" void WinScrollNullCpp(CTask *task, CD3I64 *s)
{
  s->x = task->scroll_x;
  s->y = task->scroll_y;
  s->z = task->scroll_z;
  task->scroll_x = 0;
  task->scroll_y = 0;
  task->scroll_z = 0;
}

extern "C" void WinScrollRestoreCpp(CTask *task, CD3I64 *s)
{
  task->scroll_x = s->x;
  task->scroll_y = s->y;
  task->scroll_z = s->z;
}

static void DrawMs(CDC *dc)
{
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  auto x = ms.pos.x, y = ms.pos.y;
  auto color = ms.lb ? LTPURPLE : ms.rb ? LTCYAN : BLACK;
  SetRFlags(flags);
  if (!ms.show || !ms_hard.installed)
    return;
  if (!(SYS_RUN_LEVEL & RLF_VGA)) {
    const auto col = ms.pos_text.x, row = ms.pos_text.y;
    if (uint64_t(col)<TEXT_COLS && uint64_t(row)<uint64_t(gr_text_rows))
      gr.text_base[row*TEXT_COLS+col] ^= 0x7F00;
    return;
  }
  if (!gr.fp_draw_ms)
    return;

  dc->color.c0.rop = ROPB_XOR;
  dc->color.c0.color = color ^ TRANSPARENT;
  auto addr = reinterpret_cast<uintptr_t>(dc);
  if (winmgr.grab_scroll && gr.fp_draw_grab_ms)
    CallHolyC4(gr.fp_draw_grab_ms, addr, x, y, winmgr.grab_scroll_closed);
  else
    CallHolyC3(gr.fp_draw_ms, addr, x, y);
}

extern "C" void WinFinalUpdateCpp(CDC *dc)
{
  if (ms_grid.show)
    DrawWinGrid(dc);
  if (ms_grid.coord) {
    const uint64_t args[]{uint64_t(ms.pos.x), uint64_t(ms.pos.y)};
    GrPrintCpp(dc, GR_WIDTH - FONT_WIDTH * 10, FONT_HEIGHT * 3,
               "(%03d,%03d)", 2, args);
  }
  if (SYS_RUN_LEVEL & RLF_VGA)
    DrawProgressBars(dc);
  if (winmgr.show_menu)
    DrawMenu(dc);
  else
    MenuSelect(nullptr);
  DrawMs(dc);
}

bool WinMsInput()
{
  if (!ms_hard.installed)
    return false;
  ms.has_wheel = ms_hard.has_wheel;
  if (!ms_hard.evt)
    return false;
  MsUpdate(ms_hard.pos.x, ms_hard.pos.y, ms_hard.pos.z, ms_hard.bttns[0],
           ms_hard.bttns[1]);
  ms_hard.evt = false;
  ms.speed = ms_hard.speed;
  ms.timestamp = ms_hard.timestamp;
  return true;
}

void WinMsUpdate()
{
  if (!WinMsInput())
    ms.speed = F64MulBits(ms.speed, std::bit_cast<uint64_t>(0.95));
  if (gr.scrn_zoom != 1) {
    auto x = (uint64_t(ms.pos.x) - gr.sx) * gr.scrn_zoom;
    auto y = (uint64_t(ms.pos.y) - gr.sy) * gr.scrn_zoom;
    if (gr.continuous_scroll || x < 8 || x >= GR_WIDTH - 8 || y < 8 ||
        y >= GR_HEIGHT - 8)
      GrScaleZoomCpp(std::bit_cast<uint64_t>(1.0));
  }
}
