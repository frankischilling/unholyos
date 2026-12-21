#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

// Terry A. Davis's Kernel/MultiProc.HC places AP_32BIT_INIT immediately
// after the copied real-mode code. Its linked address varies with the kernel.
static uint32_t CheckMPVector(auto read)
{
  std::array<uint8_t,49> page{},source{};
  read(0x97000,page);
  uint32_t target=0;
  for (unsigned i=0;i<4;i++)
    target|=uint32_t(page[43+i])<<(8*i);
  if (target<0x7C20+page.size() || target>=0x97000)
    throw std::runtime_error("AP far jump leaves the boot kernel");
  read(target-page.size(),source);

  // COREAP_16BIT_INIT from 0000Boot/0000Kernel.BIN.C, with the far
  // address supplied by the linker. The original descriptor base is zero.
  std::array<uint8_t,49> expected{
      0xEB,0x0C,0x90,0x90,0x7F,0x10,0,0,0,0,0,0,0,0,
      0xFA,0x0F,0x09,0xB8,0,0x97,0x66,0x8E,0xD8,
      0x66,0x67,0x0F,0x01,0x15,4,0,0,0,
      0x66,0xB8,0x31,0,0,0,0x0F,0x22,0xC0,0x66,0xEA,
      0,0,0,0,0x30,0};
  std::copy_n(page.begin()+43,4,expected.begin()+43);
  if (source!=expected)
    throw std::runtime_error("Invalid COREAP_16BIT_INIT template");
  std::array<uint8_t,10> gdtr{};
  read(0x800C,gdtr);
  if (gdtr!=std::array<uint8_t,10>{0x7F,0x10,0x20,0x80})
    throw std::runtime_error("Invalid SYS_GDT_PTR");
  std::copy(gdtr.begin(),gdtr.end(),expected.begin()+4);
  if (page!=expected)
    throw std::runtime_error("Invalid AP startup page or GDT pointer");
  std::array<uint8_t,6> entry{};
  read(target,entry);
  if (entry!=std::array<uint8_t,6>{0x66,0xB8,0x60,0,0x8E,0xD8})
    throw std::runtime_error("AP far jump misses AP_32BIT_INIT");
  return target;
}
