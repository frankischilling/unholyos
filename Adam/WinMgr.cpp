#include "DolDoc/DocPutKey.hpp"
#include "Gr/GrExt.hpp"
#include "Gr/GrGlbls.hpp"
#include "Menu.hpp"
#include "ASnd.hpp"
#include "Ctrls/CtrlsA.hpp"
#include <bit>

static int64_t *WinMgrUpdates()
{
  // The packed global begins at the aligned update counter.
  return static_cast<int64_t *>(__builtin_assume_aligned(&winmgr, 8));
}

extern "C" void RefreshCpp(int64_t cnt, uint8_t force)
{
  auto *task = CurrentTask();
  auto *mgr = sys_winmgr_task;
  if (!mgr || mgr == task)
    return;
  auto old_task_flags =
      __atomic_fetch_or(&task->task_flags, TASKF_IDLE, __ATOMIC_RELAXED);
  auto *doc = DocPut();
  if (!cnt && force)
    __atomic_fetch_or(&sys_semas[SEMA_JUST_PUMP_MSGS].flags, 1,
                      __ATOMIC_RELAXED);
  auto wake = [&]() {
    if (force)
      mgr->wake_jiffy = __atomic_load_n(&cnts.jiffies, __ATOMIC_RELAXED);
  };
  auto &refresh = sys_semas[SEMA_REFRESH_IN_PROGRESS].flags;
  while (__atomic_load_n(&refresh, __ATOMIC_RELAXED) & 1) {
    wake();
    _YIELD();
  }

  uint64_t old_doc_flags = 0;
  if (cnt > 1 && doc)
    old_doc_flags =
        __atomic_fetch_or(&doc->flags, DOCF_DO_FULL_REFRESH, __ATOMIC_RELAXED);
  int64_t update_cnt =
      uint64_t(__atomic_load_n(WinMgrUpdates(), __ATOMIC_RELAXED)) + cnt;
  while (__atomic_load_n(WinMgrUpdates(), __ATOMIC_RELAXED) < update_cnt) {
    wake();
    SleepCpp(1);
  }
  if (cnt > 1 && doc) {
    if (old_doc_flags & DOCF_DO_FULL_REFRESH)
      __atomic_fetch_or(&doc->flags, DOCF_DO_FULL_REFRESH, __ATOMIC_RELAXED);
    else
      __atomic_fetch_and(&doc->flags, ~DOCF_DO_FULL_REFRESH, __ATOMIC_RELAXED);
  }
  if (old_task_flags & TASKF_IDLE)
    __atomic_fetch_or(&task->task_flags, TASKF_IDLE, __ATOMIC_RELAXED);
  else
    __atomic_fetch_and(&task->task_flags, ~TASKF_IDLE, __ATOMIC_RELAXED);
}

struct CWinMsgPos
{
  int64_t x, y, single_x, single_y;
};

static int64_t WinQueButton(CTask *task, bool que, bool left, uint64_t time,
                            const CWinMsgPos &pos, CD3I64 &single_ms)
{
  bool down = left ? ms.lb : ms.rb;
  bool was_down = left ? ms_last.lb : ms_last.rb;
  auto &deadline = left ? ms.left_dbl_time : ms.right_dbl_time;
  auto &dbl = left ? ms.left_dbl : ms.right_dbl;
  auto &sent = left ? ms.left_down_sent : ms.right_down_sent;
  auto code = left ? MSG_MS_L_DOWN : MSG_MS_R_DOWN;
  int64_t msg_code = MSG_NULL;
  auto post = [&](int64_t msg, int64_t px, int64_t py) {
    if (que)
      TaskMsgCpp(task, nullptr, msg, px, py, 0);
    msg_code = msg;
  };
  if (deadline) {
    if (time > deadline || (deadline >> 63)) {
      if (!sent) {
        post(code + (dbl ? 2 : 0), dbl ? pos.x : pos.single_x,
             dbl ? pos.y : pos.single_y);
        sent = true;
      }
      if (!down) {
        post(code + (dbl ? 3 : 1), pos.x, pos.y);
        deadline = 0;
      }
    } else if (down && !was_down) {
      deadline = time;
      dbl = true;
    }
  } else if (task->win_inhibit & (left ? WIF_FOCUS_TASK_MS_L_D :
                                        WIF_FOCUS_TASK_MS_R_D)) {
    if (down != was_down)
      post(code + !down, pos.x, pos.y);
  } else if (down && !was_down) {
    dbl = sent = false;
    deadline = F64AddBits(time, ms.dbl_time);
    single_ms.x = ms.pos.x;
    single_ms.y = ms.pos.y;
  }
  return msg_code;
}

extern "C" int64_t WinMgrSleepCpp(uint8_t flush_msgs = false);

static CCtrl *WinCtrlAt(CTask *task, int64_t x, int64_t y)
{
  auto *head = CtrlHead(task);
  for (auto *c = task->next_ctrl; c != head; c = c->next)
    if (CtrlInsideCpp(c, x, y))
      return c;
  return nullptr;
}

static int64_t WinQueIPMsgs(CTask *task, bool que)
{
  static CD3I64 single_ms;
  bool moved =
      old_ms.presnap.x != ms.presnap.x || old_ms.presnap.y != ms.presnap.y;
  auto time = tSCpp();
  const auto pix_left = uint64_t(task->pix_left) + task->scroll_x;
  const auto pix_top = uint64_t(task->pix_top) + task->scroll_y;
  const CWinMsgPos pos{int64_t(uint64_t(ms.pos.x) - pix_left),
                       int64_t(uint64_t(ms.pos.y) - pix_top),
                       int64_t(uint64_t(single_ms.x) - pix_left),
                       int64_t(uint64_t(single_ms.y) - pix_top)};
  if (moved && que)
    TaskMsgCpp(task, nullptr, MSG_MS_MOVE, pos.x, pos.y, 0);
  auto left = WinQueButton(task, que, true, time, pos, single_ms);
  auto right = WinQueButton(task, que, false, time, pos, single_ms);
  MemCpy(&ms_last, &ms, sizeof(ms));
  MemCpy(&old_ms, &ms, sizeof(ms));
  return right ? right : left ? left : moved ? MSG_MS_MOVE : MSG_NULL;
}

extern "C" int64_t WinQueIPMsgsCpp(uint8_t que)
{
  auto *task = sys_focus_task;
  if (winmgr.grab_scroll || !TaskValidateCpp(task))
    return MSG_NULL;
  return WinQueIPMsgs(task, que);
}

int64_t WinQueueMouseMsgs()
{
  auto *task = sys_focus_task;
  if (!TaskValidateCpp(task))
    return MSG_NULL;
  const bool que = (task->win_inhibit & WIF_FOCUS_TASK_CTRLS) ||
                   !WinCtrlAt(task, ms.pos.x, ms.pos.y);
  // CtrlInside can change focus. WinQueIPMsgs samples it after the callback.
  return WinQueIPMsgsCpp(que);
}

static CTask *WinTaskAt(int64_t x, int64_t y)
{
  auto *mgr = sys_winmgr_task;
  auto *task = mgr->last_task;
  const auto flags = GetRFlags();
  for (;;) {
    asm volatile("cli" : : : "memory");
    if (!TaskValidateCpp(task)) {
      SetRFlags(flags);
      return nullptr;
    }
    if (WinInside(x, y, task, FONT_WIDTH)) {
      SetRFlags(flags);
      return task;
    }
    if (task == mgr) {
      SetRFlags(flags);
      return nullptr;
    }
    task = task->last_task;
    SetRFlags(flags);
  }
}

static bool WinTaskLive(CTask *task, int64_t num)
{
  return TaskValidateCpp(task) && task->task_num == num;
}

static bool WinInputAllowed(CTask *task, uint32_t self, uint32_t focus)
{
  auto *other = sys_focus_task;
  return !(task->win_inhibit & self) &&
         (!TaskValidateCpp(other) || !(other->win_inhibit & focus));
}

static bool WinMenuKey(uint8_t key)
{
  return kbd.down_bitmap[key / 32] & (1U << (key % 32));
}

static bool WinMenuAllowed()
{
  auto *focus = sys_focus_task;
  return TaskValidateCpp(focus) && !(focus->win_inhibit & WIF_FOCUS_TASK_MENU);
}

static uint8_t WinMenuArrow()
{
  constexpr uint8_t keys[]{SC_CURSOR_LEFT, SC_CURSOR_RIGHT, SC_CURSOR_UP,
                           SC_CURSOR_DOWN};
  for (auto key : keys)
    if (WinMenuKey(key))
      return key;
  return 0;
}

extern "C" bool WinKeyNavMenu()
{
  if (!WinMenuKey(SC_GUI) || !MenuKeyStart())
    return false;

  const auto old_x=ms.pos.x,old_y=ms.pos.y;
  int64_t x=0,y=0;
  winmgr.show_menu=true;
  MenuSelect(nullptr);
  ms.pos.x=ms.pos.y=0;
  while (WinMenuKey(SC_GUI)) {
    const auto key_cnt=kbd.cnt;
    const auto key=WinMenuArrow();
    while (key && WinMenuKey(key) && kbd.cnt==key_cnt)
      WinMgrSleepCpp(true);
    if (key==SC_CURSOR_LEFT || key==SC_CURSOR_RIGHT) {
      x=MenuKeyMove(x,key);
      y=0;
    } else if (key==SC_CURSOR_UP)
      y-=FONT_HEIGHT;
    else if (key==SC_CURSOR_DOWN)
      y+=FONT_HEIGHT;
    ms.pos.x=x=x<0 ? 0 : x>=GR_WIDTH ? GR_WIDTH-1 : x;
    ms.pos.y=y=y<0 ? 0 : y>=GR_HEIGHT ? GR_HEIGHT-1 : y;
    WinMgrSleepCpp(true);
    if (!MenuSelection())
      ms.pos.y=y=0;
  }
  MenuSend(sys_focus_task);
  winmgr.show_menu=false;
  ms.pos.x=old_x;
  ms.pos.y=old_y;
  return true;
}

static void WinMouseNavMenu()
{
  while (ms.lb)
    WinMgrSleepCpp(true);
  MenuSend(sys_focus_task);
  winmgr.show_menu = false;
  old_ms.lb = false;
}

static bool WinGrabScroll(CTask *task)
{
  if (!(kbd.scan_code & SCF_CTRL) ||
      !WinInputAllowed(task, WIF_SELF_GRAB_SCROLL,
                       WIF_FOCUS_TASK_GRAB_SCROLL)) {
    winmgr.grab_scroll = false;
    return false;
  }
  const auto num = task->task_num;
  winmgr.grab_scroll_closed = false;
  winmgr.grab_scroll = true;
  while ((kbd.scan_code & SCF_CTRL) && WinTaskLive(task, num) &&
         (!ac.task || !WinInside(ms.pos.x, ms.pos.y, ac.task, FONT_WIDTH))) {
    if (ms.lb) {
      winmgr.grab_scroll_closed = true;
      const auto x = uint64_t(ms.pos.x) - task->scroll_x;
      const auto y = uint64_t(ms.pos.y) - task->scroll_y;
      const auto z = uint64_t(ms.pos.z) - task->scroll_z;
      while (ms.lb && (kbd.scan_code & SCF_CTRL) && WinTaskLive(task, num)) {
        task->scroll_x = (ms.pos.x - x) & ~7ULL;
        task->scroll_y = (ms.pos.y - y) & ~7ULL;
        task->scroll_z = ms.pos.z - z;
        WinMgrSleepCpp(true);
      }
      winmgr.grab_scroll_closed = false;
    } else if (ms.rb) {
      task->scroll_x = task->scroll_y = task->scroll_z = 0;
      WinMgrSleepCpp(true);
    } else
      WinMgrSleepCpp();
  }
  winmgr.grab_scroll = false;
  return true;
}

extern "C" CDoc *WinCursorPosSetCpp(CTask *task,int64_t msx,int64_t msy,
                                   bool set_cursor)
{
  if (!task)
    task=CurrentTask();
  if (!::WinInside(msx,msy,task,0))
    return nullptr;
  auto *doc=DocDisplayCpp(task);
  if (doc && (doc->flags&DOCF_DONT_SHOW))
    doc=nullptr;
  else if (doc && set_cursor) {
    CDocLock lock(*doc);
    if (doc->doc_signature!=DOC_SIGNATURE_VAL)
      doc=nullptr;
    else {
      const auto x0=doc->line_start_col,y0=doc->top_line_num;
      DocRecalc(*doc,RECALCF_HAS_CURSOR);
      doc->x=int64_t(uint64_t(msx)-task->pix_left-task->scroll_x)/FONT_WIDTH+x0;
      doc->y=int64_t(uint64_t(msy)-task->pix_top-task->scroll_y)/FONT_HEIGHT+y0;
      DocRecalc(*doc,RECALCt_FIND_CURSOR);
      task->scroll_x=task->scroll_y=task->scroll_z=0;
    }
  }
  WinToTopCpp(task,true);
  return doc;
}

static CDoc *win_release_doc;
// Serialize the saved document with DocDel and task heap teardown.
static uint64_t win_doc_release_flags;

void WinDocReleaseForget(CDoc *doc, CTask *mem_task)
{
  CMemLock lock(win_doc_release_flags);
  auto *saved = win_release_doc;
  if (saved && (saved == doc || (mem_task && saved->mem_task == mem_task)))
    win_release_doc = nullptr;
}

static bool WinDocPress(CTask *task, bool left)
{
  const bool down = left ? ms.lb : ms.rb;
  auto &old = left ? old_ms.lb : old_ms.rb;
  if (!down || old ||
      !WinInputAllowed(task, left ? WIF_SELF_MS_L : WIF_SELF_MS_R,
                       left ? WIF_FOCUS_TASK_MS_L : WIF_FOCUS_TASK_MS_R))
    return false;
  auto *doc = WinCursorPosSetCpp(task, ms.pos.x, ms.pos.y, true);
  if (!doc)
    return false;
  if (left) {
    CDocLock lock(*doc);
    auto *entry = doc->cur_entry;
    if (doc->doc_signature == DOC_SIGNATURE_VAL && entry != &doc->head &&
        (entry->de_flags & DOCEF_HAS_BORDER))
      entry->de_flags |= DOCEF_SOLID_BORDER;
  }
  old = true;
  return true;
}

static bool WinDocReleaseKey(bool single, bool left, int64_t &key)
{
  CMemLock lock(win_doc_release_flags);
  auto *doc = win_release_doc;
  if (single && doc &&
      __atomic_load_n(&doc->doc_signature, __ATOMIC_ACQUIRE) ==
          DOC_SIGNATURE_VAL) {
    if (!DocTryLock(*doc) &&
        __atomic_load_n(&doc->owning_task, __ATOMIC_ACQUIRE) != CurrentTask())
      return false;
    auto *entry = doc->cur_entry;
    if (entry != &doc->head) {
      if (left && (entry->de_flags & DOCEF_HAS_BORDER))
        entry->de_flags &= ~DOCEF_SOLID_BORDER;
      const auto actions = left ? DOCEF_TREE | DOCEF_LST | DOCEF_LINK |
                                      DOCEF_CHECK_COLLAPSABLE | DOCEF_LEFT_CB |
                                      DOCEF_LEFT_MACRO | DOCEF_LEFT_EXP
                                : DOCEF_LINK | DOCEF_RIGHT_CB |
                                      DOCEF_RIGHT_MACRO | DOCEF_RIGHT_EXP;
      if (entry->de_flags & actions)
        key = left ? ' ' : '\n';
    }
    DocUnlock(*doc);
  }
  win_release_doc = nullptr;
  return true;
}

static bool WinDocRelease(CTask *task, bool left)
{
  auto &down = left ? ms.lb : ms.rb;
  auto &old = left ? old_ms.lb : old_ms.rb;
  if (!old || down ||
      !WinInputAllowed(task, left ? WIF_SELF_MS_L : WIF_SELF_MS_R,
                       left ? WIF_FOCUS_TASK_MS_L : WIF_FOCUS_TASK_MS_R) ||
      !WinInside(ms.pos.x, ms.pos.y, task, 0))
    return false;
  const auto num = task->task_num;
  bool pending = false;
  {
    CMemLock lock(win_doc_release_flags);
    auto *doc = DocDisplayCpp(task);
    if (doc && !(doc->flags & DOCF_DONT_SHOW) &&
        (!doc->mem_task ||
         __atomic_load_n(&doc->mem_task->task_signature, __ATOMIC_ACQUIRE) ==
             TASK_SIGNATURE_VAL)) {
      win_release_doc = doc;
      pending = true;
    }
  }
  WinToTopCpp(task, true);
  if (!pending)
    return false;
  int64_t msg_code, key = 0;
  do
    msg_code = WinMgrSleepCpp();
  while (WinTaskLive(task, num) &&
         (down || (left ? ms.left_dbl_time : ms.right_dbl_time)));
  const bool single = msg_code == (left ? MSG_MS_L_UP : MSG_MS_R_UP);
  while (!WinDocReleaseKey(single && WinTaskLive(task, num), left, key))
    _YIELD();
  if (WinTaskLive(task, num)) {
    if (msg_code == (left ? MSG_MS_L_D_UP : MSG_MS_R_D_UP))
      key = left ? CH_ESC : CH_SHIFT_ESC;
    if (key)
      TaskMsgCpp(task, nullptr, MSG_KEY_DOWN, key, 0, 0);
  }
  old = false;
  return true;
}

static void WinCtrlClick(CCtrl *c,int64_t origin_x,int64_t origin_y,
                         bool left,bool down)
{
  auto function = left ? c->left_click : c->right_click;
  if (!function)
    return;
  int64_t x = uint64_t(ms.pos.x) - origin_x;
  int64_t y = uint64_t(ms.pos.y) - origin_y;
  CallHolyC4(function, reinterpret_cast<uintptr_t>(c), x, y, down);
}

static bool WinCtrlButton(CTask *task, bool left)
{
  auto &down = left ? ms.lb : ms.rb;
  auto &old = left ? old_ms.lb : old_ms.rb;
  if (down == old)
    return false;
  auto *c = WinCtrlAt(task, ms.pos.x, ms.pos.y);
  if (!c)
    return false;
  int64_t x = task->pix_left, y = task->pix_top;
  if (c->flags & CTRLF_BORDER) {
    x = uint64_t(x) - FONT_WIDTH;
    y = uint64_t(y) - FONT_HEIGHT;
  }
  if (down &&
      (c->flags & (left ? CTRLF_CAPTURE_LEFT_MS : CTRLF_CAPTURE_RIGHT_MS))) {
    const auto num = task->task_num;
    while (down) {
      WinCtrlClick(c, x, y, left, true);
      WinMgrSleepCpp();
      // A callback can unlink its own control or close the window.
      if (!WinTaskLive(task, num))
        break;
      auto *head = CtrlHead(task);
      auto *entry = task->next_ctrl;
      while (entry != head && entry != c)
        entry = entry->next;
      if (entry != c)
        break;
      if (!down) {
        WinCtrlClick(c, x, y, left, false);
        break;
      }
    }
    old = false;
  } else {
    const bool pressed = down;
    WinCtrlClick(c, x, y, left, pressed);
    old = pressed;
  }
  return true;
}

static bool WinCtrlMouse(CTask *task)
{
  static int64_t wheel_z;
  if (!WinInputAllowed(task, WIF_SELF_CTRLS, WIF_FOCUS_TASK_CTRLS))
    return false;
  if (WinCtrlButton(task, true) || WinCtrlButton(task, false))
    return true;
  if (!ms.has_wheel || wheel_z == ms.pos.z)
    return false;
  if (task == sys_focus_task) {
    auto *head = CtrlHead(task);
    for (auto *c = task->next_ctrl; c != head; c = c->next)
      if (c->wheel_chg) {
        CallHolyC2(c->wheel_chg, reinterpret_cast<uintptr_t>(c),
                   uint64_t(ms.pos.z) - wheel_z);
        wheel_z = ms.pos.z;
        return true;
      }
    wheel_z = ms.pos.z;
  } else if (!sys_focus_task)
    wheel_z = ms.pos.z;
  return false;
}

static bool WinBorderButton(CTask *task)
{
  if (!old_ms.lb || ms.lb || ms.pos_text.y != task->win_top - 1 ||
      !WinInputAllowed(task, WIF_SELF_BORDER, WIF_FOCUS_TASK_BORDER))
    return false;
  const auto x = ms.pos_text.x;
  if (uint64_t(x) - task->win_left < 4)
    TaskMsgCpp(task, nullptr, MSG_KEY_DOWN, CH_CTRLM, 0x43200000432, 0);
  else if (uint64_t(task->win_right) - x < 3) {
    if (DocPutCpp(task))
      TaskMsgCpp(task, nullptr, MSG_KEY_DOWN, CH_SHIFT_ESC, 0, 0);
    else
      KillTask(task, false);
  } else
    return false;
  old_ms.lb = false;
  return true;
}

static void WinBorderMouse(CTask *task)
{
  if (!ms.lb || old_ms.lb ||
      !WinInputAllowed(task, WIF_SELF_BORDER, WIF_FOCUS_TASK_BORDER))
    return;
  const auto x = ms.pos_text.x, y = ms.pos_text.y;
  const auto num = task->task_num;
  const bool right = task->win_right == x - 1,
             bottom = task->win_bottom == y - 1;
  if (task->win_top == y + 1 && task->win_left - 1 <= x &&
      x <= task->win_right + 1) {
    if (uint64_t(x) - task->win_left < 4 || uint64_t(task->win_right) - x < 3) {
      old_ms.lb = true;
      return;
    }
    const auto offset = uint64_t(x) - task->win_left;
    WinToTopCpp(task, true);
    while (ms.lb && WinTaskLive(task, num)) {
      const auto left = ms.pos_text.x - offset;
      WinHorzCpp(left, left + task->win_width - 1, task);
      WinVertCpp(ms.pos_text.y + 1, uint64_t(ms.pos_text.y) + task->win_height,
                 task);
      WinMgrSleepCpp();
    }
  } else if (task->win_left == x + 1 && task->win_top - 1 <= y &&
             y <= task->win_bottom + 1) {
    const auto offset = uint64_t(y) - task->win_top;
    WinToTopCpp(task, true);
    while (ms.lb && WinTaskLive(task, num)) {
      WinHorzCpp(ms.pos_text.x + 1, uint64_t(ms.pos_text.x) + task->win_width,
                 task);
      const auto top = ms.pos_text.y - offset;
      WinVertCpp(top, top + task->win_height - 1, task);
      WinMgrSleepCpp();
    }
  } else if ((right && bottom) ||
             (bottom && task->win_left <= x && x <= task->win_right) ||
             (right && task->win_top <= y && y <= task->win_bottom)) {
    WinToTopCpp(task, true);
    while (ms.lb && WinTaskLive(task, num)) {
      if (right)
        WinHorzCpp(task->win_left, ms.pos_text.x - 1, task);
      if (bottom)
        WinVertCpp(task->win_top, ms.pos_text.y - 1, task);
      WinMgrSleepCpp();
    }
  } else
    return;
  old_ms.lb = false;
}

extern "C" void WinMgrTaskEntry();

static void WinScrnCast()
{
  auto *alias = scrncast.dc2_alias;
  auto *dc = scrncast.dc;
  if (!__atomic_load_n(&scrncast.record, __ATOMIC_ACQUIRE) ||
      scrncast.just_audio) {
    if (dc) {
      DCDelCpp(dc);
      scrncast.dc = nullptr;
    }
    return;
  }
  if (!alias || !scrncast.print_fmt)
    return;
  const auto time=tSCpp();
  const size_t size = size_t(alias->width_internal) * alias->height;
  auto *frame = dc ? DCDiffCpp(dc, alias) : DCCopyCpp(alias, CurrentTask());
  if (!frame)
    return;
  // A snapshot owns the pixels copied from the live screen alias.
  frame->flags &= ~DCF_ALIAS;
  frame->alias = nullptr;
  frame->cdt = scrncast.t0_now + ScrnCastCDateDelta(time,scrncast.t0_tS);
  uint64_t args[] = {frame->cdt};
  auto *name = MStrPrintCpp(scrncast.print_fmt, 1, args);
  bool saved = name && GRWriteFile(name, frame, DCSF_COMPRESSED);
  Free(name);
  if (!saved) {
    DCDelCpp(frame);
    return;
  }
  if (dc) {
    DCDelCpp(frame);
    MemCpy(dc->body, alias->body, size);
  } else
    scrncast.dc = frame;
}

extern "C" void WinCalcIdles()
{
  auto *t = winmgr.t;
  const auto calc_idle_time = tSCpp();
  t->calc_idle_delta_time = F64AddBits(calc_idle_time, t->last_calc_idle_time ^ (1ull << 63));
  constexpr auto interval = std::bit_cast<uint64_t>(25 * WIN_HUNDREDTH);
  if (F64CompareBits(t->calc_idle_delta_time, interval) <= 0)
    return;

  int64_t idle_pt_hits[MP_PROCESSORS_NUM];
  const auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  const auto total_jiffies = cpu_structs[0].total_jiffies;
  for (int64_t i = 0; i < mp_cnt; ++i)
    idle_pt_hits[i] = __atomic_load_n(&cpu_structs[i].idle_pt_hits, __ATOMIC_RELAXED);
  SetRFlags(flags);

  const auto total_jiffies_delta = total_jiffies - t->last_total_jiffies;
  for (int64_t i = 0; i < mp_cnt; ++i) {
    constexpr auto lo = std::bit_cast<uint64_t>(WIN_HUNDREDTH);
    constexpr auto hi = std::bit_cast<uint64_t>(99 * WIN_HUNDREDTH);
    auto factor = lo;
    const auto k = idle_pt_hits[i] - t->last_idle_pt_hits[i];
    if (total_jiffies_delta && k >= 0) {
      factor = F64DivBits(F64FromI64(k), F64FromI64(total_jiffies_delta));
      if (F64CompareBits(factor, lo) < 0)
        factor = lo;
      else if (F64CompareBits(factor, hi) > 0)
        factor = hi;
    }
    MemCpy(&cpu_structs[i].idle_factor, &factor, sizeof(factor));
    t->last_idle_pt_hits[i] = idle_pt_hits[i];
  }
  t->last_total_jiffies = total_jiffies;
  t->last_calc_idle_time = calc_idle_time;
  ++t->calc_idle_cnt;
}

static void WinMgrInput(CTask *task)
{
  const bool has_border = !(task->display_flags & DISPLAYF_NO_BORDER);
  winmgr.show_menu = false;
  MenuSelect(nullptr);
  if (WinMenuAllowed()) {
    if (WinKeyNavMenu())
      return;
    if (task == sys_winmgr_task && ms.pos.y >= 0 && ms.pos.y < FONT_HEIGHT &&
        ms_hard.installed) {
      winmgr.show_menu = true;
      if (ms.lb && !old_ms.lb) {
        WinMouseNavMenu();
        return;
      }
    }
  }
  if (WinGrabScroll(task) || WinCtrlMouse(task) || task == sys_winmgr_task)
    return;
  if (WinDocPress(task, true) || WinDocPress(task, false))
    return;
  if (has_border && WinBorderButton(task))
    return;
  if (WinDocRelease(task, true) || WinDocRelease(task, false))
    return;
  if (has_border)
    WinBorderMouse(task);
}

extern "C" int64_t WinMgrSleepCpp(uint8_t flush_msgs)
{
  TimeCal();
  constexpr auto one = std::bit_cast<uint64_t>(1.0);
  constexpr auto hundredth = std::bit_cast<uint64_t>(WIN_HUNDREDTH);
  constexpr uint64_t sign = uint64_t{1} << 63;
  auto time = tSCpp();
  auto delta = F64AddBits(time, winmgr.last_refresh_tS ^ sign);
  winmgr.last_refresh_tS = time;
  if (!(delta & sign) && delta > hundredth)
    winmgr.fps = delta < one ? F64DivBits(one, delta) : one;
  else
    winmgr.fps = std::bit_cast<uint64_t>(99.0);

  WinCalcIdles();

  int64_t msg_code = MSG_NULL;
  if (flush_msgs)
    FifoFlush(*kbd.scan_code_fifo);
  else if (TaskValidateCpp(sys_focus_task)) {
    KbdMsgsQue();
    msg_code = WinQueueMouseMsgs();
  } else {
    WinRefocusCpp(sys_focus_task);
    if (!TaskValidateCpp(sys_focus_task))
      FifoFlush(*kbd.scan_code_fifo);
  }
  if (auto *task = sys_focus_task)
    __atomic_fetch_and(&task->task_flags, ~uint32_t{TASKF_HAS_SONG},
                       __ATOMIC_RELAXED);
  WinMsUpdate();
  if (__atomic_fetch_and(&sys_semas[SEMA_JUST_PUMP_MSGS].flags, ~uint64_t{1},
                         __ATOMIC_RELAXED) &
      1)
    return msg_code;
  constexpr auto period=std::bit_cast<uint64_t>(WINMGR_PERIOD);
  constexpr auto lead=std::bit_cast<uint64_t>(WINMGR_PERIOD/8);
  const auto next=F64AddBits(tSCpp(),lead);
  while (F64CompareBits(winmgr.ideal_refresh_tS,next)<0)
    winmgr.ideal_refresh_tS=F64AddBits(winmgr.ideal_refresh_tS,period);
  const auto delay=F64SubBits(winmgr.ideal_refresh_tS,tSCpp());
  const auto timeout=__atomic_load_n(&cnts.jiffies,__ATOMIC_RELAXED)+
      F64ToI64(F64MulBits(delay,F64FromI64(JIFFY_FREQ)),0x0C00);
  auto &refresh = sys_semas[SEMA_REFRESH_IN_PROGRESS].flags;
  __atomic_fetch_or(&refresh, 1, __ATOMIC_RELAXED);
  if (!GrUpdateScrn())
    RethrowHolyC();
  __atomic_fetch_and(&refresh, ~uint64_t{1}, __ATOMIC_RELAXED);
  WinScrnCast();
  if (auto *task = sys_focus_task;
      task && !(__atomic_load_n(&task->task_flags, __ATOMIC_RELAXED) &
                TASKF_HAS_SONG)) {
    Free(music.cur_song);
    music.cur_song = nullptr;
  }
  if (music.cur_song) {
    if (!music.cur_song_task)
      music.cur_song_task =
          SpawnCpp(reinterpret_cast<uintptr_t>(CurSongTaskHC), nullptr, "Song",
                   -1, nullptr, 0, JOBF_ADD_TO_QUE);
  } else if (music.cur_song_task) {
    KillTask(music.cur_song_task);
    music.cur_song_task = nullptr;
  }
  __atomic_fetch_add(WinMgrUpdates(), 1, __ATOMIC_RELAXED);
  if (ms_hard.install_attempts)
    KbdMsHndlr(false,true);
  SleepUntilCpp(timeout);
  return msg_code;
}

static bool WinTaskDerivedValsUpdate()
{
  auto *mgr = sys_winmgr_task;
  auto *task = mgr->last_task;
  auto flags = GetRFlags();
  do {
    asm volatile("cli" : : : "memory");
    if (!TaskValidateCpp(task)) {
      SetRFlags(flags);
      return false;
    }
    TaskDerivedValsUpdateCpp(task, false);
    task = task->last_task;
    SetRFlags(flags);
  } while (task != mgr);
  TaskDerivedValsUpdateCpp(mgr, false);
  return true;
}

extern "C" [[noreturn]] void WinMgrLoopCpp()
{
  for (;;) {
    if (SYS_RUN_LEVEL & RLF_ADAM_SERVER)
      TaskKillDying();
    WinMgrSleepCpp();
    if (!WinTaskDerivedValsUpdate())
      continue;
    if (auto *task = WinTaskAt(ms.pos.x, ms.pos.y))
      WinMgrInput(task);
  }
}

extern "C" bool WinMgrTaskInitCpp()
{
  auto *task = CurrentTask();
  WinHorzCpp(0, TEXT_COLS - 1, task);
  WinVertCpp(0, GrTextRows() - 1, task);
  task->display_flags |= DISPLAYF_NO_BORDER | DISPLAYF_SHOW;
  gr.dc->win_task = task;
  task->win_inhibit &= ~WIF_SELF_CTRLS;
  if (!GrSetUpTables())
    return false;
  scrncast.dc2_alias = DCAliasCpp(gr.dc2, task);
  if (!scrncast.dc2_alias)
    return false;
  WinZBufUpdateCpp();
  __atomic_fetch_or(&SYS_RUN_LEVEL, RLF_WINMGR, __ATOMIC_RELEASE);
  return true;
}

extern "C" void WinMgrCatchCpp()
{
  BeepCpp(62, false);
  {
    CMemLock lock(win_doc_release_flags);
    win_release_doc = nullptr;
  }
  if (ms_hard.install_attempts)
    KbdMsHndlr(false, true);
  CurrentTask()->catch_except = true;
}

bool WinMgrInit()
{
  sys_winmgr_task =
      SpawnCpp(reinterpret_cast<uintptr_t>(WinMgrTaskEntry), nullptr,
               "Window Mgr", -1, adam_task, 0, JOBF_ADD_TO_QUE);
  while (!(__atomic_load_n(&SYS_RUN_LEVEL, __ATOMIC_ACQUIRE) & RLF_WINMGR)) {
    if (!TaskValidateCpp(sys_winmgr_task)) {
      sys_winmgr_task = nullptr;
      return false;
    }
    _YIELD();
  }
  return true;
}
