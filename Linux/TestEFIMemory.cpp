#include "../Adam/Opt/Boot/EFIMemory.UHPP"
#include <cassert>
#include <cstdio>

int main()
{
  struct CEntry { CDesc d; uint64_t extra; };
  CEntry map[64]{};
  CEFIMemory m{};
  auto check=[&](unsigned n) {
    return m.Build(reinterpret_cast<const uint8_t *>(map),n*sizeof(CEntry),
                   sizeof(CEntry),0x1000000);
  };
  map[0].d={7,0,0x100000000,0,0x40000,0};
  map[1].d={7,0,0x40000000,0,0x80000,0};
  map[2].d={7,0,0x100000,0,0x2FF00,0};
  map[3].d={2,0,0x30000000,0,0x1000,0};
  map[4].d={4,0,0x31000000,0,0x1000,1ULL<<63};
  map[5].d={3,0,0x32000000,0,0xE000,0};
  assert(check(6) && m.count==4 && !m.ranges[4].type);
  assert(m.ranges[1].base==0x1000000 && m.ranges[1].len==0x2F000000);
  assert(m.ranges[2].base==0x32000000 && m.ranges[2].len==0x8E000000);
  assert(m.physical==0x140000000 && m.ranges[3].base==0x100000000);
  map[3].d.type=4;
  map[4].d.attr=0;
  assert(check(6) && m.count==3 && !m.ranges[3].type);
  assert(m.ranges[1].len==0xBF000000);
  map[6].d=map[2].d;
  assert(!check(7));
  map[6].d.pages=UINT64_MAX;
  assert(!check(7));
  for (unsigned i=6;i<64;i++)
    map[i].d={7,0,0x140000000+uint64_t(i)*8192,0,1,0};
  assert(check(50) && m.count==47 && !m.ranges[47].type);
  assert(!check(51));
  assert(!m.Build(nullptr,0,0,0));
  assert(!check(2));
  std::puts("EFI heap boundaries, remapped RAM, descriptor merging and limits passed");
}
