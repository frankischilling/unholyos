#include "../../Kernel/KernelB.hpp"
#include "GrExt.hpp"

extern "C" {
uintptr_t gr_hline_source;
void GrHLineGuestHC();
}

void GrBindHLineSource(CHashFun &line)
{
  auto *guest=reinterpret_cast<uint8_t *>(GrHLineGuestHC);
  if (line.exe_addr!=guest) {
    __atomic_store_n(&gr_hline_source,reinterpret_cast<uintptr_t>(line.exe_addr),
                     __ATOMIC_RELEASE);
    line.exe_addr=guest;
  }
}

extern "C" int64_t GrHLineFlatCpp(CDC *dc,int64_t x1,int64_t x2,int64_t y,int64_t z)
{
  if (!dc || !dc->body || !dc->depth_buf ||
      (dc->flags&(DCF_SCRN_BITMAP|DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS|DCF_DONT_DRAW)) ||
      __atomic_load_n(&mp_cnt,__ATOMIC_RELAXED)!=1)
    return -1;
  const auto color=dc->color;
  if ((color.c0.rop!=ROPB_EQU && color.c0.rop!=ROPB_MONO) ||
      (color.c1.rop&(ROPBF_DITHER|ROPBF_PROBABILITY_DITHER)))
    return -1;
  if (x2<x1) {
    const auto x=x1;
    x1=x2;
    x2=x;
  }
  if (int64_t(uint64_t(x2)-x1)<0)
    return -1;
  if (y<0 || y>=dc->height || x2<0 || x1>=dc->width)
    return 0;
  if (x1<0)
    x1=0;
  if (x2>=dc->width)
    x2=dc->width-1;
  auto count=x2-x1+1;
  if (count<8)
    return -1;
  const auto offset=y*dc->width_internal+x1;
  auto *pixels=dc->body+offset;
  auto *depth=dc->depth_buf+offset;
  const auto pixel_addr=reinterpret_cast<uintptr_t>(pixels);
  const auto depth_addr=reinterpret_cast<uintptr_t>(depth);
  if (pixel_addr<depth_addr ? depth_addr-pixel_addr<uint64_t(count)
       : (pixel_addr-depth_addr)/sizeof(*depth)<uint64_t(count))
    return -1;
  const auto value=int32_t(z);
  if (value<0)
    return 0;

  constexpr uint64_t sign=0x8000000080000000;
  const uint64_t depth_pair=uint64_t(value)*0x100000001;
  const uint16_t ink=uint16_t(color.c0.color)*0x101;
  int64_t result=0;
  for (;count>=2;count-=2,pixels+=2,depth+=2) {
    uint64_t old;
    __builtin_memcpy(&old,depth,sizeof(old));
    // The set sign bits keep each subtraction inside its own 32-bit lane.
    const auto pass=((old|sign)-depth_pair)&~old&sign;
    if (pass==sign) {
      __builtin_memcpy(depth,&depth_pair,sizeof(depth_pair));
      __builtin_memcpy(pixels,&ink,sizeof(ink));
      result+=2;
    } else if (pass) {
      const auto i=pass>>63;
      depth[i]=value;
      pixels[i]=color.c0.color;
      result++;
    }
  }
  if (count && value<=*depth) {
    *depth=value;
    *pixels=color.c0.color;
    result++;
  }
  return result;
}
