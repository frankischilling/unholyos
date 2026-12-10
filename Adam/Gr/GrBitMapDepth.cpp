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
  const uint64_t ink_word=uint64_t(ink)*0x0001000100010001;
  int64_t result=0;
  // Each pair has independent signed depth lanes. Group eight pixels when
  // every lane passes or fails; mixed groups retain the individual stores.
  auto pass_pair=[&](const int32_t *p) {
    uint64_t old;
    __builtin_memcpy(&old,p,sizeof(old));
    return ((old|sign)-depth_pair)&~old&sign;
  };
  auto plot_pair=[&](uint64_t pass,int32_t *p,uint8_t *dst) {
    if (pass==sign) {
      __builtin_memcpy(p,&depth_pair,sizeof(depth_pair));
      __builtin_memcpy(dst,&ink,sizeof(ink));
      result+=2;
    } else if (pass) {
      const auto i=pass>>63;
      p[i]=value;
      dst[i]=color.c0.color;
      result++;
    }
  };
  for (;count>=8;count-=8,pixels+=8,depth+=8) {
    const auto a=pass_pair(depth),b=pass_pair(depth+2),
               c=pass_pair(depth+4),d=pass_pair(depth+6);
    if ((a&b&c&d)==sign) {
      __builtin_memcpy(depth,&depth_pair,sizeof(depth_pair));
      __builtin_memcpy(depth+2,&depth_pair,sizeof(depth_pair));
      __builtin_memcpy(depth+4,&depth_pair,sizeof(depth_pair));
      __builtin_memcpy(depth+6,&depth_pair,sizeof(depth_pair));
      __builtin_memcpy(pixels,&ink_word,sizeof(ink_word));
      result+=8;
    } else if (a|b|c|d) {
      plot_pair(a,depth,pixels);
      plot_pair(b,depth+2,pixels+2);
      plot_pair(c,depth+4,pixels+4);
      plot_pair(d,depth+6,pixels+6);
    }
  }
  for (;count>=2;count-=2,pixels+=2,depth+=2) {
    plot_pair(pass_pair(depth),depth,pixels);
  }
  if (count && value<=*depth) {
    *depth=value;
    *pixels=color.c0.color;
    result++;
  }
  return result;
}
