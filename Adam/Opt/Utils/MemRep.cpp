#include "../../AMathODE.hpp"
#include "../../DolDoc/DolDoc.hpp"
#include "../../Gr/GrGlbls.hpp"
#include "../../MakeAdam.hpp"

// Adam/Opt/Utils/MemRep.HC by Terry A. Davis.
extern "C" {
void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
int64_t DCSizeCpp(CDC *dc);
int64_t DrvUnusedCpp(uint8_t drv_let);
int64_t UnusedStkCpp(const CTask *task, uintptr_t rsp);
int64_t HashTableSize2Cpp(const CHashTable *table);
int64_t CmpCtrlSizeCpp(const CCmpCtrl *cc);
int64_t ODESizeCpp(const CMathODE *ode);
}

static_assert(offsetof(CTSS, st0) == 8296 && offsetof(CTSS, st2) == 8312);
static_assert(sizeof(CJob) == 112 && offsetof(CJob, aux_str) == 64 &&
              offsetof(CJobCtrl, next_done) == 16 &&
              offsetof(CJobCtrl, flags) == 32);
static_assert(offsetof(CBlkDev, dev_id_record) == 68 &&
              offsetof(CDrv, cur_fat_blk) == 136);

template <class... T> static void RepPrint(const char *fmt, T... args)
{
  uint64_t values[]{uint64_t(args)..., 0};
  PrintCpp(fmt, sizeof...(args), values);
}

extern "C" int64_t TSSSizeCpp(const CTSS *tss)
{
  return MSize2(tss) + MSize2(tss->st0) + MSize2(tss->st1) + MSize2(tss->st2);
}

extern "C" int64_t PenBrushesSizeCpp()
{
  int64_t res = 0;
  for (unsigned i = 0; i < GR_PEN_BRUSHES_NUM; i++)
    res += DCSizeCpp(gr.pen_brushes[i]) +
           DCSizeCpp(gr.collision_pen_brushes[i]) +
           DCSizeCpp(gr.even_pen_brushes[i]) + DCSizeCpp(gr.odd_pen_brushes[i]);
  return res;
}

extern "C" int64_t ScrnZoomTablesSizeCpp()
{
  int64_t res = 0;
  for (unsigned i = 1; i <= GR_SCRN_ZOOM_MAX; i++)
    res += MSize2(gr.scrn_zoom_tables[i]);
  return res;
}

extern "C" int64_t TaskStkSizeCpp(const CTask *task)
{
  int64_t res = 0;
  for (auto *tmps = task->stk; tmps; tmps = tmps->next_stk)
    res += MSize2(tmps);
  return res;
}

extern "C" int64_t TaskQueSizeCpp(CTask *task)
{
  auto &ctrl = task->srv_ctrl;
  CMemLock lock(reinterpret_cast<uint64_t &>(ctrl.flags));
  auto size = [](CJob **head) {
    int64_t res = 0;
    for (auto *tmpc = *head; tmpc != reinterpret_cast<CJob *>(head);
         tmpc = tmpc->next)
      res += MSize2(tmpc) + MSize2(tmpc->aux_str);
    return res;
  };
  return size(&ctrl.next_waiting) + size(&ctrl.next_done);
}

extern "C" int64_t BlkDevsSizeCpp()
{
  int64_t res = MSize2(blkdev.blkdevs);
  for (size_t i = 0; i < BLKDEVS_NUM; i++) {
    auto &bd = blkdev.blkdevs[i];
    if (bd.bd_signature == BD_SIGNATURE_VAL) {
      const auto j = (uint64_t(bd.max_blk) + 1) * BLK_SIZE;
      if (bd.type == BDT_RAM)
        RepPrint("RAMDsk %C\t:%010X/%010X\n", bd.first_drv_let,
                 j - DrvUnusedCpp(bd.first_drv_let), j);
      res += MSize2(bd.dev_id_record);
    }
  }
  return res;
}

extern "C" int64_t DrvsSizeCpp()
{
  int64_t res = MSize2(blkdev.drvs);
  for (size_t i = 0; i < DRVS_NUM; i++)
    res += MSize2(blkdev.drvs[i].cur_fat_blk) + MSize2(blkdev.drvs[i].fis);
  return res;
}

extern "C" bool MemRepTaskCpp(CTask *task, uint8_t override_validate)
{
  if (!override_validate && !TaskValidateCpp(task))
    return false;
  if (task == CurrentTask())
    asm volatile("movq %%rsp,%0" : "=r"(task->rsp));
  RepPrint("$BLACK$%-27t$Q#%08X$FG$\n", task->task_title, task);
  RepPrint("$ID,2$Heap\t:%010X/%010X\n",
           TaskMemUsedCpp(task, override_validate),
           TaskMemAllocedCpp(task, override_validate));

  uintptr_t rsp;
  asm volatile("movq %%rsp,%0" : "=r"(rsp));
  const auto unused = UnusedStkCpp(task, rsp);
  const auto size = TaskStkSizeCpp(task);
  if (0 <= unused && unused <= task->stk->stk_size)
    RepPrint("Stk\t\t:%010X/%010X\n", size - unused, size);
  else
    RepPrint("Stk\t\t:$RED$$BK,1$Overflow$BK,0$$FG$/%010X\n", size);

  RepPrint("HashTable\t:%010X\n", HashTableSize2Cpp(task->hash_table));
  RepPrint("FPU\t\t:%010X\n", MSize2(task->fpu_mmx));
  RepPrint("DirCur\t:%010X\n", MSize2(task->cur_dir));

  auto *pdoc = DocPutCpp(task);
  if (pdoc)
    RepPrint("PutDoc\t:%010X\n", DocSizeCpp(pdoc));
  if (auto *ddoc = DocDisplayCpp(task); ddoc && pdoc != ddoc)
    RepPrint("DisplayDoc\t:%010X\n", DocSizeCpp(ddoc));
  if (auto *bdoc = DocBorderCpp(task))
    RepPrint("BorderDoc\t:%010X\n", DocSizeCpp(bdoc));

  for (auto *cc = task->next_cc;
       cc != reinterpret_cast<CCmpCtrl *>(&task->next_cc); cc = cc->next)
    RepPrint("CmpCtrl\t:%010X\n", CmpCtrlSizeCpp(cc));
  for (auto *o = task->next_ode;
       o != reinterpret_cast<CMathODE *>(&task->next_ode); o = o->next)
    RepPrint("CMathODE\t:%010X\n", ODESizeCpp(o));

  if (task == sys_winmgr_task) {
    RepPrint("gr.pen_brushes\t:%010X\n", PenBrushesSizeCpp());
    RepPrint("gr.scrn_zoom_tbles\t:%010X\n", ScrnZoomTablesSizeCpp());
    RepPrint("scrncast.dc\t:%010X\n", DCSizeCpp(scrncast.dc));
    RepPrint("scrncast.dc2_alias\t:%010X\n", DCSizeCpp(scrncast.dc2_alias));
  } else if (task == adam_task) {
    int64_t j = 0, k = 0, m = 0, n = 0;
    auto count = [&](CTask *task1) {
      j += MSize2(task1);
      m += MSize2(task1->code_heap);
      // MemRepTask counts the code heap twice for separate heaps.
      if (task1->data_heap != task1->code_heap)
        m += MSize2(task1->code_heap);
    };
    for (int64_t i = 0; i < mp_cnt; i++) {
      auto &c = cpu_structs[i];
      k += TSSSizeCpp(c.tss);
      auto *task1 = c.seth_task;
      do {
        if (task1 != adam_task)
          count(task1);
        n += TaskQueSizeCpp(task1);
        task1 = task1->next_task;
      } while (task1 != c.seth_task);
      count(c.idle_task);
    }
    RepPrint("TaskStructs\t:%010X\n", j);
    RepPrint("TSSes\t:%010X\n", k);
    RepPrint("HeapCtrls\t:%010X\n", m);
    if (n)
      RepPrint("TaskQues\t:%010X\n", n);
    RepPrint("BlkDevs\t:%010X\n", BlkDevsSizeCpp());
    RepPrint("Drvs\t:%010X\n", DrvsSizeCpp());
    if (blkdev.cache_base)
      RepPrint("DskCache\t:%010X\n", MSize2(blkdev.cache_base) +
                                         MSize2(blkdev.cache_hash_table) +
                                         MSize2(blkdev.cache_ctrl));
    RepPrint("Clip\t:%010X\n", DocSizeCpp(sys_clip_doc));
    RepPrint("AutoComplete:%010X\n", CallExtStr0("AutoCompleteSize"));
    RepPrint("gr.to_8_bits\t:%010X\n", MSize2(gr.to_8_bits));
    RepPrint("gr.to_8_colors\t:%010X\n", MSize2(gr.to_8_colors));
    RepPrint("gr.text_base\t:%010X\n", MSize2(gr.text_base));
    RepPrint("gr.vga_text_cache\t:%010X\n", MSize2(gr.vga_text_cache));
    RepPrint("gr.win_z_buf\t:%010X\n",
             MSize2(gr.win_z_buf) + MSize2(gr.win_uncovered_bitmap));
    RepPrint("gr.dc\t\t:%010X\n", DCSizeCpp(gr.dc));
    RepPrint("gr.dc1\t\t:%010X\n", DCSizeCpp(gr.dc1));
    RepPrint("gr.dc2\t\t:%010X\n", DCSizeCpp(gr.dc2));
    RepPrint("gr.dc_cache\t\t:%010X\n", DCSizeCpp(gr.dc_cache));
    RepPrint("gr.scrn_image\t:%010X\n", DCSizeCpp(gr.scrn_image));
    RepPrint("gr.zoomed_dc\t:%010X\n", DCSizeCpp(gr.zoomed_dc));
  }
  RepPrint("$ID,-2$");
  return true;
}

extern "C" void MemRepCpp()
{
  const auto kernel = uintptr_t(MEM_BOOT_BASE) - sizeof(CBinFile);
  const auto *bfh = reinterpret_cast<const CBinFile *>(kernel);

  RepPrint("$BLACK$Low Memory\t:0000100000$FG$\n$ID,2$");
  RepPrint("Kernel\t:%010X-%010X\n", kernel, kernel + bfh->file_size - 1);
  RepPrint("VGA\t\t:00000A0000-00000BFFFF\n");
  RepPrint("$ID,-2$$BLACK$High Memory\t:0000100000-%010X$FG$\n",
           MEM_HEAP_LIMIT);
  RepPrint("$LK,\"SYS_FIXED_AREA\",A=\"MN:CSysFixedArea\"$\t:%010X-%010X\n",
           SYS_FIXED_AREA, SYS_FIXED_AREA + sizeof(CSysFixedArea) - 1);

  if (SYS_DATA_BP) {
    RepPrint("$BLACK$Code Heap\t:%010X/%010X$FG$\n", SYS_CODE_BP->used_u8s,
             SYS_CODE_BP->alloced_u8s);
    RepPrint("$BLACK$Data Heap\t:%010X/%010X$FG$\n", SYS_DATA_BP->used_u8s,
             SYS_DATA_BP->alloced_u8s);
  } else
    RepPrint("$BLACK$Code/Data Heap\t:%010X/%010X$FG$\n", SYS_CODE_BP->used_u8s,
             SYS_CODE_BP->alloced_u8s);

  for (int64_t i = 0; i < mp_cnt; i++) {
    auto &c = cpu_structs[i];
    RepPrint("$PURPLE$CPU%d$FG$\n$ID,2$", i);
    auto *task = c.seth_task;
    do {
      if (!MemRepTaskCpp(task, false))
        break;
      task = task->next_task;
    } while (task != c.seth_task);
    MemRepTaskCpp(c.idle_task, true);
    RepPrint("$ID,-2$");
  }
}

extern "C" {
void TSSSizeGuestHC();
void PenBrushesSizeGuestHC();
void ScrnZoomTablesSizeGuestHC();
void TaskStkSizeGuestHC();
void TaskQueSizeGuestHC();
void BlkDevsSizeGuestHC();
void DrvsSizeGuestHC();
void MemRepTaskGuestHC();
void MemRepGuestHC();
}

bool MemRepBind(CHashTable *table)
{
  static constexpr CAdamAdapter adapters[]{
      {"TSSSize", 1, TSSSizeGuestHC},
      {"PenBrushesSize", 0, PenBrushesSizeGuestHC},
      {"ScrnZoomTablesSize", 0, ScrnZoomTablesSizeGuestHC},
      {"TaskStkSize", 1, TaskStkSizeGuestHC},
      {"TaskQueSize", 1, TaskQueSizeGuestHC},
      {"BlkDevsSize", 0, BlkDevsSizeGuestHC},
      {"DrvsSize", 0, DrvsSizeGuestHC},
      {"MemRepTask", 2, MemRepTaskGuestHC},
      {"MemRep", 0, MemRepGuestHC}};
  CAdamSourceBinding bindings[sizeof(adapters) / sizeof(adapters[0])];
  return AdamStageSources(table, bindings, adapters);
}
