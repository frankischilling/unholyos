#include "FileBMP.hpp"
#include "../../ABlkDev/ADskB.hpp"
#include "../../Gr/Gr.hpp"
#include "../../Gr/GrExt.hpp"

extern "C" uint64_t RandU32Cpp();

constexpr size_t BMP_HEADER_SIZE = offsetof(CFileBMP, palette);

static bool BMPDimensions(const CDC *dc)
{
  return dc && dc->body && dc->width > 0 && dc->height > 0 &&
         dc->width_internal >= dc->width;
}

static CFileBMP *BMPAlloc(CDC *dc, size_t size, size_t data_offset,
                          uint16_t bit_cnt)
{
  if (size > UINT32_MAX)
    return nullptr;
  auto *bmp = reinterpret_cast<CFileBMP *>(CAllocCpp(size, nullptr));
  if (!bmp)
    return nullptr;
  bmp->type = 0x4D42; // 'BM'
  bmp->planes = 1;
  bmp->data_offset = data_offset;
  bmp->header_size = BMP_HEADER_SIZE - offsetof(CFileBMP, header_size);
  bmp->width = dc->width;
  bmp->height = dc->height;
  bmp->bit_cnt = bit_cnt;
  if (bit_cnt == 4) {
    static_assert(COLORS_NUM == BMP_COLORS_NUM);
    CBGR48 palette[COLORS_NUM];
    GrPaletteGetCpp(palette);
    for (size_t i = 0; i < BMP_COLORS_NUM; i++)
      bmp->palette[i] = {uint8_t(palette[i].b >> 8), uint8_t(palette[i].g >> 8),
                         uint8_t(palette[i].r >> 8), 0};
  }
  return bmp;
}

extern "C" CFileBMP *BMP4ToCpp(CDC *dc)
{
  if (!BMPDimensions(dc))
    return nullptr;
  const size_t image_size = (size_t(dc->width) * dc->height) >> 1;
  auto *bmp = BMPAlloc(dc, sizeof(CFileBMP) + image_size, sizeof(CFileBMP), 4);
  if (!bmp)
    return nullptr;
  bmp->file_size = sizeof(CFileBMP) + image_size;
  bmp->image_size = image_size;
  auto *ptr = reinterpret_cast<uint8_t *>(bmp) + bmp->data_offset;
  for (int64_t y = dc->height - 1; y >= 0; y--) {
    const auto *src = dc->body + y * dc->width_internal;
    for (int64_t x = 0; x < (dc->width >> 1); x++, src += 2)
      *ptr++ = ((src[0] & 15) << 4) | (src[1] & 15);
  }
  return bmp;
}

extern "C" CFileBMP *BMPRLE4ToCpp(CDC *dc)
{
  if (!BMPDimensions(dc))
    return nullptr;
  auto *bmp =
      BMPAlloc(dc, sizeof(CFileBMP) + 2 * (size_t(dc->width) + 1) * dc->height,
               sizeof(CFileBMP), 4);
  if (!bmp)
    return nullptr;
  bmp->compression = 2;
  auto *start = reinterpret_cast<uint8_t *>(bmp) + bmp->data_offset;
  auto *ptr = start;
  for (int64_t y = dc->height - 1; y >= 0; y--) {
    const auto *src = dc->body + y * dc->width_internal;
    for (int64_t x = 0; x < dc->width;) {
      // BMPRLE4To forms the pair before checking for a one-pixel run.
      const bool next = x + 1 < dc->width_internal || y + 1 < dc->height;
      const uint8_t lo = next ? src[x + 1] & 15 : 0;
      const uint8_t hi = src[x] & 15;
      const uint8_t pattern = (hi << 4) | lo;
      int64_t cnt = x + 1 < dc->width ? 2 : 1;
      if (cnt == 2 && hi == lo)
        while (x + cnt < dc->width && cnt < UINT8_MAX &&
               (src[x + cnt] & 15) == lo)
          cnt++;
      x += cnt;
      *ptr++ = cnt;
      *ptr++ = pattern;
    }
    *ptr++ = 0;
    *ptr++ = 0;
  }
  bmp->image_size = ptr - start;
  bmp->file_size = sizeof(CFileBMP) + bmp->image_size;
  return bmp;
}

extern "C" CFileBMP *BMP24ToCpp(CDC *dc)
{
  if (!BMPDimensions(dc))
    return nullptr;
  const size_t image_size = size_t(dc->width) * dc->height * sizeof(CBGR24);
  auto *bmp = BMPAlloc(dc, BMP_HEADER_SIZE + image_size, BMP_HEADER_SIZE, 32);
  if (!bmp)
    return nullptr;
  bmp->file_size = BMP_HEADER_SIZE + image_size;
  bmp->image_size = image_size;
  auto *bgr = reinterpret_cast<CBGR24 *>(reinterpret_cast<uint8_t *>(bmp) +
                                         bmp->data_offset);
  for (int64_t y = dc->height - 1; y >= 0; y--) {
    const auto *src = dc->body + y * dc->width_internal;
    for (int64_t x = 0; x < dc->width; x++, bgr++) {
      uint8_t i = *src++, level = i & 8 ? 0xFF : 0x7F;
      bgr->b = i & BLUE ? level : 0;
      bgr->g = i & GREEN ? level : 0;
      bgr->r = i & RED ? level : 0;
    }
  }
  return bmp;
}

extern "C" int64_t BMPWriteCpp(const char *filename, CDC *dc, int64_t bits)
{
  CFileBMP *bmp = nullptr;
  if (bits == 4) {
    if (filename && !IsDotZCpp(filename))
      bmp = BMPRLE4ToCpp(dc);
    if (bmp && bmp->file_size >
                   sizeof(CFileBMP) + ((size_t(dc->width) * dc->height) >> 1)) {
      Free(bmp);
      bmp = nullptr;
    }
    if (!bmp)
      bmp = BMP4ToCpp(dc);
  } else if (bits == 24)
    bmp = BMP24ToCpp(dc);
  else
    PutS("Format Not Supported.\n");
  if (!bmp)
    return 0;
  const int64_t size = bmp->file_size;
  if (filename)
    FileWriteCpp(filename, reinterpret_cast<const uint8_t *>(bmp), size, 0, 0);
  Free(bmp);
  return size;
}

static int64_t BMPSqr(int64_t x)
{
  return x * x;
}

extern "C" uint8_t *BMPPaletteNewCpp(const CFileBMP *bmp)
{
  auto *res = CAllocCpp(BMP_COLORS_NUM, nullptr);
  if (!res)
    return nullptr;
  const auto *src = bmp->palette;
  CBGR48 palette[COLORS_NUM];
  GrPaletteGetCpp(palette);
  for (size_t i = 0; i < BMP_COLORS_NUM; i++) {
    int64_t best_score = INT64_MAX;
    for (size_t j = 0; j < COLORS_NUM; j++) {
      auto score = BMPSqr(src[i].r - (palette[j].r >> 8)) +
                   BMPSqr(src[i].g - (palette[j].g >> 8)) +
                   BMPSqr(src[i].b - (palette[j].b >> 8));
      if (score < best_score) {
        res[i] = j;
        best_score = score;
      }
    }
  }
  return res;
}

uint8_t ms_paint_palette[BMP_COLORS_NUM] = {
    0, 4, 2, 6, 1, 5, 3, 8, 7, 12, 10, 14, 9, 13, 11, 15};

static uint8_t BMP24Color(const uint8_t *ptr, bool dither_probability)
{
  const uint8_t b = ptr[0], g = ptr[1], r = ptr[2];
  const auto power = BMPSqr(r) + BMPSqr(g) + BMPSqr(b);
  if (dither_probability) {
    const uint32_t k = RandU32Cpp();
    return (power >= 3 * BMPSqr(uint8_t(k)) ? 8 : 0) |
           (r >= uint8_t(k >> 8) ? RED : 0) |
           (g >= uint8_t(k >> 16) ? GREEN : 0) |
           (b >= uint8_t(k >> 24) ? BLUE : 0);
  }
  const bool bright = power >= BMPSqr(0x80);
  const uint8_t threshold = bright ? 0x80 : 0x40;
  return (bright ? 8 : 0) | (r >= threshold ? RED : 0) |
         (g >= threshold ? GREEN : 0) | (b >= threshold ? BLUE : 0);
}

extern "C" int64_t BMP24ColorCpp(const CBGR24 *ptr, uint8_t dither_probability)
{
  return BMP24Color(reinterpret_cast<const uint8_t *>(ptr), dither_probability);
}

static bool BMPRLE4Read(CDC *dc, const uint8_t *ptr, const uint8_t *end,
                        const uint8_t *palette_map)
{
  for (int64_t i = dc->height - 1; i >= 0; i--) {
    auto *dst = dc->body + i * dc->width_internal;
    int64_t j = 0;
    for (;;) {
      if (end - ptr < 2)
        return false;
      uint8_t cnt = *ptr++, pattern = *ptr++;
      // TempleOS ends a row on a zero count and skips the second byte.
      if (!cnt)
        break;
      // GrPlot clips overlong runs but still updates the drawing color.
      const int64_t left = dc->width - j;
      const int64_t n = cnt < left ? cnt : left;
      dc->color.c0.color = palette_map[pattern & 15];
      if (cnt == 2 && (pattern >> 4) != (pattern & 15)) {
        if (n == 2)
          dst[j + 1] = dc->color.c0.color;
        dc->color.c0.color = palette_map[pattern >> 4];
        if (n)
          dst[j] = dc->color.c0.color;
      } else if (n)
        MemSet(dst + j, dc->color.c0.color, n);
      j += n;
    }
  }
  return true;
}

extern "C" CDC *BMPReadCpp(const char *filename, uint8_t dither_probability,
                           uint8_t use_ms_paint_palette)
{
  size_t size;
  auto *buf = FileReadCpp(filename, &size, nullptr);
  if (!buf)
    return nullptr;
  const auto *bmp = reinterpret_cast<const CFileBMP *>(buf);
  if (size < BMP_HEADER_SIZE || !bmp->width || bmp->width >= INT32_MAX ||
      !bmp->height || bmp->height >= INT32_MAX || bmp->data_offset > size) {
    PutS("Invalid BMP File\n");
    Free(buf);
    return nullptr;
  }
  const bool indexed = bmp->bit_cnt == 4;
  if (!indexed && bmp->bit_cnt != 24 && bmp->bit_cnt < 32) {
    PutS("Format Not Supported.\n");
    Free(buf);
    return nullptr;
  }
  const bool rle = indexed && bmp->compression == 2;
  const size_t w = bmp->width, h = bmp->height;
  const size_t step = bmp->bit_cnt == 24 ? 3 : 4;
  const size_t stride =
      indexed ? ((w + 7) & ~size_t(7)) / 2 : ((w * step + 3) & ~size_t(3));
  auto *ptr = buf + bmp->data_offset;
  const size_t bytes = size - bmp->data_offset;
  CDC *res = nullptr;
  if ((rle ? h <= bytes / 2 : h <= bytes / stride) &&
      (!indexed || use_ms_paint_palette || size >= sizeof(CFileBMP)))
    res = DCNewCpp(w, h, nullptr, false);
  if (res && indexed) {
    auto *map = use_ms_paint_palette ? ms_paint_palette : BMPPaletteNewCpp(bmp);
    if (!map || (rle && !BMPRLE4Read(res, ptr, buf + size, map))) {
      DCDelCpp(res);
      res = nullptr;
    } else if (!rle) {
      // A new DC has an unclipped EQU bitmap. GrPlot leaves padding clear
      // but the high nibble of the final pair still sets res->color.
      for (int64_t i = h - 1; i >= 0; i--, ptr += stride) {
        auto *dst = res->body + i * res->width_internal;
        for (size_t j = 0; j < w / 2; j++) {
          dst[2 * j] = map[ptr[j] >> 4];
          dst[2 * j + 1] = map[ptr[j] & 15];
        }
        if (w & 1)
          dst[w - 1] = map[ptr[w / 2] >> 4];
        res->color.c0.color = map[ptr[stride - 1] >> 4];
      }
    }
    if (!use_ms_paint_palette)
      Free(map);
  } else if (res) {
    for (int64_t i = h - 1; i >= 0; i--, ptr += stride) {
      auto *dst = res->body + i * res->width_internal;
      for (size_t j = 0; j < w; j++)
        dst[j] = BMP24Color(ptr + j * step, dither_probability);
    }
    res->color.c0.color = res->body[w - 1];
  }
  if (!res)
    PutS("Invalid BMP File\n");
  Free(buf);
  return res;
}

extern "C" void DocBMPCpp(CDoc *doc, const char *filename,
                          uint8_t dither_probability,
                          uint8_t use_ms_paint_palette)
{
  auto *dc = BMPReadCpp(filename, dither_probability, use_ms_paint_palette);
  if (!dc)
    return;
  auto *elems = DC2SpriteCpp(dc);
  if (elems)
    DocSpriteCpp(doc, elems, nullptr);
  Free(elems);
  DCDelCpp(dc);
}

extern "C" int64_t BMPScrnCaptureCpp(const char *filename, int64_t bits,
                                     uint8_t include_zoom)
{
  auto *dc = DCScrnCaptureCpp(include_zoom, nullptr);
  const auto size = dc ? BMPWriteCpp(filename, dc, bits) : 0;
  DCDelCpp(dc);
  return size;
}

extern "C" int64_t GR2BMPLstCpp(const char *files_find_mask,
                                const char *fu_flags, const char *out_print_fmt,
                                uint64_t fps)
{
  const auto step = F64ToI64(F64DivBits(F64FromI64(49710), fps), 0x0C00);
  if (!files_find_mask || !out_print_fmt || step <= 0)
    return 0;
  auto *base = DCNewCpp(GR_WIDTH, GR_HEIGHT, nullptr, false);
  if (!base)
    return 0;
  int64_t res = 0, cdt = INT64_MIN;
  const auto flags = FileUtilityFlags("+f+F", fu_flags);
  auto *tmpde1 = FilesFindCpp(files_find_mask, flags & FUG_FILES_FIND);
  auto &progress = sys_progresses[0];
  progress.max = LinkedLstCntCpp(tmpde1);
  bool done = false;
  for (auto *tmpde = tmpde1; tmpde; tmpde = tmpde->next) {
    auto *dc = GRReadCpp(tmpde->full_name, nullptr);
    if (!dc)
      break;
    GrBlotCpp(base, dc->x0, dc->y0, dc);
    const int64_t frame = dc->cdt;
    DCDelCpp(dc);
    if (cdt == INT64_MIN)
      cdt = frame;
    while (!done && cdt <= frame) {
      const uint64_t i = res++;
      auto *st = MStrPrintCpp(out_print_fmt, 1, &i);
      if (st)
        BMPWriteCpp(st, base, 4);
      Free(st);
      done = cdt > INT64_MAX - step;
      if (!done)
        cdt += step;
    }
    if (flags & FUF_DEL) {
      const auto old_silent = SilentCpp(true);
      DelCpp(tmpde->full_name, false, false, true);
      SilentCpp(old_silent);
    }
    progress.val++;
  }
  progress.val = progress.max = 0;
  DirTreeDelCpp(tmpde1);
  DCDelCpp(base);
  return res;
}
