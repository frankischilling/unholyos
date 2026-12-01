#include "DolDoc.hpp"
#include "../ABlkDev/FileMgr.hpp"

extern "C" int64_t PopUpCpp(const char *src, CTask *parent, CTask **popup);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" const char *PopUpDefine(const char *name);
extern "C" uint64_t PopUpChangeDir(const char *name, uint8_t make_dirs);
extern "C" uint64_t PopUpDocForm(uint8_t *data, const char *class_name,
                                 int64_t dof_flags, const char *header,
                                 const char *footer);
extern "C" int64_t PopUpNoYesButtons(const char *b1, int64_t n1, const char *b2,
                                     int64_t n2, const char *header,
                                     const char *footer);
extern "C" uint64_t PopUpLn(uint64_t value);
extern "C" uint64_t PopUpExp(uint64_t value);
extern "C" void SrvCmdLineHC();
extern "C" CJob *TaskExeCpp(CTask *srv, CTask *master, const char *src,
                            int64_t flags);

static CTask *PopUpViewTask()
{
  return SpawnCpp(reinterpret_cast<uintptr_t>(SrvCmdLineHC), nullptr, "View",
                  -1, CurrentTask(), 0, JOBF_ADD_TO_QUE);
}

static CTask *PopUpViewRun(CTask *task, char *src)
{
  const bool queued = task && src &&
                      TaskExeCpp(task, nullptr, src,
                                 JOBF_EXIT_ON_COMPLETE | JOBF_FREE_ON_COMPLETE);
  Free(src);
  if (task && !queued)
    KillTask(task, false);
  return queued ? task : nullptr;
}

extern "C" CTask *PopUpViewDocCpp(CDoc *doc, int64_t dof_flags)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(doc), uint64_t(dof_flags)};
  auto *src = MStrPrintCpp("DocEd(0x%X,0x%X);", 2, args);
  return src ? PopUpViewRun(PopUpViewTask(), src) : nullptr;
}

extern "C" CTask *PopUpViewPrintCpp(const char *fmt, int64_t argc,
                                    const uint64_t *argv)
{
  auto *task = PopUpViewTask();
  if (!task)
    return nullptr;
  auto *buf = StrPrintJoin(nullptr, fmt, argc, argv);
  auto *doc = buf ? DocNewCpp(nullptr, task) : nullptr;
  char *src = nullptr;
  if (doc) {
    DocPrintCpp(doc, buf, 0, nullptr);
    const uint64_t arg = reinterpret_cast<uintptr_t>(doc);
    src = MStrPrintCpp("DocEd(0x%X);", 1, &arg);
  }
  Free(buf);
  return PopUpViewRun(task, src);
}

static char *PopUpPick(const char *dir, int64_t mode)
{
  auto *cwd = dir ? nullptr : DirCurCpp(nullptr, nullptr);
  const uint64_t args[]{reinterpret_cast<uintptr_t>(dir ? dir : cwd), uint64_t(mode)};
  auto *src = MStrPrintCpp("Cd(\"%Q\");FileMgr(%d,Fs->parent_task);", 2, args);
  Free(cwd);
  if (!src)
    return nullptr;
  auto *name = reinterpret_cast<char *>(PopUpCpp(src, CurrentTask(), nullptr));
  Free(src);
  return name;
}

extern "C" char *PopUpPickFileCpp(const char *dir)
{
  return PopUpPick(dir, FM_PICK_FILE);
}

extern "C" char *PopUpPickDirCpp(const char *dir)
{
  return PopUpPick(dir, FM_PICK_DIR);
}

extern "C" char *FileNameFormCpp(const char *dft, int64_t dof_flags,
                                 CTask *mem_task)
{
  CEdFileName fn;
  MemSet(&fn, 0, sizeof(fn));
  if (dft) {
    auto len = StrLen(dft);
    if (len >= sizeof(fn.name))
      len = sizeof(fn.name) - 1;
    MemCpy(fn.name, dft, len);
  }
  if (PopUpDocForm(reinterpret_cast<uint8_t *>(&fn), "CEdFileName", dof_flags,
                   nullptr, nullptr))
    return StrNew(fn.name, MemTaskHeap(mem_task));
  return nullptr;
}

extern "C" char *PopUpFileNameCpp(const char *dft, int64_t dof_flags)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(dft),
                        uint64_t(dof_flags) | DOF_SIZE_MIN};
  auto *src =
      MStrPrintCpp("FileNameForm(\"%Q\",0x%X,Fs->parent_task);", 2, args);
  if (!src)
    return nullptr;
  auto *res = reinterpret_cast<char *>(PopUpCpp(src, CurrentTask(), nullptr));
  Free(src);
  return res;
}

extern "C" bool PopUpCdCpp()
{
  bool res = false;
  auto *st = PopUpPickDirCpp(nullptr);
  if (st) {
    res = PopUpChangeDir(st, false);
    Free(st);
  }
  return res;
}

extern "C" char *DocPickNameCpp(bool directory)
{
  return directory ? PopUpPickDirCpp(nullptr) : PopUpPickFileCpp(nullptr);
}

extern "C" int64_t PopUpPickLstCpp(const char *list)
{
  auto *doc=list?DocNewCpp(nullptr,nullptr):nullptr;
  if (!doc)
    return DOCM_CANCEL;
  DocPrintCpp(doc,"$LTBLUE$",0,nullptr);
  int64_t index=0;
  while (*list) {
    if (*list=='@') {
      index--;
      list++;
    }
    const uint64_t args[]{reinterpret_cast<uintptr_t>(list),uint64_t(index++)};
    DocPrintCpp(doc,"$MU,\"%s\",LE=%d$\n",2,args);
    list+=StrLen(list)+1;
  }
  DocPrintCpp(doc,"\n$MU,\"CANCEL\",LE=DOCM_CANCEL$\n",0,nullptr);
  const auto result=PopUpMenuCpp(doc,0);
  DocDelCpp(doc);
  return result;
}

extern "C" int64_t PopUpPickDefineSubCpp(const char *name)
{
  return PopUpPickLstCpp(PopUpDefine(name));
}

extern "C" bool PopUpNoYesCpp(const char *header, const char *footer)
{
  return PopUpNoYesButtons("YES", 1, "NO", 0, header, footer) > 0;
}

extern "C" char *PopUpGetStr2Cpp(const char *header, CTask *mem_task)
{
  if (header) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(header);
    PrintCpp("%s", 1, &arg);
  }
  auto *st = GetStrCpp(nullptr, nullptr, GSF_WITH_NEW_LINE);
  auto *res = st ? StrNew(st, MemTaskHeap(mem_task)) : nullptr;
  Free(st);
  return res;
}

extern "C" char *PopUpGetStrCpp(const char *header)
{
  auto *task = CurrentTask();
  const uint64_t args[]{reinterpret_cast<uintptr_t>(header),
                        reinterpret_cast<uintptr_t>(task)};
  auto *st = MStrPrintCpp("PopUpGetStr2(0x%X,0x%X);", 2, args);
  auto *res = reinterpret_cast<char *>(PopUpCpp(st, task, nullptr));
  Free(st);
  return res;
}

extern "C" int64_t PopUpGetI64Cpp(const char *msg, int64_t dft, int64_t lo,
                                   int64_t hi)
{
  auto *task = CurrentTask();
  const uint64_t args[]{reinterpret_cast<uintptr_t>(msg), uint64_t(dft),
                        uint64_t(lo), uint64_t(hi)};
  auto *st = MStrPrintCpp("GetI64(0x%X,0x%X,0x%X,0x%X);", 4, args);
  if (!st)
    return dft;
  const auto res = PopUpCpp(st, task, nullptr);
  Free(st);
  return res;
}

extern "C" uint64_t PopUpGetF64Cpp(const char *msg, uint64_t dft, uint64_t lo,
                                   uint64_t hi)
{
  auto *task = CurrentTask();
  const uint64_t args[]{reinterpret_cast<uintptr_t>(msg), dft, lo, hi};
  auto *st =
      MStrPrintCpp("GetF64(0x%X,0x%X(F64),0x%X(F64),0x%X(F64));", 4, args);
  if (!st)
    return dft;
  const auto res = PopUpCpp(st, task, nullptr);
  Free(st);
  return res;
}

extern "C" int64_t PopUpRangeI64Cpp(int64_t lo, int64_t hi, int64_t step,
                                    const char *header, const char *footer)
{
  if (step <= 0)
    return DOCM_CANCEL;
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  if (header)
    DocPutS(*doc, header, StrLen(header));
  DocPrintCpp(doc, "$LTBLUE$", 0, nullptr);
  for (int64_t i = lo; i <= hi; i += step) {
    const uint64_t args[]{uint64_t(i), uint64_t(i)};
    DocPrintCpp(doc, "$MU,\"%d\",LE=%d$\n", 2, args);
    if (i > INT64_MAX - step)
      break;
  }
  if (footer)
    DocPutS(*doc, footer, StrLen(footer));
  const auto result = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return result;
}

static uint64_t PopUpRangeF64(uint64_t lo, uint64_t hi, uint64_t by,
                              const char *fmt, const char *header,
                              const char *footer, bool multiply)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return uint64_t(DOCM_CANCEL);
  if (header)
    DocPutS(*doc, header, StrLen(header));
  DocPrintCpp(doc, "$LTBLUE$", 0, nullptr);
  for (uint64_t d = lo; F64CompareBits(d, hi) <= 0;) {
    auto *label = StrPrintJoin(nullptr, fmt, 1, &d);
    if (!label)
      break;
    const uint64_t args[]{reinterpret_cast<uintptr_t>(label), d};
    DocPrintCpp(doc, "$MU,\"%s\",LE=0x%X$\n", 2, args);
    Free(label);
    const auto next = multiply ? F64MulBits(d, by) : F64AddBits(d, by);
    if (F64CompareBits(next, d) != 1)
      break;
    d = next;
  }
  if (footer)
    DocPutS(*doc, footer, StrLen(footer));
  const auto result = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return result;
}

extern "C" uint64_t PopUpRangeF64Cpp(uint64_t lo, uint64_t hi, uint64_t step,
                                     const char *fmt, const char *header,
                                     const char *footer)
{
  return PopUpRangeF64(lo, hi, step, fmt, header, footer, false);
}

extern "C" uint64_t PopUpRangeF64ExpCpp(uint64_t lo, uint64_t hi,
                                        uint64_t factor, const char *fmt,
                                        const char *header, const char *footer)
{
  return PopUpRangeF64(lo, hi, factor, fmt, header, footer, true);
}

extern "C" uint64_t PopUpRangeF64LogCpp(uint64_t lo, uint64_t hi, int64_t steps,
                                        const char *fmt, const char *header,
                                        const char *footer)
{
  const auto intervals = F64FromI64(int64_t(uint64_t(steps) - 1));
  const auto factor =
      PopUpExp(F64DivBits(PopUpLn(F64DivBits(hi, lo)), intervals));
  return PopUpRangeF64ExpCpp(lo, hi, factor, fmt, header, footer);
}
