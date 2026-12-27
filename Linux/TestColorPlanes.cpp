// Exercise the guest's NASM kernel with unaligned, shared and separate buffers.
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <random>
#include <algorithm>
#include <vector>

extern "C" {
void DCBlotColor4(uint8_t *,const uint8_t *,uint8_t *,uint64_t);
void GrUpdateLine64(volatile uint8_t **,const uint8_t **,size_t,uint8_t **);
void GrUpdateLine64FlushCache(volatile uint8_t **,const uint8_t **,size_t,uint8_t **);
void GrUpdateVGAWords(volatile uint64_t *,const uint8_t *,const uint16_t *,unsigned);
void GrUpdateVGAFlushPlane(volatile uint8_t *,const uint8_t *,uint8_t *,size_t);
void GrUpdateTextModeCells(volatile uint16_t *,const uint32_t *,uint16_t *,int64_t,bool,bool);
void GrUpdateTextFGRow(uint8_t *,const uint32_t *,int64_t,int64_t,int64_t,bool,
                       const uint8_t *,const uint8_t *);
uint64_t CheckGrRop(uint64_t,uint8_t *,int64_t);
struct CGrTables { uint64_t *to_8_bits,*to_8_colors; } gr;
struct CTextTables { uint64_t reserved[5],*font; } text;
uint8_t *rev_bits_table;
}

static_assert(offsetof(CGrTables,to_8_bits)==0 && offsetof(CGrTables,to_8_colors)==8);
static_assert(offsetof(CTextTables,font)==40);

// The HolyC entry pops three slots and preserves RBP, RDI and RSI.
// Its scratch registers include RBX. Return a value outside the byte
// range on a stack or register mismatch.
asm(R"(
.intel_syntax noprefix
.text
.global CheckGrRop
.type CheckGrRop,@function
CheckGrRop:
  PUSH RBX
  PUSH RBP
  MOV R10,RSP
  MOV R11,RDI
  MOV RBP,RSI
  PUSH RDX
  PUSH RSI
  PUSH RDI
  CALL _GR_ROP_EQU_U8_NO_CLIPPING
  CMP RSP,R10
  JNE .LBadRop
  CMP RDI,R11
  JNE .LBadRop
  CMP RSI,RBP
  JE .LReturnRop
.LBadRop:
  MOV EAX,256
  MOV RSP,R10
.LReturnRop:
  POP RBP
  POP RBX
  RET
.size CheckGrRop,.-CheckGrRop
.att_syntax prefix
)");

static uint64_t Foreground(uint32_t ch,uint8_t *dst,int64_t stride)
{
  auto glyph=text.font[ch&255];
  if (ch&0x80000000) glyph|=0xFF00000000000000ULL;
  if (!glyph) return 0;
  const auto color=gr.to_8_colors[(ch>>8)&255];
  for (int i=0;i<8;i++) {
    uint64_t pixels;
    const auto mask=gr.to_8_bits[(glyph>>(i*8))&255];
    std::memcpy(&pixels,dst+i*stride,8);
    pixels=(pixels&~mask)|(color&mask);
    std::memcpy(dst+i*stride,&pixels,8);
  }
  return glyph>>56;
}

static int VerifyForegroundRow(bool blink,int pan)
{
  constexpr int stride=144;
  std::array<uint32_t,16> cells;
  std::array<uint8_t,10*stride> expected,actual;
  actual.fill(0x76);
  expected=actual;
  for (unsigned i=0;i<cells.size();i++) {
    unsigned attr=i<<28;
    unsigned color=0xB3;
    cells[i]=attr|(color<<8)|i;
    if (attr&0x40000000) color^=255;
    if (bool(attr&0x20000000)!=(blink && (attr&0x10000000)))
      color=(color>>4)|((color&15)<<4);
    int dst=stride+4+i*8+pan;
    if (i==3 || i==7) {
      cells[i]|=0x03E00000;
      dst-=stride;
    }
    Foreground((attr&0x80000000)|((color&15)<<8)|i,expected.data()+dst,stride);
  }
  GrUpdateTextFGRow(actual.data()+stride+4,cells.data(),cells.size(),stride,
                    pan*65536,blink,actual.data(),actual.data()+3*stride-8);
  if (actual==expected) return 0;
  std::cerr<<"Foreground row mismatch for blink "<<blink<<" pan "<<pan<<'\n';
  return 1;
}

static int VerifyForeground()
{
  std::mt19937_64 rng(273);
  std::array<uint64_t,256> masks,colors,font;
  for (unsigned i=0;i<256;i++) {
    masks[i]=rng();
    colors[i]=rng();
    font[i]=rng();
  }
  font[0]=0;
  font[1]=1;
  font[2]=0x8000000000000000ULL;
  gr={masks.data(),colors.data()};
  text.font=font.data();
  std::array<uint8_t,128> before,actual,expected;
  for (auto &pixel:before) pixel=rng();
  const int strides[]={13,8,-13,-8,1,-1,0,5};
  for (unsigned live=0;live<2;live++) {
    masks[0]=live?rng():0;
    for (bool blink:{false,true})
      for (int pan:{0,3})
        if (VerifyForegroundRow(blink,pan)) return 1;
    for (uint32_t attr:{0U,0x80000000U})
      for (uint32_t ch=0;ch<65536;ch++) {
        auto stride=strides[(ch^(ch>>8))&7];
        const auto offset=3+(stride<0?-7*stride:0);
        expected=actual=before;
        auto high=Foreground(ch|attr,expected.data()+offset,stride);
        if (CheckGrRop(ch|attr,actual.data()+offset,stride)!=high || actual!=expected) {
          std::cerr<<"Foreground mismatch for "<<(ch|attr)<<" stride "<<stride
                   <<" live zero mask "<<live<<'\n';
          return 1;
        }
      }
  }
  gr={};
  text.font=nullptr;
  std::cout<<"All 256 glyphs and colors passed both underline and mask cases\n";
  return 0;
}

static std::array<uint8_t,256> ReverseTable()
{
  std::array<uint8_t,256> table{};
  for (unsigned i=0;i<table.size();i++)
    for (unsigned bit=0;bit<8;bit++)
      table[i]|=((i>>bit)&1)<<(7-bit);
  return table;
}

static void Pack(uint8_t *planes,const uint8_t *pixels,uint8_t *cache,size_t count)
{
  for (size_t i=0;i<count;i++) {
    std::array<uint8_t,8> word;
    std::memcpy(word.data(),pixels+8*i,8);
    if (!std::memcmp(cache+8*i,word.data(),8))
      continue;
    std::memcpy(cache+8*i,word.data(),8);
    for (unsigned p=0;p<4;p++) {
      uint8_t bits=0;
      for (unsigned x=0;x<8;x++)
        bits|=((word[x]>>p)&1)<<x;
      planes[count*p+i]=bits;
    }
  }
}

static int VerifyPlanes()
{
  struct Layout {size_t dst,src,cache;};
  constexpr Layout layouts[]={{7,263,705},{7,263,263},{7,263,271},
      {7,263,260},{271,263,705},{708,263,705},{13,23,31}};
  std::mt19937 rng(12345);
  unsigned cases=0;
  for (auto [dst,src,cache]:layouts)
    for (size_t count=0;count<=41;count++)
      for (unsigned dirty=0;dirty<16;dirty++) {
        std::array<uint8_t,1100> bytes;
        for (auto &b:bytes) b=rng();
        for (size_t i=0;i<count;i++)
          if (!(dirty&(1U<<(i%4))))
            std::memmove(bytes.data()+cache+i*8,bytes.data()+src+i*8,8);
        auto expected=bytes;
        Pack(expected.data()+dst,expected.data()+src,expected.data()+cache,count);
        DCBlotColor4(bytes.data()+dst,bytes.data()+src,bytes.data()+cache,count);
        if (bytes!=expected) {
          std::cerr<<"Plane mismatch at count "<<count<<", mask "<<dirty
                   <<", offsets "<<dst<<' '<<src<<' '<<cache<<'\n';
          return 1;
        }
        cases++;
      }
  std::cout<<cases<<" plane and cache comparisons passed\n";
  return 0;
}

static int VerifyVGALines()
{
  // One source word is read before either store. A write may change the
  // next source word, including when the two addresses differ by one byte.
  struct Layout {size_t vga,src,cache;};
  constexpr Layout layouts[]={{9,128,256},{129,128,256},{120,128,256},
      {8,128,129},{8,128,136},{8,128,128},{256,128,256},{136,128,137}};
  std::mt19937 random(145);
  static auto table=ReverseTable();
  rev_bits_table=table.data();
  unsigned cases=0;
  for (unsigned mode=0;mode<3;mode++) {
    if (mode)
      for (unsigned i=0;i<table.size();i++)
        table[i]=mode==1 ? i : random();
    for (auto [vga,src,cache]:layouts)
      for (unsigned count:{0,1,2,9,10,11})
        for (unsigned dirty=0;dirty<16;dirty++)
          for (bool flush:{false,true}) {
            std::array<uint8_t,384> bytes;
            for (auto &b:bytes) b=random();
            for (unsigned i=0;i<count;i++)
              if (!(dirty&(1U<<(i%4))))
                std::memmove(bytes.data()+cache+8*i,bytes.data()+src+8*i,8);
            auto expected=bytes;
            for (unsigned i=0;i<count*8;i+=8) {
              std::array<uint8_t,8> word;
              std::memcpy(word.data(),expected.data()+src+i,8);
              auto *image=expected.data()+cache+i;
              if (!flush && !std::memcmp(word.data(),image,8))
                continue;
              std::memcpy(image,word.data(),8);
              for (unsigned j=0;j<8;j++)
                expected[vga+i+j]=table[word[j]];
            }
            volatile uint8_t *d=bytes.data()+vga;
            const uint8_t *s=bytes.data()+src;
            uint8_t *c=bytes.data()+cache;
            const auto update=flush ? GrUpdateLine64FlushCache : GrUpdateLine64;
            update(&d,&s,count,&c);
            if (bytes!=expected || d!=bytes.data()+vga+8*count ||
                s!=bytes.data()+src+8*count || c!=bytes.data()+cache+8*count) {
              std::cerr<<"VGA line mismatch at table "<<mode<<", count "<<count
                       <<", mask "<<dirty<<", flush "<<flush<<", offsets "
                       <<vga<<' '<<src<<' '<<cache<<'\n';
              return 1;
            }
            cases++;
          }
  }
  std::cout<<cases<<" VGA line comparisons and pointer advances passed\n";
  return 0;
}

static uint16_t TextCell(uint32_t ch,bool blink)
{
  uint8_t attr=ch>>8;
  if (ch&(1U<<30))
    attr^=255;
  if (ch&(1U<<29))
    attr=(attr<<4)|(attr>>4);
  if ((ch&(1U<<28)) && blink)
    attr=(attr<<4)|(attr>>4);
  return (ch&255)|((attr&127)<<8);
}

static int VerifyTextMode()
{
  // Each attribute appears with every combination of the four flags.
  // The displacement bits and underline must not reach the VGA word.
  constexpr size_t count=256*16;
  std::array<uint32_t,count> src;
  std::array<uint16_t,count> vga,cache,expected;
  for (unsigned i=0;i<count;i++)
    src[i]=((i>>8)<<28)|0x03FF0000|((i&255)<<8)|(255-(i&255));
  for (bool blink:{false,true})
    for (bool flush:{false,true}) {
      for (unsigned i=0;i<count;i++) {
        expected[i]=TextCell(src[i],blink);
        cache[i]=expected[i]^(i&1);
        vga[i]=0xFFFF;
      }
      GrUpdateTextModeCells(vga.data(),src.data(),cache.data(),count,flush,blink);
      for (unsigned i=0;i<count;i++)
        if (cache[i]!=expected[i] || vga[i]!=((flush || (i&1)) ? expected[i] : 0xFFFF)) {
          std::cerr<<"VGA text mismatch at cell "<<i<<", flush "<<flush
                   <<", blink "<<blink<<'\n';
          return 1;
        }
    }

  // Compare the whole buffer, including bytes outside the active cells.
  struct Layout {unsigned dst,src,cache;};
  constexpr Layout layouts[]={{9,64,176},{68,64,176},{9,64,69},
                              {9,64,10},{68,64,67},{65,64,65}};
  std::mt19937 random(73);
  for (auto [d,s,c]:layouts)
    for (unsigned n:{0,1,2,23})
      for (bool blink:{false,true})
        for (bool flush:{false,true}) {
          std::array<uint8_t,256> bytes;
          for (auto &b:bytes) b=random();
          auto want=bytes;
          for (unsigned i=0;i<n;i++) {
            uint32_t ch;
            std::memcpy(&ch,want.data()+s+i*4,4);
            auto cell=TextCell(ch,blink);
            auto *entry=want.data()+c+i*2;
            if (flush || std::memcmp(entry,&cell,2)) {
              std::memcpy(entry,&cell,2);
              std::memcpy(want.data()+d+i*2,&cell,2);
            }
          }
          GrUpdateTextModeCells(reinterpret_cast<uint16_t *>(bytes.data()+d),
                                reinterpret_cast<uint32_t *>(bytes.data()+s),
                                reinterpret_cast<uint16_t *>(bytes.data()+c),n,flush,blink);
          if (bytes!=want) {
            std::cerr<<"VGA text overlap mismatch at offsets "<<d<<' '<<s<<' '<<c
                     <<", count "<<n<<", flush "<<flush<<", blink "<<blink<<'\n';
            return 1;
          }
        }
  std::cout<<"VGA text attributes, cache hits and overlapping writes passed\n";
  return 0;
}

static int VerifyVGAWords()
{
  // GrUpdateVGAPlanes links only the changed words in each 32-line band.
  // The indices start at one. An empty list never reaches the assembly.
  constexpr size_t words=320;
  static auto table=ReverseTable();
  rev_bits_table=table.data();
  std::array<uint16_t,words> order,links;
  std::array<uint64_t,words+2> output;
  std::array<uint8_t,words*8+7> pixels;
  std::mt19937 random(12345);
  unsigned cases=0;
  for (unsigned mode=0;mode<3;mode++) {
    if (mode)
      for (unsigned i=0;i<table.size();i++)
        table[i]=mode==1 ? i : random();
    for (size_t offset=0;offset<8;offset++) {
      for (size_t i=0;i<words;i++)
        for (unsigned lane=0;lane<8;lane++)
          pixels[offset+8*i+lane]=i+lane*37;
      for (unsigned layout=0;layout<3;layout++) {
        for (unsigned i=0;i<words;i++)
          order[i]=i;
        if (layout==1)
          std::shuffle(order.begin(),order.end(),random);
        else if (layout==2)
          std::stable_partition(order.begin(),order.end(),[](unsigned i){return i%67!=0;});
        for (unsigned count:{1,2,5,63,64,65,127,128,129,159,319,320}) {
          for (auto &word:output)
            word=(uint64_t(random())<<32)|random();
          auto expected=output;
          unsigned head=0;
          for (unsigned j=0;j<count;j++) {
            const auto index=order[j];
            links[index]=head;
            head=index+1;
            uint64_t word=0;
            for (unsigned lane=0;lane<8;lane++)
              word|=uint64_t(table[pixels[offset+8*index+lane]])<<(lane*8);
            expected[head]=word;
          }
          GrUpdateVGAWords(output.data()+1,pixels.data()+offset,links.data(),head);
          if (output!=expected) {
            std::cerr<<"VGA word mismatch at table "<<mode<<", offset "<<offset
                     <<", count "<<count<<", layout "<<layout<<'\n';
            return 1;
          }
          cases++;
        }
      }
    }
  }
  std::cout<<cases<<" VGA word lists matched the byte table\n";
  return 0;
}

static int VerifyVGAFlush()
{
  static auto table=ReverseTable();
  rev_bits_table=table.data();
  std::mt19937 random(83);
  unsigned cases=0;
  for (unsigned mode=0;mode<3;mode++) {
    if (mode)
      for (unsigned i=0;i<table.size();i++)
        table[i]=mode==1 ? i : random();
    for (size_t count:{0,1,63,64,65,127,128,129,319,320,4799,4800})
      for (size_t offset=0;offset<8;offset++) {
        const size_t bytes=count*8;
        std::vector<uint8_t> src(bytes+32),cache(bytes+32),vga(bytes+32);
        for (auto &b:src) b=random();
        for (auto &b:cache) b=random();
        for (auto &b:vga) b=random();
        const size_t s=8+offset,c=15-offset,d=8+((offset+3)%8);
        for (size_t i=0;i<bytes;i+=16)
          std::memcpy(cache.data()+c+i,src.data()+s+i,8);
        const auto input=src;
        auto image=cache,expected=vga;
        for (size_t i=0;i<bytes;i++) {
          image[c+i]=input[s+i];
          expected[d+i]=table[input[s+i]];
        }
        GrUpdateVGAFlushPlane(vga.data()+d,src.data()+s,cache.data()+c,count);
        if (input!=src || image!=cache || expected!=vga) {
          std::cerr<<"VGA flush mismatch at table "<<mode<<", count "<<count
                   <<", offset "<<offset<<'\n';
          return 1;
        }
        cases++;
      }
  }
  std::cout<<cases<<" forced VGA writes matched the cache and byte table\n";
  return 0;
}

static void MeasurePlanes()
{
  constexpr size_t words=640*480/8;
  std::vector<uint8_t> src(words*8),cache(words*8),out(words*4);
  std::mt19937 rng(456);
  for (auto &b:src) b=rng();
  for (unsigned mode=0;mode<3;mode++) {
    std::array<double,11> times;
    DCBlotColor4(out.data(),src.data(),cache.data(),words);
    for (auto &time:times) {
      const auto start=std::chrono::steady_clock::now();
      for (unsigned i=0;i<200;i++) {
        if (mode==1) {
          src[802*8]^=4;
          src[16005*8+2]^=128;
        } else if (mode==2)
          std::fill(cache.begin(),cache.end(),255);
        DCBlotColor4(out.data(),src.data(),cache.data(),words);
      }
      time=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/200;
    }
    std::ranges::sort(times);
    std::cout<<(mode==0?"Clean":mode==1?"Sparse":"Dense")<<" median "<<times[5]<<" us/call\n";
  }
}

static void MeasureVGALines()
{
  static auto table=ReverseTable();
  rev_bits_table=table.data();
  constexpr size_t count=640/64;
  std::array<uint8_t,count*8> pixels{},cache{},output{};
  std::mt19937 random(48);
  for (auto &pixel:pixels)
    pixel=random();
  for (unsigned mode=0;mode<3;mode++) {
    std::array<double,11> times;
    const auto update=mode==2 ? GrUpdateLine64FlushCache : GrUpdateLine64;
    cache=pixels;
    for (auto &time:times) {
      const auto start=std::chrono::steady_clock::now();
      constexpr unsigned iterations=100000;
      for (unsigned i=0;i<iterations;i++) {
        if (mode==1)
          pixels[17]^=1;
        volatile uint8_t *d=output.data();
        const uint8_t *s=pixels.data();
        auto *c=cache.data();
        update(&d,&s,count,&c);
      }
      const auto elapsed=std::chrono::steady_clock::now()-start;
      time=std::chrono::duration<double,std::nano>(elapsed).count()/iterations;
    }
    std::ranges::sort(times);
    std::cout<<(mode==0?"Clean":mode==1?"Sparse":"Flush")
             <<" VGA line in RAM, median "<<times[5]<<" ns/line\n";
  }
}

// Use RAM to measure just the list traversal and byte lookups. Real VGA
// aperture writes also pay the cost of the virtual machine's display device.
static void MeasureVGAWords()
{
  static auto table=ReverseTable();
  rev_bits_table=table.data();
  constexpr unsigned words=320;
  std::array<uint16_t,words> links;
  std::array<uint8_t,words*8> pixels;
  std::array<uint64_t,words> output;
  std::mt19937 random(47);
  for (auto &pixel:pixels)
    pixel=random();
  for (unsigned i=0;i<words;i++)
    links[i]=i;
  for (unsigned count:{5U,63U,words}) {
    std::array<double,11> times;
    const auto iterations=800000/count;
    for (auto &time:times) {
      const auto start=std::chrono::steady_clock::now();
      for (unsigned i=0;i<iterations;i++)
        GrUpdateVGAWords(output.data(),pixels.data(),links.data(),count);
      const auto elapsed=std::chrono::steady_clock::now()-start;
      time=std::chrono::duration<double,std::nano>(elapsed).count()/(iterations*count);
    }
    std::ranges::sort(times);
    std::cout<<count<<" VGA words in RAM, median "<<times[5]<<" ns/word\n";
  }
}

int main()
{
  if (VerifyPlanes() || VerifyVGALines() || VerifyTextMode() || VerifyForeground() ||
      VerifyVGAWords() || VerifyVGAFlush()) return 1;
  MeasurePlanes();
  MeasureVGALines();
  MeasureVGAWords();
}
