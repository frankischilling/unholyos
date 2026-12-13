#pragma once

#include "../../Kernel/KernelA.hpp"

extern "C" bool TextCharCpp(CTask *task, uint8_t allow_border, int64_t x,
                             int64_t y, uint32_t d);
extern "C" bool TextLenStrCpp(CTask *task, int64_t x, int64_t y, int64_t len,
                               uint32_t attr, const char *s);
extern "C" bool TextLenAttrStrCpp(CTask *task,int64_t x,int64_t y,int64_t len,
                                  const uint32_t *attr);
extern "C" bool TextLenAttrCpp(CTask *task, int64_t x, int64_t y, int64_t len,
                                uint32_t attr);
extern "C" void TextPrintCpp(CTask *task, int64_t x, int64_t y, int64_t attr,
                              const char *fmt, const uint64_t *args);
extern "C" void TextRectCpp(int64_t l, int64_t r, int64_t t, int64_t b, uint32_t d);
extern "C" void TextBorderCpp(CTask *task, int64_t l, int64_t r, int64_t t,
                                int64_t b, uint32_t attr, uint8_t solid);

bool GrPixelVisible(const CDC *dc, int64_t x, int64_t y, bool skip_top_task);
extern "C" uint64_t IsPixCovered0Cpp(CTask *task, int64_t x, int64_t y);
extern "C" uint64_t GrPlot0Cpp(CDC *dc, int64_t x, int64_t y);
extern "C" uint64_t GrPlotCpp(CDC *dc, int64_t x, int64_t y);
extern "C" bool GrPlot1(CDC *dc, int64_t x, int64_t y);
void GrNearest(CDC *dc, int64_t x, int64_t y);
void GrExtents(CDC *dc, int64_t left, int64_t top, int64_t right,
               int64_t bottom);
extern "C" bool GrPlot3BCpp(CDC *dc, int64_t x, int64_t y, int64_t z);
extern "C" bool GrPlot3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z);

inline bool GrThinOffscreen(const CDC &dc)
{
  return dc.thick < 2 && !dc.brush &&
         !(dc.flags & (DCF_TRANSFORMATION | DCF_SYMMETRY | DCF_SCRN_BITMAP |
                       DCF_LOCATE_NEAREST));
}

inline bool GrThinDirect(const CDC &dc)
{
  const auto color = dc.color;
  return !dc.depth_buf && dc.body &&
         !(dc.flags & (DCF_RECORD_EXTENTS | DCF_DONT_DRAW)) &&
         !(color.c1.rop & (ROPBF_DITHER | ROPBF_PROBABILITY_DITHER)) &&
         (color.c0.rop == ROPB_EQU || color.c0.rop == ROPB_MONO ||
          color.c0.rop == ROPB_XOR);
}

inline void GrThinPixel(uint8_t &dst, CColorROPU16 color)
{
  if (color.rop == ROPB_XOR)
    dst ^= color.color;
  else
    dst = color.color;
}

extern "C" int64_t GrFillCircleCpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                                   int64_t diameter);
extern "C" int64_t GrPeekCpp(CDC *dc, int64_t x, int64_t y);
// Set bit 7 of each nonzero byte. Masking first keeps carries in that byte.
inline uint64_t GrRayDiff(uint64_t word)
{
  constexpr uint64_t low = 0x7F7F7F7F7F7F7F7FULL;
  return (((word & low) + low) | word) & ~low;
}

extern "C" int64_t GrRayLenMinus(CDC *dc, int64_t x, int64_t y);
extern "C" int64_t GrRayLen(CDC *dc, int64_t *x1, int64_t y, int64_t z,
                            int32_t *db);
extern "C" int64_t GrFloodFillCpp(CDC *dc, int64_t x, int64_t y,
                                  bool not_color, int64_t z, int32_t *db);
extern "C" int64_t GrFloodFill3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                                   bool not_color);
extern "C" int64_t GrBlot3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                              CDC *img);
extern "C" int64_t *Mat4x4IdentEquCpp(int64_t *r);
extern "C" int64_t *Mat4x4IdentNewCpp(CTask *mem_task);
// Keep the 32.32 products modulo 2^64 until the signed high word is read.
[[gnu::always_inline]] inline CD3I64 Mat4x4MulXYZ(const int64_t *r, uint64_t x,
                                                  uint64_t y, uint64_t z = 0)
{
  return {int64_t(r[0] * x + r[1] * y + r[2] * z + r[3]) >> 32,
          int64_t(r[4] * x + r[5] * y + r[6] * z + r[7]) >> 32,
          int64_t(r[8] * x + r[9] * y + r[10] * z + r[11]) >> 32};
}

extern "C" void Mat4x4MulXYZCpp(const int64_t *r, int64_t *x, int64_t *y,
                               int64_t *z);
extern "C" int64_t *Mat4x4MulMat4x4NewCpp(const int64_t *m1, const int64_t *m2,
                                          CTask *mem_task);
extern "C" int64_t *Mat4x4MulMat4x4EquCpp(int64_t *dst, const int64_t *m1,
                                          const int64_t *m2);
extern "C" int64_t *Mat4x4RotXCpp(int64_t *m, uint64_t angle);
extern "C" int64_t *Mat4x4RotYCpp(int64_t *m, uint64_t angle);
extern "C" int64_t *Mat4x4RotZCpp(int64_t *m, uint64_t angle);
extern "C" int64_t *Mat4x4TranslationEquCpp(int64_t *r, int64_t x, int64_t y,
                                            int64_t z);
extern "C" void DCMat4x4SetCpp(CDC *dc, int64_t *r);
extern "C" int64_t *Mat4x4TranslationAddCpp(int64_t *r, int64_t x, int64_t y,
                                            int64_t z);
extern "C" void DCExtentsInitCpp(CDC *dc);
extern "C" int32_t *DCDepthBufAllocCpp(CDC *dc);
extern "C" void DCTransformHC(CDC *dc, int64_t *x, int64_t *y, int64_t *z);
extern "C" void DCTransformCpp(CDC *dc, int64_t *x, int64_t *y, int64_t *z);
extern "C" void DCLightingHC(CDC *dc, CD3I32 *p1, CD3I32 *p2, CD3I32 *p3,
                             uint32_t color);
extern "C" void DCLightingCpp(CDC *dc, CD3I32 *p1, CD3I32 *p2, CD3I32 *p3,
                              uint32_t color);
void DCTransformPoint(CDC &dc, CD3I64 &p);
extern "C" void DCThickScaleCpp(CDC *dc);
extern "C" void DCReflectCpp(CDC *dc, int64_t *x, int64_t *y, int64_t *z);
extern "C" uint64_t DCSymmetry3SetCpp(CDC *dc, int64_t x1, int64_t y1,
                                      int64_t z1, int64_t x2, int64_t y2,
                                      int64_t z2, int64_t x3, int64_t y3,
                                      int64_t z3);
extern "C" int64_t GrPeek0Cpp(CDC *dc, int64_t x, int64_t y);
extern "C" int64_t GrBlotCpp(CDC *dc, int64_t x, int64_t y, CDC *img);
void GrBindBitmapSource(CHashFun &blot,CHashFun &diff);
void GrBindBlot3Source(CHashFun &blot,CHashFun *transform);
void GrBindLineSource(CHashFun &line);
void GrBindFloodFillSource(CHashFun &fill);
bool GrBindDCSource(CHashTable *table);
CDC *DCAliasForDraw(CDC *dc,CTask *task,bool &dedicated_page);
void DCDelForDraw(CDC *dc,bool dedicated_page);
extern "C" uint8_t *GrBitMap4ToBitMap8(uint8_t *dst,const uint8_t *src,int64_t src_size,
                                       int64_t bkcolor);
extern "C" uint8_t *GrBitMap1ToBitMap8(uint8_t *dst, const uint8_t *src,
                                       int64_t src_size, int64_t bkcolor);
extern "C" CDC *DCScrnCaptureCpp(uint8_t include_zoom,CTask *task);
extern "C" CDC *DCCopyCpp(CDC *dc, CTask *task);
extern "C" CDC *DCDiffCpp(CDC *base, CDC *update);
extern "C" int64_t ScrnCastCDateDelta(uint64_t tS,uint64_t t0_tS);
extern "C" uint8_t *DCSaveCpp(CDC *dc, int64_t *size, int64_t dcsf_flags);
extern "C" CDC *GRReadCpp(const char *filename,CTask *task);
bool GRWriteFile(const char *filename, CDC *dc, int64_t dcsf_flags,
                 int64_t *size = nullptr);
extern "C" int64_t GRWriteCpp(const char *filename,CDC *dc,int64_t dcsf_flags);
extern "C" int64_t GrRectCpp(CDC *dc, int64_t x, int64_t y, int64_t w,
                             int64_t h);
extern "C" int64_t GrHLineCpp(CDC *dc, int64_t x1, int64_t x2, int64_t y,
                              int64_t z1, int64_t z2);
extern "C" int64_t GrVLineCpp(CDC *dc, int64_t x, int64_t y1, int64_t y2,
                              int64_t z1, int64_t z2);
extern "C" int64_t GrFillTri0Cpp(CDC *dc, const CD3I32 *p1, const CD3I32 *p2,
                                 const CD3I32 *p4);
extern "C" int64_t GrFillPoly3Cpp(CDC *dc, int64_t n, const CD3I32 *poly);
extern "C" int64_t GrRect3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                              int64_t w, int64_t h);
inline constexpr uint64_t GR_ARROW_WIDTH = 0x4006000000000000; // 2.75
extern "C" bool GrArrow3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                            int64_t x2, int64_t y2, int64_t z2,
                            uint64_t w = GR_ARROW_WIDTH, int64_t step = 1,
                            int64_t start = 0);
extern "C" uint64_t ClipLineCpp(int64_t *_x1, int64_t *_y1, int64_t *_x2,
                                int64_t *_y2, int64_t left, int64_t top,
                                int64_t right, int64_t bottom);
extern "C" void GrUpdateTextBGRow(uint8_t *dst,const uint32_t *src,int64_t cols,
                                  int64_t stride,const int64_t *colors,bool blink);
extern "C" void GrUpdateTextFGRow(uint8_t *dst, const uint32_t *src, int64_t cols,
                                  int64_t stride, int64_t pan, bool blink,
                                  const uint8_t *body, const uint8_t *end);
extern "C" uint8_t *GrZoomPlane(uint8_t *dst, const uint8_t *src,
                               const uint8_t *table, int64_t stride,
                               int64_t cols, int64_t rows,
                               int64_t zoom, int64_t tail);
extern "C" void GrUpdateLine64(volatile uint8_t **vga, const uint8_t **src,
                               size_t words, uint8_t **cache);
extern "C" void GrUpdateLine64FlushCache(volatile uint8_t **vga,
                                         const uint8_t **src, size_t words,
                                         uint8_t **cache);
extern "C" void DCBlotColor4(uint8_t *dst, const uint8_t *src, uint8_t *cache,
                             size_t groups);
extern "C" uint64_t GrLineCpp(CDC *dc, int64_t x1, int64_t y1, int64_t x2,
                              int64_t y2, int64_t step, int64_t start);
extern "C" bool GrLine3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                           int64_t x2, int64_t y2, int64_t z2, int64_t step,
                           int64_t start);

extern "C" bool GrEllipse3Cpp(CDC *dc, int64_t cx, int64_t cy, int64_t cz,
                              int64_t xr, int64_t yr, uint64_t rotation,
                              int64_t step, uint64_t start, uint64_t length);
extern "C" bool GrCircleCpp(CDC *dc, int64_t cx, int64_t cy, int64_t radius,
                            int64_t step, uint64_t start, uint64_t length);
extern "C" bool GrCircle3Cpp(CDC *dc, int64_t cx, int64_t cy, int64_t cz,
                             int64_t radius, int64_t step, uint64_t start,
                             uint64_t length);
extern "C" bool GrRegPoly3Cpp(CDC *dc, int64_t cx, int64_t cy, int64_t cz,
                              int64_t xr, int64_t yr, int64_t sides,
                              uint64_t rotation, int64_t step, uint64_t start,
                              uint64_t length);
extern "C" int64_t Gr2BSpline3Cpp(CDC *dc, const CD3I32 *ctrl, int64_t cnt,
                                  bool closed);
extern "C" bool Gr3BSpline3Cpp(CDC *dc, const CD3I32 *ctrl, int64_t cnt,
                               bool closed);
extern "C" void GrBorderCpp(CDC *dc, int64_t x1, int64_t y1, int64_t x2,
                            int64_t y2, int64_t step, int64_t start);
extern "C" CDC *DCExtCpp(CDC *dc, int64_t x1, int64_t y1, int64_t x2,
                         int64_t y2, CTask *task);

extern "C" int64_t GrPrintCpp(CDC *dc, int64_t x, int64_t y, const char *fmt,
                              int64_t argc, const uint64_t *argv);
extern "C" int64_t GrVPrintCpp(CDC *dc, int64_t x, int64_t y, const char *fmt,
                               int64_t argc, const uint64_t *argv);
extern "C" int64_t GrPutS(CDC *dc, int64_t x, int64_t y, const char *s);
extern "C" int64_t GrVPutS(CDC *dc, int64_t x, int64_t y, const char *s);
extern "C" int64_t GrPrint3Cpp(CDC *dc, int64_t x, int64_t y, int64_t z,
                               const char *fmt, int64_t argc,
                               const uint64_t *argv);
extern "C" bool GrTextBox3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                              const char *s, int64_t border);
extern "C" bool GrTextDiamond3Cpp(CDC *dc, int64_t x1, int64_t y1, int64_t z1,
                                  const char *s, int64_t border);

inline uint64_t AbsI64(int64_t n)
{
  return n < 0 ? -static_cast<uint64_t>(n) : n;
}

inline int64_t GrFixed32(int64_t n)
{
  return static_cast<uint64_t>(n) << 32;
}

using GrLinePlotFn = bool (*)(CDC *dc, int64_t x, int64_t y, int64_t z);
extern "C" bool Line(CDC *dc, int64_t x1, int64_t y1, int64_t z1, int64_t x2,
                     int64_t y2, int64_t z2, GrLinePlotFn fp_plot, int64_t step,
                     int64_t start);
bool Circle(CDC *dc, int64_t cx, int64_t cy, int64_t cz, int64_t radius,
            GrLinePlotFn fp_plot, int64_t step, uint64_t start, uint64_t length);
bool Ellipse(CDC *dc, int64_t cx, int64_t cy, int64_t cz, int64_t xr,
             int64_t yr, GrLinePlotFn fp_plot, uint64_t rotation, int64_t step,
             uint64_t start, uint64_t length);
bool RegPoly(CDC *dc, int64_t cx, int64_t cy, int64_t cz, int64_t xr,
             int64_t yr, int64_t sides, GrLinePlotFn fp_plot, uint64_t rotation,
             int64_t step, uint64_t start, uint64_t length);
bool Bezier2(CDC *dc, const CD3I32 *ctrl, GrLinePlotFn fp_plot, bool first = true);
bool Bezier3(CDC *dc, const CD3I32 *ctrl, GrLinePlotFn fp_plot, bool first = true);
bool BSpline2(CDC *dc, const CD3I32 *ctrl, int64_t cnt, GrLinePlotFn fp_plot,
              bool closed);
bool BSpline3(CDC *dc, const CD3I32 *ctrl, int64_t cnt, GrLinePlotFn fp_plot,
              bool closed);
