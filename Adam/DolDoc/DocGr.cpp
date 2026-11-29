#include "DocGr.hpp"
#include "../Gr/GrExt.hpp"
#include "DolDoc.hpp"

#include <bit>

extern "C" CTaskSettings *SettingsPushCpp(CTask *task, int64_t flags);
extern "C" void SettingsPopCpp(CTask *task, int64_t flags);
extern "C" void DocClearCpp(CDoc *doc, uint8_t clear_holds);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" int64_t FramePtrDelCpp(const char *name, CTask *task);
extern "C" int64_t GetMsgCpp(int64_t *arg1, int64_t *arg2, uint64_t mask,
                             CTask *task);
extern "C" void DitherColorDrawItHC(CTask *task, CDC *dc);

static void DocGrHeader(CDoc *doc, const char *header)
{
  if (header) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(header);
    DocPrintCpp(doc, "%s", 1, &arg);
  }
}

extern "C" int64_t PopUpColorCpp(const char *header, uint8_t allow_transparent,
                                 uint8_t allow_dft)
{
  CDoc *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  DocGrHeader(doc, header);
  if (allow_transparent)
    DocPrintCpp(doc, "$MU,\"TRANSPARENT\",LE=TRANSPARENT$\n", 0, nullptr);
  for (uint64_t i = 0; i < COLORS_NUM; i++) {
    const uint64_t args[]{i, i, reinterpret_cast<uintptr_t>("ST_COLORS"), i};
    DocPrintCpp(doc, "$BG,%d$$MU,\"__%-8Z__\",LE=%d$$BG$\n", 4, args);
  }
  if (allow_dft)
    DocPrintCpp(doc, "$BG,WHITE$$MU,\"DEFAULT\",LE=DOC_DFT$$BG$", 0, nullptr);
  int64_t i = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return i;
}

extern "C" int64_t PopUpColorLightingCpp(const char *header)
{
  CDoc *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  DocGrHeader(doc, header);
  DocPrintCpp(doc,
              "\nSingle-Sided means front and back different."
              "\nDouble-Sided means front and back same."
              "\n"
              "\nHalf-Range means 0 to [0,7]"
              "\n                 [8,15]-8 to [8,15]"
              "\nFull-Range means 0 to [0,7] to [0,7]+8\n",
              0, nullptr);

  constexpr uint64_t ranges[]{0, ROPF_HALF_RANGE_COLOR};
  for (uint64_t flags : ranges) {
    DocPrintCpp(doc,
                flags ? "\n$LTPURPLE$Single-Sided Half-Range Double-Sided "
                        "Half-Range\n$BLACK$"
                      : "\n$LTPURPLE$Single-Sided Full-Range Double-Sided "
                        "Full-Range\n$BLACK$",
                0, nullptr);
    const uint64_t colors = flags ? COLORS_NUM : COLORS_NUM / 2;
    for (uint64_t i = 0; i < colors; i++) {
      uint64_t args[]{i, i, reinterpret_cast<uintptr_t>("ST_COLORS"),
                      flags + i};
      DocPrintCpp(doc, "$BG,%d$$MU,\"__%-19Z__\",LE=%d$$BG$ ", 4, args);
      args[3] += ROPF_TWO_SIDED;
      DocPrintCpp(doc, "$BG,%d$$MU,\"__%-19Z__\",LE=%d$$BG$\n", 4, args);
    }
  }
  int64_t i = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return i;
}

static int64_t TransformScale(uint64_t d)
{
  return F64ToI64(F64MulBits(d, F64FromI64(GR_SCALE)), 0x0C00);
}

static uint64_t TransformRadians(uint64_t d)
{
  return F64DivBits(F64MulBits(d, 0x400921FB54442D18ULL), F64FromI64(180));
}

extern "C" bool PopUpTransformCpp(int64_t *r)
{
  auto *tf = reinterpret_cast<CTransformForm *>(
      MAllocCpp(sizeof(CTransformForm), nullptr));
  if (!tf)
    return false;
  const auto one = std::bit_cast<uint64_t>(1.0);
  *tf = {one, one, one, 0, 0, 0, 0, 0, 0};
  if (!PopUpFormCpp(reinterpret_cast<uint8_t *>(tf), "CTransformForm",
                    DOF_SIZE_MIN, nullptr, nullptr))
    return false;

  MemSet(r, 0, 16 * sizeof(int64_t));
  r[0] = TransformScale(tf->x_scale);
  r[5] = TransformScale(tf->y_scale);
  r[10] = TransformScale(tf->z_scale);
  r[15] = GR_SCALE;

  Mat4x4RotZCpp(r, TransformRadians(tf->theta_z));
  Mat4x4RotYCpp(r, TransformRadians(tf->theta_y));
  Mat4x4RotXCpp(r, TransformRadians(tf->theta_x));

  r[3] = TransformScale(tf->x_offset);
  r[7] = TransformScale(tf->y_offset);
  r[11] = TransformScale(tf->z_offset);
  return true;
}

constexpr int64_t PU_SPACING = 10, DITHER_DIM = COLORS_NUM + 1,
                  DITHER_FONT_WIDTH = 8;
constexpr int64_t DITHER_FONT_HEIGHT = 8;

static uint32_t DitherColor(int64_t i, int64_t j)
{
  if (i == COLORS_NUM)
    i = TRANSPARENT;
  if (j == COLORS_NUM)
    j = TRANSPARENT;
  return uint32_t(j) | (uint32_t(i) << 16) | ROPF_DITHER;
}

extern "C" void DitherColorDrawItCpp(CTask *task, CDC *dc)
{
  auto *doc = DocPutCpp(task);
  if (!doc)
    return;
  const auto y = FramePtrCpp("DitherFrame", task);
  for (int64_t j = 0; j < DITHER_DIM; j++)
    for (int64_t i = 0; i < DITHER_DIM; i++) {
      dc->color = std::bit_cast<CColorROPU32>(DitherColor(i, j));
      GrRectCpp(dc, i * PU_SPACING, j * PU_SPACING + y, PU_SPACING, PU_SPACING);
    }
  constexpr int64_t chars =
      (DITHER_DIM * PU_SPACING + DITHER_FONT_WIDTH - 1) / DITHER_FONT_WIDTH;
  const int64_t width = doc->max_x > chars ? doc->max_x : chars;
  WinHorzCpp(task->win_left, task->win_left + width, task);
  WinVertCpp(task->win_top, task->win_top + doc->max_y + chars, task);
}

extern "C" int64_t DitherColor2Cpp(const char *header)
{
  auto *task = CurrentTask();
  DocClearCpp(nullptr, false);
  const uint64_t arg = reinterpret_cast<uintptr_t>(header);
  PrintCpp("%s", 1, &arg);
  auto *doc = DocPutCpp(task);
  if (!doc)
    return -1;
  DocRecalc(*doc);
  if (!FramePtrAddCpp("DitherFrame", (doc->max_y + 1) * DITHER_FONT_HEIGHT,
                      task))
    return -1;
  if (!SettingsPushCpp(task, 0)) {
    FramePtrDelCpp("DitherFrame", task);
    return -1;
  }
  task->draw_it = DitherColorDrawItHC;
  int64_t arg1, arg2, res = -1;
  for (;;) {
    const auto msg = GetMsgCpp(
        &arg1, &arg2, (1 << MSG_MS_L_DOWN) | (1 << MSG_KEY_DOWN), task);
    if (msg == MSG_MS_L_DOWN) {
      GetMsgCpp(&arg1, &arg2, 1 << MSG_MS_L_UP, task);
      const int64_t i = arg1 / PU_SPACING;
      const int64_t j = (arg2 - FramePtrCpp("DitherFrame", task)) / PU_SPACING;
      if (arg1 >= 0 && arg2 >= 0 && 0 <= i && i < DITHER_DIM && 0 <= j &&
          j < DITHER_DIM) {
        res = DitherColor(i, j);
        break;
      }
    } else if (arg1 == CH_ESC || arg1 == CH_SHIFT_ESC) {
      do
        GetMsgCpp(&arg1, &arg2, 1 << MSG_KEY_UP, task);
      while (!arg1);
      break;
    }
  }
  SettingsPopCpp(task, 0);
  FramePtrDelCpp("DitherFrame", task);
  return res;
}

extern "C" int64_t PopUpColorDitherCpp(const char *header)
{
  const uint64_t arg = reinterpret_cast<uintptr_t>(header);
  return PopUpPrintCpp("DitherColor2(0x%X);", 1, &arg);
}
