#pragma once

#include "Gr.hpp"
#include "GrExt.hpp"

constexpr int64_t SPE_ABORT = -1, SPE_EXIT = 0, SPE_CONT = 1;
constexpr int64_t SPED_SEL_UNSEL_ALL = 0, SPED_SEL = 2, SPED_SEL_RECTS = 3,
                  SPED_UNSEL = 4, SPED_UNSEL_RECTS = 5, SPED_SHIFT_PTS = 6,
                  SPED_SHIFT_RECTS = 7, SPED_SHIFT_SEL = 8,
                  SPED_TRANSFORM_SEL = 9, SPED_SET_ORIGIN = 10,
                  SPED_SHIFT_SUB_ORIGIN = 11, SPED_TEXT_ED = 12,
                  SPED_INS_CLIP = 13, SPED_MAIN_MENU = 14, SPED_EXIT = 15;

extern "C" CSprite *SpriteSetSettings(CDC *dc, CSprite *head, int64_t elem_num,
                                      int64_t x = 0, int64_t y = 0,
                                      uint32_t *_color = nullptr, int64_t *_thick = nullptr,
                                      int64_t *_xx = nullptr, int64_t *_yy = nullptr);
void SpriteQueClear(CSprite *head);
void SpriteQueDel(CSprite *head);
CSprite *SpriteElemAlloc(uint8_t type, size_t min_size, size_t extra = 0);

struct CSpritePolyPt
{
  int64_t x = 0, y = 0;
  uint32_t pending = 0;
  size_t num = 0, capacity = sizeof(buf);
  uint8_t buf[128], *data = buf;
};

bool SpritePathPlot(CDC *aux, int64_t x, int64_t y, int64_t z);
void SpritePathFree(CSpritePolyPt &path);
CSprite *SpritePolyPtEncode(CSpritePolyPt &path, int32_t x, int32_t y,
                            uint8_t flags = 0);
CSprite *Sprite2SpriteQue(const uint8_t *elems, size_t available);
extern "C" void SpriteEdUpdateCpp(CDoc *doc, CDocEntry *doc_ce, CSprite *head);
extern "C" bool SpriteEdTextCpp(CSprite **_head, int64_t *_cur_elem_num);
extern "C" int64_t SpriteEdCpp(CDoc *doc, CDocEntry *doc_ce, int64_t x, int64_t y,
                               CSprite **_head, int64_t *_cur_elem_num);

CTask *SpriteSideBarStart(CSprite **_head, int64_t *_cur_elem_num);
void SpriteSideBarStop(CTask *task, CSprite **_head, int64_t *_cur_elem_num);

// The DVD loader keeps resident kernel addresses below 1 MiB.
template <typename Ret, typename... Args>
struct CSpriteEditorImport
{
  uint32_t addr;

  Ret operator()(Args... args) const
  {
    return reinterpret_cast<Ret (*)(Args...)>(uintptr_t(addr))(args...);
  }
};

// System V entries in Kernel/KLoad.asm.
struct CSpriteEditorImports
{
  CSpriteEditorImport<CTaskSettings *, CTask *, int64_t> SettingsPush;
  CSpriteEditorImport<void, CTask *, int64_t> SettingsPop;
  CSpriteEditorImport<uint64_t, uint8_t> AutoComplete;
  CSpriteEditorImport<void, int64_t, uint8_t> Refresh;
  CSpriteEditorImport<void, CDoc *, CDocEntry *, int64_t> DocDataFmt;
  CSpriteEditorImport<CDocEntryBase *, CDoc *, const uint8_t *, const char *> DocSprite;
  CSpriteEditorImport<void, CDoc *> DocBinsValidate;
  CSpriteEditorImport<uint8_t *, const void *, void *> MAllocIdent;
  CSpriteEditorImport<char *, const CSprite *> SpriteElem2Summary;
  CSpriteEditorImport<void, CDoc *, uint8_t> DocClear;
  CSpriteEditorImport<bool, bool, CDoc *> DocHighlightCursor;
  CSpriteEditorImport<uint64_t, CTask *> TaskValidate;
  CSpriteEditorImport<uint64_t> View;
  CSpriteEditorImport<CDoc *, CTask *> DocPut;
  CSpriteEditorImport<CDC *, CDC *, CTask *> DCAlias;
  CSpriteEditorImport<void, CDC *> DCDel;
  CSpriteEditorImport<void, CDC *, uint32_t> DCFill;
  CSpriteEditorImport<int64_t, CDC *, int64_t, int64_t, int64_t, int64_t> GrRect;
  CSpriteEditorImport<void, CDC *, int64_t, int64_t, int64_t, int64_t,
                      int64_t, int64_t> GrBorder;
  CSpriteEditorImport<uint64_t, uint64_t> Blink;
  CSpriteEditorImport<int64_t, int64_t *, int64_t *, uint64_t, CTask *> ScanMsg;
  CSpriteEditorImport<bool, int64_t *> PopUpTransform;
  CSpriteEditorImport<void, const int64_t *, int64_t *, int64_t *, int64_t *> Mat4x4MulXYZ;
  CSpriteEditorImport<int64_t, const int64_t *> Mat4x4NormSqr65536;
  CSpriteEditorImport<CDC *, int64_t, int64_t, CTask *, uint8_t> DCNew;
  CSpriteEditorImport<void, CDC *, int64_t *> DCMat4x4Set;
  CSpriteEditorImport<int64_t, CDC *, int64_t, int64_t, int64_t, CDC *> GrBlot3;
  CSpriteEditorImport<uint8_t *, CDC *> DC2Sprite;
  CSpriteEditorImport<uint64_t, uint64_t> F64Sqrt, F64Sin, F64Cos;
  CSpriteEditorImport<uint64_t, uint64_t, uint64_t> F64Arg, F64Add, F64Div;
  CSpriteEditorImport<bool, CDC *, int64_t, int64_t, int64_t, int64_t, int64_t,
                      int64_t, GrLinePlotFn, int64_t, int64_t> Line;
  CSpriteEditorImport<int64_t, const uint8_t *> SpriteRecordStep;
  CSpriteEditorImport<int64_t, int64_t> SpriteElemQuedBaseSize;
};

static_assert(sizeof(CSpriteEditorImports) == 37 * sizeof(uint32_t) &&
              offsetof(CSpriteEditorImports, DCAlias) == 14 * sizeof(uint32_t) &&
              offsetof(CSpriteEditorImports, ScanMsg) == 20 * sizeof(uint32_t) &&
              offsetof(CSpriteEditorImports, Line) == 34 * sizeof(uint32_t) &&
              offsetof(CSpriteEditorImports, SpriteRecordStep) == 35 * sizeof(uint32_t));
extern "C" const CSpriteEditorImports *SpriteEditorImports();
