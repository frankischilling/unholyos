#include "../../Kernel/KernelB.hpp"
#include "GrExt.hpp"
#include "MakeGr.hpp"

extern "C" {
uintptr_t gr_hline_source;
uintptr_t gr_vline_source;
void GrHLineGuestHC();
void GrVLineGuestHC();
}

bool GrStageDepthLineSources(CHashTable *table,CGrStartup &startup)
{
  const char *names[]{"GrHLine","GrVLine"};
  uintptr_t *sources[]{&gr_hline_source,&gr_vline_source};
  void (*entries[])(){GrHLineGuestHC,GrVLineGuestHC};
  CHashFun *lines[2];
  for (unsigned i=0;i<2;i++) {
    lines[i]=reinterpret_cast<CHashFun *>(HashSingleTableFind(names[i],table,HTT_FUN));
    if (!lines[i] || !lines[i]->exe_addr || !lines[i]->cls.sym.dbg_info ||
        lines[i]->arg_cnt!=6 || lines[i]->exe_addr==reinterpret_cast<uint8_t *>(entries[i]))
      return false;
  }
  for (unsigned i=0;i<2;i++) {
    auto *line=lines[i];
    startup.depth_lines[i]={line,line->exe_addr,
                            __atomic_load_n(sources[i],__ATOMIC_ACQUIRE)};
    __atomic_store_n(sources[i],reinterpret_cast<uintptr_t>(line->exe_addr),__ATOMIC_RELEASE);
    line->exe_addr=reinterpret_cast<uint8_t *>(entries[i]);
  }
  return true;
}

void GrUnstageDepthLineSources(const CGrStartup &startup)
{
  uintptr_t *sources[]{&gr_hline_source,&gr_vline_source};
  for (unsigned i=0;i<2;i++) {
    const auto &binding=startup.depth_lines[i];
    if (binding.fun) {
      binding.fun->exe_addr=binding.original;
      __atomic_store_n(sources[i],binding.previous_source,__ATOMIC_RELEASE);
    }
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

static int64_t GrDepthSpanCpp(CDC *dc,int64_t first,int64_t last,
                              int64_t across,int64_t z1,int64_t z2,bool vertical)
{
  if (!dc || !dc->body || !dc->depth_buf ||
      (dc->flags&(DCF_SCRN_BITMAP|DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS|DCF_DONT_DRAW)) ||
      __atomic_load_n(&mp_cnt,__ATOMIC_RELAXED)!=1)
    return -1;
  const auto color=dc->color;
  if ((color.c0.rop!=ROPB_EQU && color.c0.rop!=ROPB_MONO) ||
      (color.c1.rop&(ROPBF_DITHER|ROPBF_PROBABILITY_DITHER)) ||
      dc->width<=0 || dc->height<=0 || dc->width_internal<dc->width ||
      dc->width_internal>INT32_MAX || dc->height>INT32_MAX)
    return -1;
  if (last<first) {
    auto temp=first;
    first=last;
    last=temp;
    temp=z1;
    z1=z2;
    z2=temp;
  }
  const auto dist=int64_t(uint64_t(last)-first);
  if (dist<0)
    return -1;
  const int64_t limit=vertical?dc->height:dc->width;
  const int64_t across_limit=vertical?dc->width:dc->height;
  if (across<0 || across>=across_limit || last<0 || first>=limit)
    return 0;
  // Retain the reference's signed 32.32 slope and unclipped starting depth.
  const auto dz=dist?int64_t((uint64_t(z2)-z1)<<32)/dist:0;
  auto z=uint64_t(z1)<<32;
  if (first<0) {
    z-=uint64_t(first)*dz;
    first=0;
  }
  if (last>=limit)
    last=limit-1;
  const auto count=last-first+1;
  const int64_t stride=vertical?dc->width_internal:1;
  const auto offset=vertical?first*dc->width_internal+across:
                             across*dc->width_internal+first;
  auto *pixels=dc->body+offset;
  auto *depth=dc->depth_buf+offset;
  const auto pixel_addr=reinterpret_cast<uintptr_t>(pixels);
  const auto depth_addr=reinterpret_cast<uintptr_t>(depth);
  const auto extent=uint64_t(count-1)*stride+1;
  if (pixel_addr<depth_addr ? depth_addr-pixel_addr<extent
       : (pixel_addr-depth_addr)/sizeof(*depth)<extent)
    return -1;
  int64_t result=0;
  for (int64_t n=0,i=0;n<count;n++,i+=stride,z+=uint64_t(dz)) {
    const auto value=int32_t(z>>32);
    if (value>=0 && value<=depth[i]) {
      depth[i]=value;
      pixels[i]=color.c0.color;
      result++;
    }
  }
  return result;
}

// Window meshes use probability dithering, so the solid offscreen paths
// cannot serve them. Use the general native span for ordinary geometry,
// retaining the original HolyC path for unusual contexts or modes.
static bool GrDepthMeshSpan(CDC *dc,int64_t a,int64_t b,int64_t across)
{
  if (!dc || !dc->body || !dc->depth_buf ||
      (dc->flags&(DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS|DCF_DONT_DRAW)) ||
      __atomic_load_n(&mp_cnt,__ATOMIC_RELAXED)!=1 ||
      dc->width<=0 || dc->height<=0 || dc->width_internal<dc->width ||
      dc->width_internal>32767 || dc->height>32767 ||
      (dc->color.c0.rop!=ROPB_EQU && dc->color.c0.rop!=ROPB_MONO))
    return false;
  const auto extent=uint64_t(dc->width_internal)*dc->height;
  const auto p=reinterpret_cast<uintptr_t>(dc->body);
  const auto d=reinterpret_cast<uintptr_t>(dc->depth_buf);
  if (p<d ? d-p<extent : (p-d)/sizeof(int32_t)<extent)
    return false;
  if (dc->flags&DCF_SCRN_BITMAP) {
    const auto *t=dc->win_task;
    auto bounded=[](int64_t n) { return n>=INT32_MIN && n<=INT32_MAX; };
    return t && t->pix_left>=0 && t->pix_top>=0 &&
           t->pix_right>=t->pix_left && t->pix_right<dc->width &&
           t->pix_bottom>=t->pix_top && t->pix_bottom<dc->height &&
           bounded(t->scroll_x) && bounded(t->scroll_y) &&
           bounded(a) && bounded(b) && bounded(across);
  }
  return (dc->color.c1.rop&ROPBF_PROBABILITY_DITHER) &&
         a>=INT32_MIN && a<=INT32_MAX && b>=INT32_MIN && b<=INT32_MAX;
}

extern "C" int64_t GrHLineGuestCpp(CDC *dc,int64_t x1,int64_t x2,int64_t y,
                                    int64_t z1,int64_t z2)
{
  if (dc && (dc->flags&DCF_SCRN_BITMAP || dc->color.c1.rop&ROPBF_PROBABILITY_DITHER) &&
      GrDepthMeshSpan(dc,x1,x2,y))
    return GrHLineCpp(dc,x1,x2,y,z1,z2);
  if (z1==z2)
    return GrHLineFlatCpp(dc,x1,x2,y,z1);
  return GrDepthSpanCpp(dc,x1,x2,y,z1,z2,false);
}

extern "C" int64_t GrVLineGuestCpp(CDC *dc,int64_t x,int64_t y1,int64_t y2,
                                    int64_t z1,int64_t z2)
{
  if (dc && (dc->flags&DCF_SCRN_BITMAP || dc->color.c1.rop&ROPBF_PROBABILITY_DITHER) &&
      GrDepthMeshSpan(dc,y1,y2,x))
    return GrVLineCpp(dc,x,y1,y2,z1,z2);
  return GrDepthSpanCpp(dc,y1,y2,x,z1,z2,true);
}
