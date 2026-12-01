#pragma once

#include "../../Kernel/KernelA.hpp"

struct CTemplateCSSlider
{
  CTemplateCSSlider *next, *last;
  char *name;
  int64_t num;
};

struct CTemplateCS
{
  CTemplateCSSlider *next_slider, *last_slider;
  int64_t num_sliders, range, spacing, border;
  char *glbl_name;
};

static_assert(sizeof(CTemplateCSSlider) == 32 &&
              offsetof(CTemplateCSSlider, name) == 16 &&
              sizeof(CTemplateCS) == 56 && offsetof(CTemplateCS, range) == 24 &&
              offsetof(CTemplateCS, glbl_name) == 48);

extern "C" void TemplateCtrlSliderEmitCpp(CDoc *target, const CTemplateCS *m);
