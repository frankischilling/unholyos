#include "../../Kernel/KernelB.hpp"
#include "Gr.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"

extern "C" void DrawStdMsHC(), WinFinalUpdateHC(), BootTextLayerHC();

static void WinZBufFill(CTask *task)
{
  const int64_t border = !(task->display_flags & DISPLAYF_NO_BORDER);
  auto clamp = [](int64_t value, int64_t lo, int64_t hi) {
    return value < lo ? lo : value > hi ? hi : value;
  };
  auto t = clamp(uint64_t(task->win_top) - border, 0, GrTextRows() - 1);
  auto b = clamp(uint64_t(task->win_bottom) + border, t, GrTextRows() - 1);
  auto l = clamp(uint64_t(task->win_left) - border, 0, TEXT_COLS - 1);
  auto r = clamp(uint64_t(task->win_right) + border, l, TEXT_COLS - 1);
  const auto w=r-l+1;
  auto *dst=gr.win_z_buf+t*TEXT_COLS+l;
  if (w==TEXT_COLS)
    MemSetU16(dst,task->win_z_num,w*(b-t+1));
  else
    for (;t<=b;t++)
      MemSetU16(gr.win_z_buf+t*TEXT_COLS+l,task->win_z_num,w);
}

extern "C" void WinZBufUpdateCpp()
{
  if (!sys_winmgr_task || !gr.win_z_buf)
    return;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  __atomic_fetch_and(&sys_semas[SEMA_UPDATE_WIN_Z_BUF].flags, ~uint64_t{1},
                     __ATOMIC_RELAXED);
  uint32_t z = 1;
  auto *task = sys_winmgr_task;
  do {
    if (!TaskValidateCpp(task))
      break;
    if (task->display_flags & DISPLAYF_SHOW) {
      task->win_z_num = z++;
      WinZBufFill(task);
    }
    task = task->next_task;
  } while (task != sys_winmgr_task && z < 0x10000);

  const int64_t bytes=(int64_t(uint64_t(gr.highest_uncovered)+7)>>3)+1;
  if (bytes>0)
    MemSet(gr.win_uncovered_bitmap,0,bytes<8192 ? bytes : 8192);
  gr.highest_uncovered = z - 1;
  static_assert(TEXT_COLS%4==0);
  uint64_t previous=0;
  const size_t cells=GrTextCells();
  for (size_t i=0;i<cells;i+=4) {
    uint64_t depths;
    __builtin_memcpy(&depths,gr.win_z_buf+i,sizeof(depths));
    // Adjacent groups of four cells often belong to the same window.
    if (i && depths==previous) continue;
    previous=depths;
    for (unsigned j=0;j<4;j++,depths>>=16) {
      const uint16_t depth=depths;
      gr.win_uncovered_bitmap[depth>>4]|=1U<<(depth&15);
    }
  }
  SetRFlags(flags);
}

static void GrSpriteHashDel(CHashTable *table)
{
  // These entries have the private sprite type mask, separate from kernel symbols.
  if (table)
    for (int64_t i = 0; i <= table->mask; i++)
      for (auto *entry = table->body[i]; entry; entry = entry->next)
        entry->type = 0;
  HashTableDelCpp(table);
}

static CBGR48 *old_standard_palette;

extern "C" void GrInitAbort(uintptr_t palette)
{
  fp_set_std_palette = palette;
  gr_palette_std = old_standard_palette;
  for (unsigned i=0;i<GR_PEN_BRUSHES_NUM;i++) {
    DCDelCpp(gr.pen_brushes[i]);
    DCDelCpp(gr.collision_pen_brushes[i]);
    DCDelCpp(gr.even_pen_brushes[i]);
    DCDelCpp(gr.odd_pen_brushes[i]);
  }
  for (unsigned i=1;i<=GR_SCRN_ZOOM_MAX;i++)
    Free(gr.scrn_zoom_tables[i]);
  DCDelCpp(gr.zoomed_dc);
  DCDelCpp(gr.scrn_image);
  DCDelCpp(gr.dc1);
  DCDelCpp(gr.dc);
  DCDelCpp(gr.dc_cache);
  DCDelCpp(gr.dc2);
  Free(gr.win_z_buf);
  Free(gr.win_uncovered_bitmap);
  Free(gr.vga_text_cache);
  Free(gr.text_base);
  Free(gr.to_8_colors);
  Free(gr.to_8_bits);
  GrSpriteHashDel(gr.sprite_hash);
  MemSet(&gr,0,sizeof(gr));
  GrBindDCSource(nullptr);
}

static bool GrInitCall(const char *name,CHashTable *table)
{
  const auto *fun=reinterpret_cast<const CHashFun *>(
      HashSingleTableFind(name,table,HTT_FUN));
  uint64_t result;
  return fun && fun->exe_addr && CallHolyC0Checked(fun->exe_addr,&result);
}

bool GrSetUpTables()
{
  // The definition lives in Adam's table. DCNew and MAlloc use the caller's heap.
  return GrInitCall("GrSetUpTables",adam_task->hash_table);
}

static bool GrInitContexts(CHashTable *table)
{
  if (!GrInitCall("GrInit2",table) ||
      !gr.sprite_hash || !gr.to_8_bits || !gr.to_8_colors || !gr.text_base ||
      !gr.vga_text_cache || !gr.win_z_buf || !gr.win_uncovered_bitmap ||
      !gr.dc || !gr.dc1 || !gr.dc2 || !gr.dc_cache || !gr.scrn_image || !gr.zoomed_dc)
    return false;
  uint64_t types=0;
  // Some sprite elements share a name, including the two rectangle types.
  for (int64_t i=0;i<=gr.sprite_hash->mask;i++)
    for (auto *entry=gr.sprite_hash->body[i];entry;entry=entry->next) {
      const auto *code=reinterpret_cast<const CHashGeneric *>(entry);
      if (entry->type!=SPHT_ELEM_CODE || code->user_data0>=SPT_TYPES_NUM ||
          (types&(uint64_t{1}<<code->user_data0)))
        return false;
      types|=uint64_t{1}<<code->user_data0;
    }
  return types==(uint64_t{1}<<SPT_TYPES_NUM)-1;
}

extern "C" bool GrInitPrepare(CHashTable *table,uintptr_t *old_palette)
{
  *old_palette = fp_set_std_palette;
  // GrInit2 calls DCNew, which copies gr_palette_std during DCRst.
  old_standard_palette = gr_palette_std;
  if (!GrPaletteBind(table) || !GrBindDCSource(table) ||
      !GrInitContexts(table)) {
    GrInitAbort(*old_palette);
    return false;
  }
  return true;
}

extern "C" bool GrInitStart(CHashTable *table)
{
  auto source=[&](const char *name) -> CHashFun * {
    auto *fun=reinterpret_cast<CHashFun *>(HashSingleTableFind(name,table,HTT_FUN));
    return fun && fun->exe_addr && fun->cls.sym.dbg_info ? fun : nullptr;
  };
  auto *blot=source("GrBlot"),*diff=source("DCDiff"),*line=source("GrLine");
  if (!blot || !diff || !source("GrSetUpTables"))
    return false;
  // Older compiler modules call this entry directly.
  uintptr_t old_palette=0;
  if (!gr.dc2 && !GrInitPrepare(table,&old_palette))
    return false;
  if (!gr.fp_draw_ms)
    gr.fp_draw_ms=reinterpret_cast<uintptr_t>(DrawStdMsHC);
  gr.fp_final_scrn_update=reinterpret_cast<uintptr_t>(WinFinalUpdateHC);
  gr.fp_wall_paper=reinterpret_cast<uintptr_t>(BootTextLayerHC);
  GrBindBitmapSource(*blot,*diff);
  if (auto *blot3=source("GrBlot3"))
    GrBindBlot3Source(*blot3,source("DCTransform"));
  if (line)
    GrBindLineSource(*line);
  if (auto *fill=source("GrFloodFill"))
    GrBindFloodFillSource(*fill);
  return true;
}
