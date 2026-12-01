#pragma once

#include "SpriteEd.hpp"

struct CSpriteBitMapExtents
{
  int64_t x1, y1, x2, y2;
};

int64_t SpriteBitMapEd(CDocEntry *doc_e, CDC *dc, CSpriteBitMapExtents &extents,
                       CDC *&img, uint32_t bkcolor);
int64_t SpritePopUpRange(int64_t lo, int64_t hi, const char *header);

extern "C" int64_t SpritePopUpColor(const char *header,
                                    uint8_t allow_transparent,
                                    uint8_t allow_dft);
extern "C" int64_t SpritePopUpColorDither(const char *header);
extern "C" char *PopUpGetStrCpp(const char *header);
extern "C" decltype(DCExtCpp) SpriteDCExt;
extern "C" decltype(DCScrnCaptureCpp) SpriteDCScrnCapture;
extern "C" decltype(GrPeekCpp) SpriteGrPeek;
extern "C" decltype(GrLine3Cpp) SpriteGrLine3;
extern "C" decltype(GrArrow3Cpp) SpriteGrArrow3;
extern "C" decltype(GrCircle3Cpp) SpriteGrCircle3;
extern "C" decltype(GrTextBox3Cpp) SpriteGrTextBox3;
extern "C" decltype(GrTextDiamond3Cpp) SpriteGrTextDiamond3;
extern "C" int64_t SpriteDCColorChg(CDC *dc, int64_t src_color,
                                    int64_t dst_color);
