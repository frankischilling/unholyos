#include "DolDoc/DolDoc.hpp"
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

static struct
{
  CTask *focus;
  CMenu *menu;
} win_menu;

static void WinMgrSleep(bool keyboard_menu=false);

static CCtrl *WinCtrlAt(CTask *task, int64_t x, int64_t y)
{
  auto *head = CtrlHead(task);
  for (auto *c = task->next_ctrl; c != head; c = c->next)
    if (CtrlInsideCpp(c, x, y))
      return c;
  return nullptr;
}

int64_t WinQueIPMsgs(bool que)
{
  static CD3I64 single_ms;
  auto *task = sys_focus_task;
  if (winmgr.grab_scroll || !TaskValidateCpp(task))
    return MSG_NULL;
  bool moved =
      old_ms.presnap.x != ms.presnap.x || old_ms.presnap.y != ms.presnap.y;
  if (que && !(task->win_inhibit & WIF_FOCUS_TASK_CTRLS) &&
      WinCtrlAt(task, ms.pos.x, ms.pos.y))
    que = false;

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

static bool WinInside(const CTask &task, int64_t x, int64_t y)
{
  return task.pix_left <= x && x <= task.pix_right && task.pix_top <= y &&
         y <= task.pix_bottom;
}

static CTask *WinTaskAt(int64_t x, int64_t y)
{
  for (auto *task = sys_winmgr_task->last_task; task != sys_winmgr_task;
       task = task->last_task) {
    if (!TaskValidateCpp(task))
      break;
    if (!(task->display_flags & DISPLAYF_SHOW))
      continue;
    int64_t border = !(task->display_flags & DISPLAYF_NO_BORDER);
    auto col = x >> 3, row = y >> 3;
    if (col + border >= task->win_left && col - border <= task->win_right &&
        row + border >= task->win_top && row - border <= task->win_bottom)
      return task;
  }
  return nullptr;
}

enum class CWinBorderDrag : uint8_t
{
  Top,
  Left,
  BottomRight,
  Bottom,
  Right,
};

static struct
{
  CTask *task;
  int64_t task_num, offset;
  CWinBorderDrag mode;
} win_border;

static struct
{
  CTask *task;
  CCtrl *ctrl;
  int64_t task_num,origin_x,origin_y;
  bool left;
} win_ctrl;

bool WinCtrlsCaptured()
{
  return win_ctrl.ctrl != nullptr;
}

static bool WinMenuBar()
{
  return ms_hard.installed && 0 <= ms.pos.y && ms.pos.y < FONT_HEIGHT &&
         !WinTaskAt(ms.pos.x, ms.pos.y);
}

static bool WinMenuKey(uint8_t key)
{
  return kbd.down_bitmap[key / 32] & (1U << (key % 32));
}

static CMenu *WinMenuCurrent()
{
  auto *focus = sys_focus_task;
  if (!TaskValidateCpp(focus) || (focus->win_inhibit & WIF_FOCUS_TASK_MENU))
    return nullptr;
  auto *owner = MenuTask();
  return owner ? owner->cur_menu : nullptr;
}

static bool WinMenuInput()
{
  if (win_menu.menu)
    return true;
  if (winmgr.grab_scroll || win_ctrl.ctrl || win_border.task || !sys_winmgr_task)
    return false;
  if (!(ms.lb && !ms_last.lb && WinMenuBar()))
    return false;
  auto *menu = WinMenuCurrent();
  if (!menu)
    return false;
  win_menu = {sys_focus_task,menu};
  sys_cur_submenu_entry = nullptr;
  return true;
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

static bool WinKeyNavMenu()
{
  if (!WinMenuKey(SC_GUI) || win_menu.menu || winmgr.grab_scroll ||
      win_ctrl.ctrl || win_border.task)
    return false;
  auto *menu=WinMenuCurrent();
  if (!menu)
    return false;
  auto *focus=sys_focus_task;
  auto same_menu=[&] { return focus==sys_focus_task && menu==WinMenuCurrent(); };

  const auto old_x=ms.pos.x,old_y=ms.pos.y;
  int64_t x=0,y=0;
  bool valid=true;
  winmgr.show_menu=true;
  sys_cur_submenu_entry=nullptr;
  ms.pos.x=ms.pos.y=0;
  while (valid && WinMenuKey(SC_GUI)) {
    const auto key_cnt=kbd.cnt;
    const auto key=WinMenuArrow();
    while (key && WinMenuKey(key) && kbd.cnt==key_cnt) {
      WinMgrSleep(true);
      if (!(valid=same_menu()))
        break;
    }
    if (!valid)
      break;
    if (key==SC_CURSOR_LEFT || key==SC_CURSOR_RIGHT) {
      int64_t left=0;
      for (auto *entry=menu->sub;entry;entry=entry->next) {
        const auto right=left+FONT_WIDTH*MenuEntryWidth(entry);
        if (key==SC_CURSOR_LEFT && right==x) {
          x=left;
          break;
        }
        if (key==SC_CURSOR_RIGHT && left==x) {
          if (entry->next)
            x=right;
          break;
        }
        left=right;
      }
      y=0;
    } else if (key==SC_CURSOR_UP)
      y-=FONT_HEIGHT;
    else if (key==SC_CURSOR_DOWN)
      y+=FONT_HEIGHT;
    ms.pos.x=x=x<0 ? 0 : x>=GR_WIDTH ? GR_WIDTH-1 : x;
    ms.pos.y=y=y<0 ? 0 : y>=GR_HEIGHT ? GR_HEIGHT-1 : y;
    WinMgrSleep(true);
    valid=same_menu();
    if (!sys_cur_submenu_entry)
      ms.pos.y=y=0;
  }
  if (valid)
    MenuSend(focus,menu);
  winmgr.show_menu=false;
  sys_cur_submenu_entry=nullptr;
  ms.pos.x=old_x;
  ms.pos.y=old_y;
  return true;
}

static void WinMenuUpdate()
{
  auto *menu = WinMenuCurrent();
  if (win_menu.menu) {
    bool valid = win_menu.menu == menu && win_menu.focus == sys_focus_task;
    if (valid) {
      if (ms.lb) {
        winmgr.show_menu = true;
        return;
      }
    }
    if (valid)
      MenuSend(win_menu.focus, menu);
    win_menu = {};
    sys_cur_submenu_entry = nullptr;
  }
  winmgr.show_menu = menu && WinMenuBar() && !winmgr.grab_scroll;
}

static CTask *grab_task;
static int64_t grab_task_num;
static CD3I64 grab_origin;

static bool WinGrabScrollInput()
{
  bool ctrl = kbd.scan_code & SCF_CTRL;
  auto *pane = ac.task;
  // The pane stops the outer grab loop. A held left drag keeps its window.
  bool inside_pane = ctrl && (!winmgr.grab_scroll_closed || !ms.lb) && pane &&
                     ::WinInside(ms.pos.x, ms.pos.y, pane, FONT_WIDTH);
  if (grab_task && (!ctrl || inside_pane || !TaskValidateCpp(grab_task) ||
                    grab_task->task_num != grab_task_num)) {
    grab_task = nullptr;
    winmgr.grab_scroll = winmgr.grab_scroll_closed = false;
  }
  if (!ctrl || inside_pane || win_ctrl.ctrl || win_border.task || !sys_winmgr_task)
    return false;
  if (!grab_task) {
    auto *task = WinTaskAt(ms.pos.x, ms.pos.y);
    auto *focus = sys_focus_task;
    if (!task || (task->win_inhibit & WIF_SELF_GRAB_SCROLL) ||
        (TaskValidateCpp(focus) &&
         (focus->win_inhibit & WIF_FOCUS_TASK_GRAB_SCROLL)))
      return false;
    grab_task = task;
    grab_task_num = task->task_num;
    winmgr.grab_scroll_closed = false;
    winmgr.grab_scroll = true;
  }

  if (ms.lb && !winmgr.grab_scroll_closed)
    grab_origin = {int64_t(uint64_t(ms.pos.x) - grab_task->scroll_x),
                   int64_t(uint64_t(ms.pos.y) - grab_task->scroll_y),
                   int64_t(uint64_t(ms.pos.z) - grab_task->scroll_z)};
  winmgr.grab_scroll_closed = ms.lb;
  return ms.lb || ms.rb;
}

static bool WinGrabScroll()
{
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  bool active = (kbd.scan_code & SCF_CTRL) && winmgr.grab_scroll &&
                TaskValidateCpp(grab_task) && grab_task->task_num == grab_task_num;
  if (active) {
    if (ms.lb && winmgr.grab_scroll_closed) {
      grab_task->scroll_x = (uint64_t(ms.pos.x) - grab_origin.x) & ~7ULL;
      grab_task->scroll_y = (uint64_t(ms.pos.y) - grab_origin.y) & ~7ULL;
      grab_task->scroll_z = uint64_t(ms.pos.z) - grab_origin.z;
    } else if (!ms.lb && ms.rb)
      grab_task->scroll_x = grab_task->scroll_y = grab_task->scroll_z = 0;
  }
  SetRFlags(flags);
  return active;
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

struct CWinDocMouse
{
  bool was_down;
  bool retry_press;
};

static struct
{
  CTask *task;
  CDoc *doc;
  int64_t task_num, msg_code;
  bool left;
} win_doc_release;

// Serialize the saved document with DocDel and task heap teardown.
static uint64_t win_doc_release_flags;

void WinDocReleaseForget(CDoc *doc,CTask *mem_task)
{
  CMemLock lock(win_doc_release_flags);
  auto *saved=win_doc_release.doc;
  if (saved && (saved==doc || (mem_task && saved->mem_task==mem_task)))
    win_doc_release.doc=nullptr;
}

static void WinDocReleaseStart(CTask *task,bool left)
{
  CMemLock lock(win_doc_release_flags);
  auto *doc=DocDisplayCpp(task);
  if (doc && !(doc->flags&DOCF_DONT_SHOW) &&
      (!doc->mem_task || __atomic_load_n(&doc->mem_task->task_signature,
                                        __ATOMIC_ACQUIRE)==TASK_SIGNATURE_VAL))
    win_doc_release={task,doc,task->task_num,MSG_NULL,left};
}

static void WinDocMouse(bool left, CWinDocMouse &button)
{
  const bool down = left ? ms.lb : ms.rb;
  const bool changed = down != button.was_down || (down && button.retry_press);
  button = {down,false};
  if (!changed)
    return;

  const auto x = ms.pos.x, y = ms.pos.y;
  auto *task = WinTaskAt(x, y);
  const auto inhibit = left ? WIF_SELF_MS_L : WIF_SELF_MS_R;
  const auto focus_inhibit = left ? WIF_FOCUS_TASK_MS_L : WIF_FOCUS_TASK_MS_R;
  if (!task || !WinInside(*task, x, y) || (task->win_inhibit & inhibit) ||
      (TaskValidateCpp(sys_focus_task) &&
       (sys_focus_task->win_inhibit & focus_inhibit)))
    return;

  if (!down) {
    WinDocReleaseStart(task,left);
    WinToTopCpp(task,true);
    return;
  }

  if (auto *doc=DocDisplayCpp(task); doc && !DocCanLock(*doc)) {
    button.retry_press=true;
    return;
  }
  auto *doc=WinCursorPosSetCpp(task,x,y,true);
  if (!doc) {
    button.retry_press=true;
    return;
  }
  if (!left)
    return;
  CDocLock lock(*doc);
  auto *entry = doc->cur_entry;
  if (entry != &doc->head && (entry->de_flags & DOCEF_HAS_BORDER))
    entry->de_flags |= DOCEF_SOLID_BORDER;
}

static bool WinDocReleaseKey(bool single,bool left,int64_t &key)
{
  CMemLock lock(win_doc_release_flags);
  auto *doc=win_doc_release.doc;
  if (single && doc &&
      __atomic_load_n(&doc->doc_signature,__ATOMIC_ACQUIRE)==DOC_SIGNATURE_VAL) {
    if (!DocTryLock(*doc))
      return false;
    auto *entry=doc->cur_entry;
    if (entry!=&doc->head) {
      if (left && (entry->de_flags&DOCEF_HAS_BORDER))
        entry->de_flags&=~DOCEF_SOLID_BORDER;
      const auto actions=left ? DOCEF_TREE | DOCEF_LST | DOCEF_LINK |
          DOCEF_CHECK_COLLAPSABLE | DOCEF_LEFT_CB | DOCEF_LEFT_MACRO |
          DOCEF_LEFT_EXP : DOCEF_LINK | DOCEF_RIGHT_CB | DOCEF_RIGHT_MACRO |
          DOCEF_RIGHT_EXP;
      if (entry->de_flags&actions)
        key=left ? ' ' : '\n';
    }
    DocUnlock(*doc);
  }
  win_doc_release.doc=nullptr;
  return true;
}

static void WinDocMouseRelease(int64_t msg_code)
{
  auto &[task,doc,task_num,message,left] = win_doc_release;
  const bool valid=TaskValidateCpp(task) && task->task_num==task_num;
  if (valid && !message) {
    if (left ? ms.lb || ms.left_dbl_time : ms.rb || ms.right_dbl_time)
      return;
    message = msg_code;
  }
  int64_t key=0;
  if (!WinDocReleaseKey(valid && message==(left ? MSG_MS_L_UP : MSG_MS_R_UP),
                        left,key))
    return;
  if (valid && message==(left ? MSG_MS_L_D_UP : MSG_MS_R_D_UP))
    key=left ? CH_ESC : CH_SHIFT_ESC;
  if (key)
    TaskMsgCpp(task,nullptr,MSG_KEY_DOWN,key,0,0);
  task=nullptr;
}

static void WinCtrlClick(CCtrl *c,int64_t origin_x,int64_t origin_y,
                         bool left,bool down)
{
  auto function = left ? c->left_click : c->right_click;
  if (!function)
    return;
  int64_t x = uint64_t(ms.pos.x) - origin_x;
  int64_t y = uint64_t(ms.pos.y) - origin_y;
  uint64_t result;
  CallHolyC4Checked(function, reinterpret_cast<uintptr_t>(c), x, y, down,
                    &result);
}

static bool WinCtrlMouse(bool old_lb, bool old_rb)
{
  if (auto *c = win_ctrl.ctrl) {
    auto *task = win_ctrl.task;
    if (TaskValidateCpp(task) && task->task_num == win_ctrl.task_num) {
      auto *head = CtrlHead(task);
      for (auto *entry = task->next_ctrl; entry != head; entry = entry->next)
        if (entry == c) {
          bool down = win_ctrl.left ? ms.lb : ms.rb;
          WinCtrlClick(c,win_ctrl.origin_x,win_ctrl.origin_y,win_ctrl.left,down);
          if (down)
            return true;
          break;
        }
    }
    win_ctrl.ctrl = nullptr;
    return true;
  }

  static int64_t wheel_z;
  auto *task = WinTaskAt(ms.pos.x, ms.pos.y);
  if (!task)
    task = sys_winmgr_task;
  auto *focus = sys_focus_task;
  if (!TaskValidateCpp(focus))
    wheel_z = ms.pos.z;
  if (!task || (task->win_inhibit & WIF_SELF_CTRLS) ||
      (TaskValidateCpp(focus) && (focus->win_inhibit & WIF_FOCUS_TASK_CTRLS)))
    return false;

  bool left = ms.lb != old_lb;
  if (left || ms.rb != old_rb) {
    if (auto *c = WinCtrlAt(task, ms.pos.x, ms.pos.y)) {
      int64_t x=task->pix_left,y=task->pix_top;
      if (c->flags & CTRLF_BORDER) {
        x=uint64_t(x)-FONT_WIDTH;
        y=uint64_t(y)-FONT_HEIGHT;
      }
      bool down = left ? ms.lb : ms.rb;
      if (down &&
          (c->flags & (left ? CTRLF_CAPTURE_LEFT_MS : CTRLF_CAPTURE_RIGHT_MS)))
        win_ctrl = {task,c,task->task_num,x,y,left};
      WinCtrlClick(c,x,y,left,down);
      return true;
    }
  }
  if (ms.has_wheel && task == focus && wheel_z != ms.pos.z) {
    int64_t delta = uint64_t(ms.pos.z) - wheel_z;
    wheel_z = ms.pos.z;
    auto *head = CtrlHead(task);
    for (auto *c = task->next_ctrl; c != head; c = c->next)
      if (c->wheel_chg) {
        uint64_t result;
        CallHolyC2Checked(c->wheel_chg, reinterpret_cast<uintptr_t>(c), delta,
                          &result);
        return true;
      }
  }
  return false;
}

static void WinBorderMouse(bool was_down)
{
  const auto x = ms.pos_text.x, y = ms.pos_text.y;
  if (auto *task = win_border.task) {
    if (!ms.lb || !TaskValidateCpp(task) ||
        task->task_num != win_border.task_num) {
      win_border = {};
      return;
    }
    switch (win_border.mode) {
    case CWinBorderDrag::Top: {
      int64_t left = uint64_t(x) - win_border.offset;
      WinHorzCpp(left, uint64_t(left) + task->win_width - 1, task);
      WinVertCpp(y + 1, uint64_t(y) + task->win_height, task);
      break;
    }
    case CWinBorderDrag::Left: {
      int64_t top = uint64_t(y) - win_border.offset;
      WinHorzCpp(x + 1, uint64_t(x) + task->win_width, task);
      WinVertCpp(top, uint64_t(top) + task->win_height - 1, task);
      break;
    }
    case CWinBorderDrag::BottomRight:
      WinHorzCpp(task->win_left, x - 1, task);
      WinVertCpp(task->win_top, y - 1, task);
      break;
    case CWinBorderDrag::Bottom:
      WinVertCpp(task->win_top, y - 1, task);
      break;
    case CWinBorderDrag::Right:
      WinHorzCpp(task->win_left, x - 1, task);
      break;
    }
    return;
  }
  if (ms.lb == was_down)
    return;

  auto *task = WinTaskAt(ms.pos.x, ms.pos.y);
  auto *focus = sys_focus_task;
  if (!task || (task->display_flags & DISPLAYF_NO_BORDER) ||
      (task->win_inhibit & WIF_SELF_BORDER) ||
      (TaskValidateCpp(focus) && (focus->win_inhibit & WIF_FOCUS_TASK_BORDER)))
    return;

  bool top = task->win_top == y + 1;
  bool left = task->win_left == x + 1;
  bool bottom = task->win_bottom == y - 1;
  bool right = task->win_right == x - 1;
  bool in_x = task->win_left <= x && x <= task->win_right;
  bool in_y = task->win_top <= y && y <= task->win_bottom;
  bool menu = top && uint64_t(x) - task->win_left < 4;
  bool close = top && uint64_t(task->win_right) - x < 3;
  if (!ms.lb) {
    if (menu)
      TaskMsgCpp(task, nullptr, MSG_KEY_DOWN, '\r', 0x43200000432, 0);
    else if (close) {
      if (DocPutCpp(task))
        TaskMsgCpp(task, nullptr, MSG_KEY_DOWN, CH_SHIFT_ESC, 0, 0);
      else
        KillTask(task, false);
    }
    return;
  }

  CWinBorderDrag mode;
  int64_t offset = 0;
  if (top && x + 1 >= task->win_left && x - 1 <= task->win_right) {
    if (menu || close)
      return;
    mode = CWinBorderDrag::Top;
    offset = uint64_t(x) - task->win_left;
  } else if (left && y + 1 >= task->win_top && y - 1 <= task->win_bottom) {
    mode = CWinBorderDrag::Left;
    offset = uint64_t(y) - task->win_top;
  } else if (bottom && right)
    mode = CWinBorderDrag::BottomRight;
  else if (bottom && in_x)
    mode = CWinBorderDrag::Bottom;
  else if (right && in_y)
    mode = CWinBorderDrag::Right;
  else
    return;

  win_border = {task, task->task_num, offset, mode};
  WinToTopCpp(task, true);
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
  auto dt = F64SubBits(time, scrncast.t0_tS);
  frame->cdt = scrncast.t0_now +
               F64ToI64(F64MulBits(std::bit_cast<uint64_t>(49710.0), dt), 0xC00);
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

static void WinCalcIdles()
{
  auto *t = winmgr.t;
  const auto calc_idle_time = tSCpp();
  t->calc_idle_delta_time = F64AddBits(calc_idle_time, t->last_calc_idle_time ^ (1ull << 63));
  if (F64CompareBits(t->calc_idle_delta_time, std::bit_cast<uint64_t>(0.25)) <= 0)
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
    constexpr auto lo = std::bit_cast<uint64_t>(0.01), hi = std::bit_cast<uint64_t>(0.99);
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

static bool WinMgrInput(int64_t msg_code)
{
  static CWinDocMouse left, right;
  if (!win_doc_release.task) {
    if (WinKeyNavMenu())
      return false;
    if (!WinMenuInput())
      WinGrabScrollInput();
  }
  bool was_down = left.was_down;
  if (win_doc_release.task) {
    left = {ms.lb,false};
    right = {ms.rb,false};
    WinDocMouseRelease(msg_code);
  } else if (win_border.task) {
    left.was_down = ms.lb;
    right.was_down = ms.rb;
    WinBorderMouse(was_down);
  } else if (WinCtrlsCaptured()) {
    WinCtrlMouse(was_down, right.was_down);
    left.was_down = ms.lb;
    right.was_down = ms.rb;
  } else {
    WinMenuUpdate();
    if (!WinGrabScroll() && !win_menu.menu && !winmgr.show_menu) {
      if (WinCtrlMouse(was_down, right.was_down)) {
        left.was_down = ms.lb;
        right.was_down = ms.rb;
      } else {
        WinDocMouse(true, left);
        if (!win_doc_release.task) {
          WinDocMouse(false, right);
          if (!win_doc_release.task)
            WinBorderMouse(was_down);
        }
      }
    }
  }
  return true;
}

static void WinMgrSleep(bool keyboard_menu)
{
  TimeCal();
  constexpr auto one = std::bit_cast<uint64_t>(1.0);
  constexpr auto hundredth = std::bit_cast<uint64_t>(0.01);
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
  const bool flush_msgs = keyboard_menu || win_menu.menu ||
      (winmgr.grab_scroll && (kbd.scan_code & SCF_CTRL) && (ms.lb || ms.rb));
  if (flush_msgs)
    FifoFlush(*kbd.scan_code_fifo);
  else if (TaskValidateCpp(sys_focus_task)) {
    KbdMsgsQue();
    msg_code = WinQueIPMsgs(true);
  } else {
    WinRefocusCpp(sys_focus_task);
    if (!TaskValidateCpp(sys_focus_task))
      FifoFlush(*kbd.scan_code_fifo);
  }
  if (auto *task = sys_focus_task)
    __atomic_fetch_and(&task->task_flags, ~uint32_t{TASKF_HAS_SONG},
                       __ATOMIC_RELAXED);
  WinMsUpdate();
  if (!keyboard_menu && !WinMgrInput(msg_code))
    return;
  if (__atomic_fetch_and(&sys_semas[SEMA_JUST_PUMP_MSGS].flags, ~uint64_t{1},
                         __ATOMIC_RELAXED) &
      1)
    return;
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
  GrUpdateScrn();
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
}

static void WinTaskDerivedValsUpdate()
{
  auto *mgr = sys_winmgr_task;
  auto *task = mgr->last_task;
  auto flags = GetRFlags();
  for (;;) {
    asm volatile("cli" : : : "memory");
    if (!TaskValidateCpp(task)) {
      SetRFlags(flags);
      return;
    }
    TaskDerivedValsUpdateCpp(task, false);
    bool done = task == mgr;
    task = task->last_task;
    SetRFlags(flags);
    if (done)
      return;
  }
}

extern "C" [[noreturn]] void WinMgrTask(int64_t)
{
  scrncast.dc2_alias = DCAliasCpp(gr.dc2, CurrentTask());
  for (;;) {
    WinMgrSleep();
    if (!win_border.task && !WinCtrlsCaptured() && !winmgr.grab_scroll &&
        !win_menu.menu && !win_doc_release.task)
      WinTaskDerivedValsUpdate();
  }
}

bool WinMgrInit()
{
  sys_winmgr_task =
      SpawnCpp(reinterpret_cast<uintptr_t>(WinMgrTaskEntry), nullptr,
               "Window Mgr", 0, adam_task, 0, JOBF_ADD_TO_QUE);
  auto *task = sys_winmgr_task;
  if (!task)
    return false;
  task->win_left = task->win_top = 0;
  task->win_right = TEXT_COLS - 1;
  task->win_bottom = TEXT_ROWS - 1;
  WinDerivedValsUpdate(task);
  task->display_flags |= DISPLAYF_NO_BORDER | DISPLAYF_SHOW;
  task->win_inhibit &= ~WIF_SELF_CTRLS;
  gr.dc->win_task = task;
  WinZBufUpdateCpp();
  SYS_RUN_LEVEL |= RLF_WINMGR;
  return true;
}
