#pragma once

#include "../../../Kernel/KernelA.hpp"

constexpr size_t BMP_COLORS_NUM = 16;
extern uint8_t ms_paint_palette[BMP_COLORS_NUM];

struct [[gnu::packed]] CFileBMP
{
  uint16_t type;
  uint32_t file_size;
  uint32_t reserved;
  uint32_t data_offset;

  uint32_t header_size;
  uint32_t width;
  uint32_t height;
  uint16_t planes;
  uint16_t bit_cnt;
  uint32_t compression;
  uint32_t image_size;
  uint32_t x_pixs_per_meter;
  uint32_t y_pixs_per_meter;
  uint32_t colors_used;
  uint32_t important_colors;

  // The HolyC U0 end field shares the offset of the palette.
  CBGR24 palette[BMP_COLORS_NUM];
};

static_assert(sizeof(CFileBMP) == 118 && offsetof(CFileBMP, type) == 0 &&
              offsetof(CFileBMP, file_size) == 2 &&
              offsetof(CFileBMP, reserved) == 6 &&
              offsetof(CFileBMP, data_offset) == 10 &&
              offsetof(CFileBMP, header_size) == 14 &&
              offsetof(CFileBMP, width) == 18 &&
              offsetof(CFileBMP, height) == 22 &&
              offsetof(CFileBMP, planes) == 26 &&
              offsetof(CFileBMP, bit_cnt) == 28 &&
              offsetof(CFileBMP, compression) == 30 &&
              offsetof(CFileBMP, image_size) == 34 &&
              offsetof(CFileBMP, x_pixs_per_meter) == 38 &&
              offsetof(CFileBMP, y_pixs_per_meter) == 42 &&
              offsetof(CFileBMP, colors_used) == 46 &&
              offsetof(CFileBMP, important_colors) == 50 &&
              offsetof(CFileBMP, palette) == 54);
