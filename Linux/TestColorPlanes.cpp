// Exercise the guest's NASM kernel with unaligned, shared and separate buffers.
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <random>
#include <algorithm>
#include <vector>

extern "C" {
void DCBlotColor4(uint8_t *,const uint8_t *,uint8_t *,uint64_t);
void GrUpdateVGAWords(volatile uint64_t *,const uint8_t *,const uint16_t *,unsigned);
// Other entry points in GrAsm.asm reference these globals.
uint64_t gr,text;
uint8_t *rev_bits_table;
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
      for (size_t i=0;i<words;i++) {
        order[i]=i;
        for (unsigned lane=0;lane<8;lane++)
          pixels[offset+8*i+lane]=i+lane*37;
      }
      for (unsigned count:{1,2,5,63,159,319,320}) {
        std::shuffle(order.begin(),order.end(),random);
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
                   <<", count "<<count<<'\n';
          return 1;
        }
        cases++;
      }
    }
  }
  std::cout<<cases<<" VGA word lists matched the byte table\n";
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
  if (VerifyPlanes() || VerifyVGAWords()) return 1;
  MeasurePlanes();
  MeasureVGAWords();
}
