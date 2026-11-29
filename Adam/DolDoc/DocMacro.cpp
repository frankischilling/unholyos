#include "DolDoc.hpp"

extern "C" void SrvCmdLineHC(), MacroTaskHC();
extern "C" CJob *TaskExeCpp(CTask *srv, CTask *master, const char *src,
                            int64_t flags);
extern "C" uint64_t JobResScanCpp(CJob *job, int64_t *res);
extern "C" void XTalkStrWaitCpp(CTask *task, const char *fmt, int64_t argc,
                                const uint64_t *argv);

char captured_macro_name[STR_LEN] = "Test";
int64_t sys_macro_repeat_n = 1;

extern "C" void SysMacroStripKeyCpp(CJob *macro_head, int64_t arg1,
                                    int64_t arg2)
{
  if (!macro_head)
    return;
  CMemLock lock(sys_macro_lock);
  for (auto *job = macro_head->next; job != macro_head;) {
    auto *next = job->next;
    const bool key =
        job->job_code == JOBT_MSG &&
        (job->msg_code == MSG_KEY_DOWN || job->msg_code == MSG_KEY_UP ||
         job->msg_code == MSG_KEY_DOWN_UP);
    if (arg1 ? key && job->aux1 == arg1 : job->aux2 == arg2) {
      QueRem(*job);
      JobDelCpp(job);
    }
    job = next;
  }
}

enum : int64_t
{
  MT_NULL,
  MT_MSG,
  MT_CHAR
};

struct CMacroTmp
{
  CMacroTmp *next, *last;
  int64_t type;
  char buf[STR_LEN];
};

static_assert(sizeof(CMacroTmp) == 168 && offsetof(CMacroTmp, buf) == 24);

static CMacroTmp *Cmd2MT(const CJob &job, CHeapCtrl *heap)
{
  auto *tmp = reinterpret_cast<CMacroTmp *>(CAlloc(sizeof(CMacroTmp), heap));
  if (!tmp)
    return nullptr;
  const auto ch = uint64_t(job.aux1);
  if (job.msg_code == MSG_KEY_DOWN && ch < 512 &&
      (char_bmp_macro[ch / 32] & (1u << (ch % 32)))) {
    tmp->type = MT_CHAR;
    const char buf[]{char(ch), 0};
    const uint64_t arg = reinterpret_cast<uintptr_t>(buf);
    StrPrintJoin(tmp->buf, "%Q", 1, &arg);
  } else {
    tmp->type = MT_MSG;
    const uint64_t args[]{uint64_t(job.msg_code), uint64_t(job.aux1),
                          uint64_t(job.aux2)};
    StrPrintJoin(tmp->buf, "Msg(0x%X,0x%X,0x%X);", 3, args);
  }
  return tmp;
}

extern "C" char *SysMacro2StrCpp(CJob *macro_head)
{
  if (!macro_head)
    return nullptr;
  auto *heap = CurrentTask()->data_heap;
  CMacroTmp head{};
  QueInit(head.next, head.last);
  size_t count = 1;
  bool okay = true;
  {
    CMemLock lock(sys_macro_lock);
    __atomic_fetch_and(&sys_semas[SEMA_RECORD_MACRO].flags, ~uint64_t{1},
                       __ATOMIC_RELAXED);
    for (auto *job = macro_head->next; job != macro_head; job = job->next) {
      auto *tmp = Cmd2MT(*job, heap);
      if (!tmp) {
        okay = false;
        break;
      }
      QueIns(*tmp, *head.last);
      size_t len = StrLen(tmp->buf);
      if (tmp->type == MT_CHAR) {
        if (tmp->last->type != MT_CHAR)
          len++;
        if (tmp->next->type != MT_CHAR)
          len += 2;
      }
      if (len > SIZE_MAX - count) {
        okay = false;
        break;
      }
      count += len;
    }
  }
  auto *macro = okay ? reinterpret_cast<char *>(MAlloc(count, heap)) : nullptr;
  auto *ptr = macro;
  if (ptr) {
    for (auto *tmp = head.next; tmp != &head; tmp = tmp->next) {
      if (tmp->type == MT_CHAR && tmp->last->type != MT_CHAR)
        *ptr++ = '"';
      const auto len = StrLen(tmp->buf);
      MemCpy(ptr, tmp->buf, len);
      ptr += len;
      if (tmp->type == MT_CHAR && tmp->next->type != MT_CHAR) {
        *ptr++ = '"';
        *ptr++ = ';';
      }
    }
    *ptr = 0;
  }
  while (head.next != &head) {
    auto &tmp = *head.next;
    QueRem(tmp);
    Free(&tmp);
  }
  return macro;
}

extern "C" void PlaySysMacroCpp(uint64_t n)
{
  auto *task = sys_focus_task;
  if (!TaskValidateCpp(task))
    return;
  auto *macro = SysMacro2StrCpp(&sys_macro_head);
  if (!macro)
    return;
  const uint64_t arg = reinterpret_cast<uintptr_t>(macro);
  while (n-- && TaskValidateCpp(task)) {
    if (task == CurrentTask())
      InStr(StrNew(macro, task->data_heap));
    else
      XTalkStrWaitCpp(task, "%s", 1, &arg);
  }
  Free(macro);
}

extern "C" void EdInsCapturedMacroCpp()
{
  auto *macro = SysMacro2StrCpp(&sys_macro_head);
  auto *task = sys_focus_task;
  if (macro && TaskValidateCpp(task)) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(captured_macro_name),
                          reinterpret_cast<uintptr_t>(macro)};
    XTalk(task, "$MA+LIS,T=\"%s\",LM=\"%$Q\"$", 2, args);
  }
  Free(macro);
}

enum : int64_t
{
  SM_RECORD,
  SM_INS,
  SM_PLAY,
  SM_REPEAT_N,
  SM_STOP
};

extern "C" int64_t PopUpMacroMenuCpp()
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;

  const uint64_t name_len = STR_LEN - 1;
  auto *name = DocPrintCpp(doc, "$DA-P,LEN=%d,A=\"Name:%%s\"$", 1, &name_len);
  if (!name || name->Type() != DOCT_DATA) {
    DocDelCpp(doc);
    return DOCM_CANCEL;
  }
  auto &name_entry = *reinterpret_cast<CDocEntry *>(name);
  name_entry.data = reinterpret_cast<uint8_t *>(captured_macro_name);
  DocDataFmt(*doc, name_entry);

  auto *repeat = DocPrintCpp(doc, "\n$DA,A=\"Repeat N:%%d\"$", 0, nullptr);
  if (!repeat || repeat->Type() != DOCT_DATA) {
    DocDelCpp(doc);
    return DOCM_CANCEL;
  }
  auto &repeat_entry = *reinterpret_cast<CDocEntry *>(repeat);
  repeat_entry.data = reinterpret_cast<uint8_t *>(&sys_macro_repeat_n);
  DocDataFmt(*doc, repeat_entry);

  constexpr char buttons[] = "\n$CM+LX,1,3$$BT,\"RECORD\",LE=0$"
                             "$CM+LX,17,0$$BT,\"INSERT\",LE=1$"
                             "$CM+LX,1,3$$BT,\"PLAY\",LE=2$"
                             "$CM+LX,17,0$$BT,\"REPEAT N\",LE=3$"
                             "$CM+LX,1,3$$BT,\"STOP\",LE=4$"
                             "$CM+LX,17,0$$BT,\"CANCEL\",LE=DOCM_CANCEL$"
                             "\n\n\n$GREEN$SHIFT-F2$FG$ will play macro.\n";
  DocPutS(*doc, buttons, sizeof(buttons) - 1);
  doc->flags |= DOCF_SIZE_MIN | DOCF_FORM;
  char buf[STR_LEN];
  const uint64_t arg = reinterpret_cast<uintptr_t>(doc);
  StrPrintJoin(buf, "DocMenu(%d);", 1, &arg);

  auto *parent = CurrentTask();
  auto *task = SpawnCpp(reinterpret_cast<uintptr_t>(SrvCmdLineHC), nullptr,
                        "Macro Popup", -1, parent, 0, JOBF_ADD_TO_QUE);
  int64_t res = DOCM_CANCEL;
  if (task) {
    __atomic_store_n(&sys_macro_task, task, __ATOMIC_RELEASE);
    parent->popup_task = task;
    __atomic_fetch_or(&task->display_flags, DISPLAYF_WIN_ON_TOP,
                      __ATOMIC_RELAXED);
    if (auto *job = TaskExeCpp(task, parent, buf,
                               JOBF_WAKE_MASTER | JOBF_FOCUS_MASTER)) {
      if (!JobResScanCpp(job, &res))
        res = DOCM_CANCEL;
    }
    parent->popup_task = nullptr;
    KillTask(task);
    __atomic_store_n(&sys_macro_task, static_cast<CTask *>(nullptr),
                     __ATOMIC_RELEASE);
    doc->win_task = parent;
    DocDataScan(*doc, repeat_entry);
  }
  DocDelCpp(doc);
  return res;
}

static CTask *macro_worker;

extern "C" void MacroTaskCpp(int64_t)
{
  MemCpy(captured_macro_name, "Click Here", sizeof("Click Here"));
  sys_macro_repeat_n = 1;
  int64_t choice;
  do {
    choice = PopUpMacroMenuCpp();
    WinRefocusCpp(sys_focus_task);
    switch (choice) {
    case SM_RECORD: {
      CMemLock lock(sys_macro_lock);
      auto &flags = sys_semas[SEMA_RECORD_MACRO].flags;
      __atomic_fetch_and(&flags, ~uint64_t{1}, __ATOMIC_RELAXED);
      JobQueDel(&sys_macro_head);
      __atomic_fetch_or(&flags, 1, __ATOMIC_RELAXED);
      break;
    }
    case SM_INS:
      EdInsCapturedMacroCpp();
      break;
    case SM_PLAY:
      PlaySysMacroCpp(1);
      break;
    case SM_REPEAT_N:
      PlaySysMacroCpp(sys_macro_repeat_n);
      break;
    case SM_STOP: {
      CMemLock lock(sys_macro_lock);
      __atomic_fetch_and(&sys_semas[SEMA_RECORD_MACRO].flags, ~uint64_t{1},
                         __ATOMIC_RELAXED);
      break;
    }
    }
  } while (choice >= 0);
  CMemLock lock(sys_macro_lock);
  if (macro_worker == CurrentTask())
    macro_worker = nullptr;
}

extern "C" void EdMacroUtilCpp()
{
  CMemLock lock(sys_macro_lock);
  if (!__atomic_load_n(&sys_macro_task, __ATOMIC_ACQUIRE) &&
      !TaskValidateCpp(macro_worker))
    macro_worker = SpawnCpp(reinterpret_cast<uintptr_t>(MacroTaskHC), nullptr,
                            "Macro", -1, nullptr, 0, JOBF_ADD_TO_QUE);
}
