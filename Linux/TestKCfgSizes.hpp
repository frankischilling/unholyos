#pragma once

#include "../Kernel/KernelA.UHPP"
#include <stdexcept>
#include <string>

// The guest builds one Distro.ISO.C with a fixed A drive and expressions
// for the allocated B drive and cache. Read the resulting in-memory records.
static void CheckBootSizes(uint64_t globals,bool large,auto word)
{
  auto drive=[&](char letter) {
    const auto slot=globals+offsetof(CBlkDevGlbls,let_to_drv)+(letter-'A')*sizeof(uint64_t);
    const auto drv=word(slot);
    const auto bd=drv?word(drv+offsetof(CDrv,bd)):0;
    if (!bd)
      throw std::runtime_error(std::string("Missing boot drive ")+letter);
    return bd;
  };
  const auto a=drive('A'),b=drive('B'),dvd=drive('T');
  if (uint16_t(word(dvd+offsetof(CBlkDev,base0)))!=0x170 ||
      uint16_t(word(dvd+offsetof(CBlkDev,base1))))
    throw std::runtime_error("Secondary DVD port expression differs after boot");
  if (word(a+offsetof(CBlkDev,RAM_dsk))!=0x4000000 ||
      word(a+offsetof(CBlkDev,max_blk))!=2047)
    throw std::runtime_error("Fixed RAM disk changed after boot");
  // MemPagTake rounds large allocations to a power of two plus two pages.
  const auto last=word(b+offsetof(CBlkDev,max_blk));
  if (last!=(large?0x20000u:0x10000u))
    throw std::runtime_error("Unexpected B disk final block "+std::to_string(last));
  // The 16 KiB allocation has room for 30 CCacheBlk records.
  const auto cache=word(globals+offsetof(CBlkDevGlbls,cache_size));
  if (cache!=(large?30*BLK_SIZE:0))
    throw std::runtime_error("Unexpected disk cache size "+std::to_string(cache));
}
