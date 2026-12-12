#include "MakeAdam.hpp"

static_assert(sizeof(Complex) == 16 && offsetof(Complex, x) == 0 &&
              offsetof(Complex, y) == 8);

// AMath.asm preserves the x87 intermediates and the result registers of
// the floating-point and complex entries from Adam/AMath.HC.
extern "C" uint64_t DistSqrI64Cpp(uint64_t x1, uint64_t y1, uint64_t x2,
                                  uint64_t y2)
{
  const auto dx = x1 - x2, dy = y1 - y2;
  return dx * dx + dy * dy;
}

extern "C" {
void R2PGuestHC(), P2RGuestHC(), WrapGuestHC(), DistSqrI64GuestHC();
void ASinGuestHC(), ACosGuestHC(), SinhGuestHC(), CoshGuestHC();
void CAddGuestHC(), CSubGuestHC(), CMulGuestHC(), CDivGuestHC();
void CScaleGuestHC(), CCopyGuestHC(), CEquGuestHC(), CPolyGuestHC();
}

const CAdamAdapter adam_math_adapters[16]{
    {"R2P", 4, R2PGuestHC},       {"P2R", 4, P2RGuestHC},
    {"Wrap", 2, WrapGuestHC},     {"DistSqrI64", 4, DistSqrI64GuestHC},
    {"ASin", 1, ASinGuestHC},     {"ACos", 1, ACosGuestHC},
    {"Sinh", 1, SinhGuestHC},     {"Cosh", 1, CoshGuestHC},
    {"CAdd", 3, CAddGuestHC},     {"CSub", 3, CSubGuestHC},
    {"CMul", 3, CMulGuestHC},     {"CDiv", 3, CDivGuestHC},
    {"CScale", 2, CScaleGuestHC}, {"CCopy", 2, CCopyGuestHC},
    {"CEqu", 3, CEquGuestHC},     {"CPoly", 4, CPolyGuestHC}};
