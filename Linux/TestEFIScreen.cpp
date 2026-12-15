#include "../Adam/Gr/GrScrnEFI.UHPP"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

static void Check(unsigned w,unsigned h)
{
  constexpr unsigned plane=CGrEFIScreen::plane;
  constexpr uint32_t guard=0xDEADBEEF;
  unsigned pitch=w+13;
  std::vector<uint32_t> ram((h+2)*pitch,guard);
  auto *base=ram.data()+pitch;
  std::vector<uint8_t> src(4*plane),cache(4*plane);
  uint32_t colors[16];
  for (unsigned i=0;i<16;i++)
    colors[i]=0x302010+i;
  for (unsigned i=0;i<4*plane;i++)
    src[i]=(i*91)^(i/128)^(i/plane*47);

  CGrEFIScreen screen{};
  unsigned dim=0;
  auto draw=[&](bool full,bool flush=false) {
    screen.Update(base,pitch,w,h,colors,src.data(),cache.data(),flush,full,dim);
    if (src!=cache)
      std::abort();
  };
  auto verify=[&](bool full,uint32_t border) {
    for (unsigned line=0;line<h+2;line++)
      for (unsigned x=0;x<pitch;x++) {
        uint32_t expected=guard;
        if (line && line<=h && x<w) {
          unsigned sx=full?x*640/w:x-(w-640)/2;
          unsigned sy=full?(line-1)*480/h:line-1-(h-480)/2;
          expected=border;
          if (sx<640 && sy<480) {
            unsigned color=0;
            for (unsigned p=0;p<4;p++)
              color|=((src[p*plane+sy*80+sx/8]>>(sx%8))&1)<<p;
            expected=0;
            for (unsigned shift=0;shift<24;shift+=8)
              expected|=((colors[color]>>shift&255)*(5-dim)/5)<<shift;
          }
        }
        if (ram[line*pitch+x]!=expected) {
          std::fprintf(stderr,"Bad pixel in %ux%u at %u, row %u, stretch %d\n",
                       w,h,x,line,full);
          std::abort();
        }
      }
  };
  draw(false,true);
  verify(false,guard);
  draw(true);
  verify(true,0);
  base[0]=guard;
  src.back()^=128;
  draw(true);
  if (base[0]!=guard || base[(h-1)*pitch+w-1]==guard)
    std::abort();
  colors[0]^=0xBEE;
  draw(true,true);
  verify(true,0);
  colors[8]=0xFFFF00;
  colors[14]=0x00A1FF;
  for (dim=1;dim<=3;dim++) {
    draw(true);
    verify(true,0);
    draw(false);
    verify(false,0);
  }
  dim=0;
  draw(false);
  verify(false,0);
}

int main()
{
  Check(640,480);
  Check(641,481);
  Check(1024,768);
  Check(1680,1050);
  Check(1920,1080);
  std::puts("EFI stretch, centering, dirty pixels, palette flush and pitch guards passed");
}
