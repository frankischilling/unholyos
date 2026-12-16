#include "../Kernel/SerialDev/HDA.UHPP"
#include <cassert>
#include <cstdio>

int main()
{
  static_assert(HDThinkPad(0x8C208086,0x10EC0292,0x17AA2211));
  static_assert(!HDThinkPad(0x8C208086,0x10EC0292,0x17AA2210));
  static_assert(!HDThinkPad(0x8C208086,0x10EC0885,0x17AA2211));
  static_assert(!HDThinkPad(0x284B8086,0x10EC0292,0x17AA2211));
  uint32_t wave[4097]{};
  constexpr unsigned rate=18333*65536U/1000;
  assert(!HDSquare(wave,0,rate));
  assert(!HDSquare(wave,1,rate));
  assert(!HDSquare(wave,65536,rate));
  for (unsigned period=51;period<=65535;period+=23) {
    unsigned n=HDSquare(wave,period,rate);
    assert(n && n<=4096 && !wave[4096]);
    unsigned edges=0;
    for (unsigned i=0;i<n;i++) {
      assert(wave[i]==0x18001800 || wave[i]==0xE800E800);
      if (wave[i]==0x18001800 && wave[i?i-1:n-1]==0xE800E800)
        edges++;
    }
    // Rounding the duration to a whole frame changes it by at most half a sample.
    auto exact=uint64_t(edges)*48000*period;
    assert(uint64_t(n)*rate<=exact+rate/2 && exact<=uint64_t(n)*rate+rate/2);
  }
  std::puts("HDA stereo square waves and cyclic periods passed");
}
