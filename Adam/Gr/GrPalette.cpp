#include "../../Kernel/KernelB.hpp"

CBGR48 *gr_palette_std;

static uint64_t GrPaletteLock()
{
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  while (__atomic_fetch_or(&sys_semas[SEMA_VGA].flags, 1, __ATOMIC_ACQUIRE) & 1)
    _YIELD();
  return flags;
}

static void GrPaletteUnlock(uint64_t flags)
{
  __atomic_fetch_and(&sys_semas[SEMA_VGA].flags, ~uint64_t{1},
                     __ATOMIC_RELEASE);
  SetRFlags(flags);
}

static void GrPaletteIndicesSet()
{
  if (!(SYS_RUN_LEVEL & RLF_VGA))
    return;
  auto flags = GrPaletteLock();
  InU8(VGAP_INPUT_STAT);
  for (unsigned i = 0; i < COLORS_NUM; i++) {
    OutU8(VGAP_ATTR_INDEX, i);
    OutU8(VGAP_ATTR_DATA_WRITE, i);
  }
  OutU8(VGAP_ATTR_INDEX, 0x20);
  OutU8(VGAP_ATTR_DATA_WRITE, 0);
  InU8(VGAP_INPUT_STAT);
  GrPaletteUnlock(flags);
}

void GrPaletteColorSet(int64_t color_num, CBGR48 bgr48)
{
  if (!(SYS_RUN_LEVEL & RLF_VGA))
    return;
  auto flags = GrPaletteLock();
  OutU8(VGAP_PALETTE_MASK, 0xFF);
  OutU8(VGAP_REG_WRITE, color_num);
  OutU8(VGAP_PALETTE_DATA, bgr48.r >> 10);
  OutU8(VGAP_PALETTE_DATA, bgr48.g >> 10);
  OutU8(VGAP_PALETTE_DATA, bgr48.b >> 10);
  GrPaletteUnlock(flags);
}

CBGR48 GrPaletteColorGet(int64_t color_num)
{
  CBGR48 res{};
  if (!(SYS_RUN_LEVEL & RLF_VGA))
    return res;
  auto flags = GrPaletteLock();
  OutU8(VGAP_PALETTE_MASK, 0xFF);
  OutU8(VGAP_REG_READ, color_num);
  res.r = (0xFFFFULL << 10) * InU8(VGAP_PALETTE_DATA) / 0xFC00;
  res.g = (0xFFFFULL << 10) * InU8(VGAP_PALETTE_DATA) / 0xFC00;
  res.b = (0xFFFFULL << 10) * InU8(VGAP_PALETTE_DATA) / 0xFC00;
  GrPaletteUnlock(flags);
  return res;
}

extern "C" void GrPaletteGetCpp(CBGR48 *bgr48)
{
  for (unsigned i = 0; i < COLORS_NUM; i++)
    bgr48[i] = GrPaletteColorGet(i);
}

extern "C" void GrPaletteSetCpp(const CBGR48 *bgr48)
{
  for (unsigned i = 0; i < COLORS_NUM; i++)
    GrPaletteColorSet(i, bgr48[i]);
}

extern "C" void PaletteSetStdCpp()
{
  if (gr_palette_std)
    GrPaletteSetCpp(gr_palette_std);
}

bool GrPaletteInit()
{
  auto *table=CurrentTask()->hash_table;
  auto *standard=reinterpret_cast<const CHashGlblVar *>(
      HashSingleTableFind("gr_palette_std",table,HTT_GLBL_VAR));
  auto *reset=reinterpret_cast<const CHashFun *>(
      HashSingleTableFind("PaletteSetStd",table,HTT_FUN));
  if (!standard || !standard->data_addr || !reset || !reset->exe_addr)
    return false;
  gr_palette_std=reinterpret_cast<CBGR48 *>(standard->data_addr);
  PaletteSetStdCpp();
  fp_set_std_palette=reinterpret_cast<uintptr_t>(reset->exe_addr);
  GrPaletteIndicesSet();
  return true;
}

extern "C" uint64_t GrPaletteColorGetCpp(int64_t color_num)
{
  return __builtin_bit_cast(uint64_t, GrPaletteColorGet(color_num));
}

extern "C" void GrPaletteColorSetCpp(int64_t color_num, uint64_t bgr48)
{
  GrPaletteColorSet(color_num, CBGR48{bgr48});
}
