#include "MakeAdam.hpp"

static_assert(sizeof(Complex) == 16 && offsetof(Complex, x) == 0 &&
              offsetof(Complex, y) == 8);

extern "C" {
uint64_t AMathArg(uint64_t x, uint64_t y);
uint64_t AMathMag(uint64_t x, uint64_t y);
uint64_t AMathCos(uint64_t mag, uint64_t arg);
uint64_t AMathSin(uint64_t mag, uint64_t arg);
}

// Keep the order of stores when the caller passes the same output twice.
extern "C" void R2PCpp(uint64_t *_mag, uint64_t *_arg, uint64_t x, uint64_t y)
{
  if (_arg)
    *_arg = AMathArg(x, y);
  if (_mag)
    *_mag = AMathMag(x, y);
}

extern "C" void P2RCpp(uint64_t *_x, uint64_t *_y, uint64_t mag, uint64_t arg)
{
  if (_x)
    *_x = AMathCos(mag, arg);
  if (_y)
    *_y = AMathSin(mag, arg);
}

// Wrap and the inverse and hyperbolic functions keep live x87 intermediates
// across operations in AMath.asm.
extern "C" uint64_t DistSqrI64Cpp(uint64_t x1, uint64_t y1, uint64_t x2,
                                  uint64_t y2)
{
  const auto dx = x1 - x2, dy = y1 - y2;
  return dx * dx + dy * dy;
}

// CPoly uses the same x87 operations as the HolyC entries in AMath.asm.
extern "C" Complex *CSubCpp(Complex *diff, const Complex *n1,
                            const Complex *n2);
extern "C" Complex *CMulCpp(Complex *prod, const Complex *n1,
                            const Complex *n2);

extern "C" Complex *CDivCpp(Complex *quot, const Complex *n1, const Complex *n2)
{
  uint64_t m1, arg1, m2, arg2;
  R2PCpp(&m1, &arg1, n1->x, n1->y);
  R2PCpp(&m2, &arg2, n2->x, n2->y);
  m1 = F64DivBits(m1, m2);
  arg1 = F64SubBits(arg1, arg2);
  quot->x = AMathCos(m1, arg1);
  quot->y = AMathSin(m1, arg1);
  return quot;
}

extern "C" Complex *CCopyCpp(Complex *dst, const Complex *src)
{
  dst->x = src->x;
  dst->y = src->y;
  return dst;
}

extern "C" Complex *CEquCpp(Complex *dst, uint64_t x, uint64_t y)
{
  dst->x = x;
  dst->y = y;
  return dst;
}

extern "C" Complex *CPolyCpp(Complex *dst, int64_t n, const Complex *zeros,
                             const Complex *x)
{
  Complex n1, n2;
  if (n > 0) {
    CSubCpp(dst, x, &zeros[0]);
    for (int64_t i = 1; i < n; i++) {
      CCopyCpp(&n1, dst);
      CMulCpp(dst, &n1, CSubCpp(&n2, x, &zeros[i]));
    }
  } else
    CEquCpp(dst, 0x3FF0000000000000, 0);
  return dst;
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
