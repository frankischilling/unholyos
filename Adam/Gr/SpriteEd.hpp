#pragma once

#include "Gr.hpp"

constexpr int64_t SPE_ABORT = -1, SPE_EXIT = 0, SPE_CONT = 1;
constexpr int64_t SPED_SEL_UNSEL_ALL = 0, SPED_SEL = 2, SPED_SEL_RECTS = 3,
                  SPED_UNSEL = 4, SPED_UNSEL_RECTS = 5, SPED_SHIFT_PTS = 6,
                  SPED_SHIFT_RECTS = 7, SPED_SHIFT_SEL = 8,
                  SPED_TRANSFORM_SEL = 9, SPED_SET_ORIGIN = 10,
                  SPED_SHIFT_SUB_ORIGIN = 11, SPED_TEXT_ED = 12,
                  SPED_INS_CLIP = 13, SPED_MAIN_MENU = 14, SPED_EXIT = 15;

CSprite *SpriteSetSettings(CSprite *head, int64_t elem_num,
                           int64_t *_xx = nullptr, int64_t *_yy = nullptr);
void SpriteQueDel(CSprite *head);
CSprite *Sprite2SpriteQue(const uint8_t *elems, size_t available);
extern "C" void SpriteEdUpdateCpp(CDoc *doc, CDocEntry *doc_ce, CSprite *head);
extern "C" bool SpriteEdTextCpp(CSprite **_head, int64_t *_cur_elem_num);
extern "C" int64_t SpriteEdCpp(CDoc *doc, CDocEntry *doc_ce, int64_t x, int64_t y,
                               CSprite **_head, int64_t *_cur_elem_num);

CTask *SpriteSideBarStart(CSprite **_head, int64_t *_cur_elem_num);
void SpriteSideBarStop(CTask *task, CSprite **_head, int64_t *_cur_elem_num);

// System V calls from the loaded sprite editor to the resident Adam services.
struct CSpriteEditorImports
{
  CTaskSettings *(*SettingsPush)(CTask *, int64_t);
  void (*SettingsPop)(CTask *, int64_t);
  uint64_t (*AutoComplete)(uint8_t);
  void (*Refresh)(int64_t, uint8_t);
  void (*DocDataFmt)(CDoc *, CDocEntry *, int64_t);
  CDocEntryBase *(*DocSprite)(CDoc *, const uint8_t *, const char *);
  void (*DocBinsValidate)(CDoc *);
  uint8_t *(*MAllocIdent)(const void *, void *);
  char *(*SpriteElem2Summary)(const CSprite *);
  void (*DocClear)(CDoc *, uint8_t);
  bool (*DocHighlightCursor)(bool, CDoc *);
  uint64_t (*TaskValidate)(CTask *);
  uint64_t (*View)();
  CDoc *(*DocPut)(CTask *);
};

static_assert(sizeof(CSpriteEditorImports) == 14 * sizeof(uintptr_t));
extern "C" const CSpriteEditorImports *SpriteEditorImports();
