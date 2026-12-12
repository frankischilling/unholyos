#include "KernelB.hpp"

extern "C" {
CKeyDevGlbls keydev;
}

extern "C" void KDInputFilterPutKeyHC(), KDInputFilterPutSHC(),
                KDRawPutKeyHC(), KDRawPutSHC();
extern "C" void CtrlAltCHC(), CtrlAltDHC(), CtrlAltFHC(), CtrlAltMHC(),
                CtrlAltNHC(), CtrlAltTHC(), CtrlAltVHC(), CtrlAltXHC();
extern "C" uint64_t BptSCpp(uint8_t *addr, CTask *task, uint8_t live);

extern "C" void KeyDevRemCpp(CKeyDevEntry *entry)
{
  auto &head = keydev.put_key_head;
  for (auto *next = head.next; next && next != &head; next = next->next)
    if (next == entry) {
      QueRem(*entry);
      Free(entry);
      break;
    }
}

extern "C" CKeyDevEntry *KeyDevAddCpp(uintptr_t put_key, uintptr_t put_s,
                                     int64_t priority, uint8_t key_descs)
{
  auto &head = keydev.put_key_head;
  auto *entry = reinterpret_cast<CKeyDevEntry *>(
      CAlloc(sizeof(CKeyDevEntry), adam_task->data_heap));
  if (!entry)
    return nullptr;
  entry->put_key = put_key;
  entry->put_s = put_s;
  entry->priority = priority;
  entry->flags = key_descs ? KDF_HAS_DESCS : 0;
  auto *previous = head.last;
  while (previous != &head && previous->priority > priority)
    previous = previous->last;
  QueIns(*entry, *previous);
  if (previous != &head && previous->priority == priority) {
    QueRem(*previous);
    Free(previous);
  }
  return entry;
}

void SetKeyDescription(const char *desc, uintptr_t hndlr)
{
  size_t length = StrLen(desc);
  if (length >= sizeof(keydev.desc))
    length = sizeof(keydev.desc) - 1;
  MemCpy(keydev.desc, desc, length);
  keydev.desc[length] = 0;
  keydev.hndlr = hndlr;
}

extern "C" void KeyDescSetCpp(const char *fmt, int64_t argc,
                              const uint64_t *argv, const uintptr_t *frame)
{
  auto *desc = StrPrintJoin(nullptr, fmt, argc, argv);
  if (desc) {
    SetKeyDescription(desc, reinterpret_cast<uintptr_t>(Caller(frame, 0, *CurrentTask())));
    Free(desc);
  }
}

extern "C" void CtrlAltCBSetCpp(uint8_t ch, uintptr_t hndlr, const char *no_shift,
                                const char *shift, uint8_t in_irq)
{
  ch = (ch >= 'a' && ch <= 'z' ? ch - ('a' - 'A') : ch) - 'A';
  if (ch >= 26)
    return;
  auto *heap = adam_task->data_heap;
  auto *normal = no_shift ? StrNew(no_shift, heap) : nullptr;
  auto *shifted = shift ? StrNew(shift, heap) : nullptr;
  if ((no_shift && !normal) || (shift && !shifted)) {
    Free(normal);
    Free(shifted);
    return;
  }
  const auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  auto *old_normal = keydev.ctrl_alt_no_shift_descs[ch];
  auto *old_shift = keydev.ctrl_alt_shift_descs[ch];
  keydev.fp_ctrl_alt_cbs[ch] = hndlr;
  keydev.ctrl_alt_no_shift_descs[ch] = normal;
  keydev.ctrl_alt_shift_descs[ch] = shifted;
  if (in_irq)
    keydev.ctrl_alt_in_irq_flags |= uint64_t{1} << ch;
  else
    keydev.ctrl_alt_in_irq_flags &= ~(uint64_t{1} << ch);
  SetRFlags(flags);
  Free(old_normal);
  Free(old_shift);
}

bool KeyDevInit()
{
  auto *heap = adam_task->data_heap;
  keydev.fp_ctrl_alt_cbs = reinterpret_cast<uintptr_t *>(CAlloc(26 * sizeof(uintptr_t), heap));
  keydev.ctrl_alt_no_shift_descs = reinterpret_cast<char **>(CAlloc(26 * sizeof(char *), heap));
  keydev.ctrl_alt_shift_descs = reinterpret_cast<char **>(CAlloc(26 * sizeof(char *), heap));
  auto &head = keydev.put_key_head;
  QueInit(head.next, head.last);
  if (!keydev.fp_ctrl_alt_cbs || !keydev.ctrl_alt_no_shift_descs ||
      !keydev.ctrl_alt_shift_descs)
    return false;
  CtrlAltCBSetCpp('C', reinterpret_cast<uintptr_t>(CtrlAltCHC),
                  "Cmd /Break Execution", nullptr, true);
  CtrlAltCBSetCpp('D', reinterpret_cast<uintptr_t>(CtrlAltDHC),
                  "Cmd /Enter Debugger", nullptr, true);
  CtrlAltCBSetCpp('F', reinterpret_cast<uintptr_t>(CtrlAltFHC),
                  "Cmd /Toggle Aux Font", nullptr, false);
  CtrlAltCBSetCpp('M', reinterpret_cast<uintptr_t>(CtrlAltMHC),
                  "Cmd /Toggle Mute", nullptr, false);
  CtrlAltCBSetCpp('N', reinterpret_cast<uintptr_t>(CtrlAltNHC),
                  "Cmd /Next Focus Task", nullptr, true);
  CtrlAltCBSetCpp('T', reinterpret_cast<uintptr_t>(CtrlAltTHC),
                  "Cmd /Terminal Window", nullptr, false);
  CtrlAltCBSetCpp('V', reinterpret_cast<uintptr_t>(CtrlAltVHC),
                  "Cmd /VGA Flush", nullptr, true);
  CtrlAltCBSetCpp('X', reinterpret_cast<uintptr_t>(CtrlAltXHC),
                  "Cmd /Kill Focused Task", nullptr, true);
  return KeyDevAddCpp(reinterpret_cast<uintptr_t>(KDInputFilterPutKeyHC),
                     reinterpret_cast<uintptr_t>(KDInputFilterPutSHC), 0x40000000, false) &&
         KeyDevAddCpp(reinterpret_cast<uintptr_t>(KDRawPutKeyHC),
                     reinterpret_cast<uintptr_t>(KDRawPutSHC), 0x60000000, false);
}

// A callback can yield or replace an entry at its own priority.
static const CKeyDevEntry *KeyDevNext(bool first, int64_t priority)
{
  auto &head = keydev.put_key_head;
  for (auto *entry = head.next; entry && entry != &head; entry = entry->next)
    if (first || entry->priority > priority)
      return entry;
  return nullptr;
}

extern "C" void PutS(const char *text)
{
  auto &task = *CurrentTask();
  if (!text || (task.display_flags & DISPLAYF_SILENT))
    return;
  if (!keydev.put_key_head.next) {
    SerialPutS(text);
    return;
  }
  while ((kbd.scan_code & SCF_SCROLL) && sys_focus_task == &task)
    _YIELD();
  for (auto *entry = KeyDevNext(true, 0); entry;) {
    auto priority = entry->priority;
    if (auto put_s = entry->put_s) {
      if (uint8_t(CallHolyC1(put_s, reinterpret_cast<uintptr_t>(text))))
        break;
    } else if (auto put_key = entry->put_key) {
      bool handled = false;
      for (const auto *p = reinterpret_cast<const uint8_t *>(text); *p; p++)
        handled |= uint8_t(CallHolyC2(put_key, *p, 0)) != 0;
      if (handled)
        break;
    }
    entry = KeyDevNext(false, priority);
  }
}

// Although PutKey is U0, HeapRep falls through after PutChars and exposes
// the final handler's RAX or the address of the list head.
extern "C" uint64_t PutKeyCpp(int64_t ch, int64_t sc)
{
  auto &task = *CurrentTask();
  if (!ch && !sc)
    return 0;
  if (task.display_flags & DISPLAYF_SILENT)
    return reinterpret_cast<uintptr_t>(&task.display_flags);
  if ((kbd.scan_code & SCF_SCROLL) && sys_focus_task == &task)
    while (kbd.scan_code & SCF_SCROLL)
      _YIELD();
  for (auto *entry = KeyDevNext(true, 0); entry;) {
    auto priority = entry->priority;
    if (entry->put_key &&
        (!(sc & SCF_KEY_DESC) || (entry->flags & KDF_HAS_DESCS))) {
      const auto result = CallHolyC2(entry->put_key, ch, sc);
      if (result)
        return result;
    }
    entry = KeyDevNext(false, priority);
  }
  return reinterpret_cast<uintptr_t>(&keydev.put_key_head);
}

extern "C" bool KDInputFilterPutKeyCpp(int64_t ch, int64_t sc)
{
  if (!(CurrentTask()->task_flags & TASKF_INPUT_FILTER_TASK))
    return false;
  MsgCpp(MSG_KEY_DOWN, ch, sc, 0);
  return true;
}

extern "C" bool KDInputFilterPutSCpp(const uint8_t *text)
{
  if (!(CurrentTask()->task_flags & TASKF_INPUT_FILTER_TASK))
    return false;
  while (*text)
    MsgCpp(MSG_KEY_DOWN, *text++, 0, 0);
  return true;
}

extern "C" bool KDRawPutSCpp(const char *text)
{
  if (IsRawCpp()) {
    for (auto *p = reinterpret_cast<const uint8_t *>(text); *p; ++p)
      RawPutChar(*p);
  } else {
    auto *task = CurrentTask();
    if (task->task_flags & TASKF_INPUT_FILTER_TASK)
      task = task->parent_task;
    if (task && task->put_doc && task->put_doc->doc_signature == DOC_SIGNATURE_VAL)
      return false;
  }
  SerialPutS(text);
  return true;
}

extern "C" bool KDRawPutKeyCpp(int64_t ch, int64_t)
{
  const char text[]{static_cast<char>(ch), 0};
  if (!IsRawCpp())
    return KDRawPutSCpp(text);
  RawPutChar(ch);
  SerialPutS(text);
  return true;
}

extern "C" uint64_t PutCharsCpp(uint64_t chars)
{
  uint64_t result = 0;
  while (chars) {
    result = PutKeyCpp(chars & 255, 0);
    chars >>= 8;
  }
  return result;
}

void CtrlAltF(int64_t)
{
  auto *font=text.font;
  text.font=text.aux_font;
  text.aux_font=font;
}

extern "C" {
uint64_t sys_ctrl_alt_flags;
}

static void CtrlAltDel(int64_t)
{
  __atomic_fetch_or(&sys_ctrl_alt_flags, 1U << CTRL_ALT_DEL, __ATOMIC_RELAXED);
}

void CtrlAltC(int64_t)
{
  __atomic_fetch_or(&sys_ctrl_alt_flags, 1U << CTRL_ALT_C, __ATOMIC_RELAXED);
}

extern "C" void CtrlAltCCpp(int64_t sc)
{
  CtrlAltC(sc);
}

extern "C" void CtrlAltDCpp(int64_t)
{
  if (IsDbgModeCpp())
    return;
  if (CurrentTask() == CurrentCPU()->idle_task) {
    auto *task = sys_winmgr_task;
    if (task && task->rip)
      BptSCpp(reinterpret_cast<uint8_t *>(task->rip), task, true);
  } else if (keydev.ctrl_alt_ret_addr && *keydev.ctrl_alt_ret_addr)
    BptSCpp(reinterpret_cast<uint8_t *>(*keydev.ctrl_alt_ret_addr), nullptr, true);
}

extern "C" void CtrlAltFCpp(int64_t sc)
{
  CtrlAltF(sc);
}

extern "C" void CtrlAltMCpp(int64_t)
{
  MuteCpp(!IsMuteCpp());
}

extern "C" void CtrlAltNCpp(int64_t)
{
  __atomic_fetch_or(&sys_ctrl_alt_flags, 1U << CTRL_ALT_TAB, __ATOMIC_RELAXED);
}

extern "C" void CtrlAltTCpp(int64_t)
{
  if (SYS_RUN_LEVEL & RLF_DOC)
    UserCpp(nullptr, 0, nullptr);
}

extern "C" void CtrlAltVCpp(int64_t)
{
  VGAFlush();
}

extern "C" void CtrlAltXCpp(int64_t)
{
  __atomic_fetch_or(&sys_ctrl_alt_flags, 1U << CTRL_ALT_X, __ATOMIC_RELAXED);
}

void KbdCtrlAltKey(int64_t sc, bool in_irq)
{
  const auto code = uint8_t(sc);
  if (code == SC_DELETE && !(sc & SCF_SHIFT)) {
    if (in_irq)
      CtrlAltDel(sc);
    return;
  }
  auto ch = code == SC_ESC ? 't' : code == SC_TAB ? 'n' : ScanCode2CharCpp(code);
  if (ch < 'a' || ch > 'z' || !keydev.fp_ctrl_alt_cbs)
    return;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  kbd.last_down_scan_code = sc;
  const auto i = ch - 'a';
  auto fn = keydev.fp_ctrl_alt_cbs[i];
  const bool irq_callback = (keydev.ctrl_alt_in_irq_flags >> i) & 1;
  const bool dispatch = sc & SCF_SHIFT ? keydev.ctrl_alt_shift_descs[i] != nullptr
      : irq_callback == in_irq && keydev.ctrl_alt_no_shift_descs[i];
  SetRFlags(flags);
  if (fn && dispatch) {
    if (in_irq) {
      alignas(16) CFPU saved;
      asm volatile("fxsave %0" : "=m"(saved));
      CallHolyC1(fn, sc);
      asm volatile("fxrstor %0" : : "m"(saved));
    } else
      CallHolyC1(fn, sc);
  }
}
