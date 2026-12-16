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

static void CheckVideo()
{
  constexpr unsigned n=640*480;
  std::vector<uint8_t> src(n/2),cache(n/2),overlay(n,0x70),frame(320*240*3);
  std::vector<uint32_t> ram(n);
  uint32_t colors[16]{0x123456};
  CGrEFIScreen screen{};
  screen.Update(ram.data(),640,640,480,colors,src.data(),cache.data(),true,false,0);
  auto draw=[&](CGrVideo v) {
    screen.Update(ram.data(),640,640,480,colors,src.data(),cache.data(),false,false,0,v);
  };
  auto fit=[&](int x,int y,int w,int h) {
    return CGrVideo::Fit(frame.data(),overlay.data(),x,y,w,h,false);
  };
  auto v=fit(11,8,320,240);
  frame[2]=255;
  overlay[8*640+12]=0;
  draw(v);
  if (ram[8*640+11]!=0xFF0000 || ram[8*640+12]!=colors[0] ||
      ram[8*640+10]!=colors[0])
    std::abort();
  v.left=320;
  v.rgb=true;
  draw(v);
  if (ram[8*640+11]!=colors[0] || ram[8*640+320]!=255)
    std::abort();
  for (unsigned i=0;i<320*240;i++) {
    frame[3*i]=i%320;
    frame[3*i+1]=i/320;
    frame[3*i+2]=255;
  }
  auto check=[&](CGrVideo view,int left,int top,int w,int h) {
    draw(view);
    for (int y=0;y<480;y++)
      for (int x=0;x<640;x++) {
        unsigned i=y*640+x;
        auto expected=colors[0];
        if (x>=left && x<left+w && y>=top && y<top+h && overlay[i]==0x70)
          expected=0xFF0000 | ((y-top)*240/h<<8) | ((x-left)*320/w&255);
        if (ram[i]!=expected) {
          std::fprintf(stderr,"Preview %dx%d at (%d,%d), pixel (%d,%d): %x != %x\n",
                       w,h,left,top,x,y,ram[i],expected);
          std::abort();
        }
      }
  };
  for (int scale=3;scale<=160;scale++)
    check(fit(0,0,4*scale,3*scale),0,0,4*scale,3*scale);
  check(fit(8,16,624,456),16,16,608,456);
  check(fit(24,0,400,480),24,90,400,300);
  check(fit(-32,-16,512,384),-32,-16,512,384);
  check(fit(256,224,512,384),256,224,512,384);
  check(fit(40,24,160,120),40,24,160,120);
  check(fit(640,0,320,240),0,0,0,0);
  check(fit(0,0,0,0),0,0,0,0);
  draw({});
  if (ram[8*640+320]!=colors[0])
    std::abort();
}

static void CheckVGA()
{
  CGrVideoVGA v{};
  v.Init();
  for (unsigned i=0;i<16;i++) {
    auto c=v.colors[i];
    uint8_t pixel[]{uint8_t(c.b*17),uint8_t(c.g*17),uint8_t(c.r*17)};
    for (unsigned j=0;j<16;j++)
      if (v.Pixel(pixel,j%4,j/4)!=i)
        std::abort();
  }
  int last=-1;
  for (int i=0;i<256;i++) {
    uint8_t pixel[]{uint8_t(i),uint8_t(i),uint8_t(i)};
    int sum=0;
    for (unsigned j=0;j<16;j++) {
      auto c=v.colors[v.Pixel(pixel,j%4,j/4)];
      if (c.r!=c.g || c.b!=c.g)
        std::abort();
      sum+=17*c.r;
    }
    if (sum<last || std::abs(sum-16*i)>48)
      std::abort();
    last=sum;
  }
  for (auto &row:v.tile)
    for (auto color:row)
      if (color>=16)
        std::abort();
  constexpr uint8_t samples[][3]{
    {7,12,15},{35,39,41},{40,73,110},{90,130,180},{160,190,225},{115,106,65}
  };
  for (auto &pixel:samples) {
    int sum[3]{};
    for (unsigned j=0;j<16;j++) {
      auto color=v.Pixel(pixel,j%4,j/4);
      if (v.Pixel(pixel,j%4+4,j/4+4)!=color)
        std::abort();
      sum[0]+=17*v.colors[color].b;
      sum[1]+=17*v.colors[color].g;
      sum[2]+=17*v.colors[color].r;
    }
    for (unsigned i=0;i<3;i++)
      if (std::abs(sum[i]-16*pixel[i])>16*16)
        std::abort();
  }
  std::puts("VGA camera palette and 256 neutral levels passed");
}

int main()
{
  CheckVGA();
  CheckVideo();
  Check(640,480);
  Check(641,481);
  Check(1024,768);
  Check(1680,1050);
  Check(1920,1080);
  std::puts("EFI stretch, centering, dirty pixels, palette flush and pitch guards passed");
}
