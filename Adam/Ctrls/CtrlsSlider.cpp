#include "CtrlsSlider.hpp"
#include "../DolDoc/DolDoc.hpp"

extern "C" void SrvCmdLineHC();
extern "C" CJob *TaskExeCpp(CTask *srv, CTask *master, const char *src,
                            int64_t flags);
extern "C" uint64_t JobResScanCpp(CJob *job, int64_t *res);
extern "C" int64_t GetI64Cpp(const char *msg, int64_t dft, int64_t lo,
                             int64_t hi);
extern "C" void RegOneTimePopUpCpp(int64_t flag_num, const char *msg);

extern "C" CTemplateCS *CtrlSliderGetCpp()
{
  auto *heap = CurrentTask()->data_heap;
  auto *res =
      reinterpret_cast<CTemplateCS *>(CAlloc(sizeof(CTemplateCS), heap));
  if (!res)
    return nullptr;
  PutS("$PURPLE$Ctrl Slider$FG$\n\n");
  res->glbl_name =
      GetStrCpp("Glbl Struct Name (ENTER for No Glbl):", nullptr, 0);
  if (!res->glbl_name)
    return nullptr;
  res->range = GetI64Cpp("Range   (%4d):", 30, INT64_MIN, INT64_MAX);
  res->spacing = GetI64Cpp("Spacing (%4d):", 20, INT64_MIN, INT64_MAX);
  res->border = GetI64Cpp("Border  (%4d):", 2, INT64_MIN, INT64_MAX);
  QueInit(res->next_slider, res->last_slider);
  for (;;) {
    char pmt[STR_LEN];
    const uint64_t num = res->num_sliders + 1;
    StrPrintJoin(pmt, "Slider #%d Name:", 1, &num);
    auto *name = GetStrCpp(pmt, nullptr, 0);
    if (!name || !*name) {
      Free(name);
      break;
    }
    auto *slider = reinterpret_cast<CTemplateCSSlider *>(
        CAlloc(sizeof(CTemplateCSSlider), heap));
    if (!slider)
      return nullptr;
    slider->name = name;
    QueIns(*slider, *res->last_slider);
    slider->num = res->num_sliders++;
  }
  return res;
}

extern "C" void TemplateCtrlSliderCpp(CDoc *target)
{
  if (!target || target->doc_signature != DOC_SIGNATURE_VAL)
    return;
  auto &doc = *target;
  const bool unlocked = DocUnlock(doc);
  DocRecalc(doc);
  DocCaptureUndo(doc, true);
  auto *parent = CurrentTask();
  auto *task = SpawnCpp(reinterpret_cast<uintptr_t>(SrvCmdLineHC), nullptr,
                        "User", -1, parent, 0, JOBF_ADD_TO_QUE);
  int64_t result = 0;
  if (task) {
    auto *job = TaskExeCpp(task, parent, "CtrlSliderGet;",
                           JOBF_WAKE_MASTER | JOBF_FOCUS_MASTER);
    if (job)
      JobResScanCpp(job, &result);
  }
  const auto *m = reinterpret_cast<const CTemplateCS *>(result);
  if (!m) {
    if (task)
      KillTask(task);
    if (unlocked)
      DocLock(doc);
    return;
  }
  TemplateCtrlSliderEmitCpp(&doc, m);

  KillTask(task);
  constexpr int64_t ARf_MANAGE_SLIDER = 6;
  RegOneTimePopUpCpp(ARf_MANAGE_SLIDER,
                     "Modify the code to your heart's content.\n"
                     "The code is no longer managed.\n");
  if (unlocked)
    DocLock(doc);
}
