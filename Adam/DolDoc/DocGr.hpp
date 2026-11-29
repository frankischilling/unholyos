#pragma once

#include "../../Kernel/KernelA.hpp"

struct CTransformForm
{
  uint64_t x_scale, y_scale, z_scale;
  uint64_t theta_z, theta_y, theta_x;
  uint64_t x_offset, y_offset, z_offset;
};

static_assert(sizeof(CTransformForm) == 72 &&
              offsetof(CTransformForm, x_scale) == 0 &&
              offsetof(CTransformForm, y_scale) == 8 &&
              offsetof(CTransformForm, z_scale) == 16 &&
              offsetof(CTransformForm, theta_z) == 24 &&
              offsetof(CTransformForm, theta_y) == 32 &&
              offsetof(CTransformForm, theta_x) == 40 &&
              offsetof(CTransformForm, x_offset) == 48 &&
              offsetof(CTransformForm, y_offset) == 56 &&
              offsetof(CTransformForm, z_offset) == 64);
