#pragma once

#include "../Kernel/KernelA.UHPP"
#include <stdexcept>
#include <string>
#include <string_view>

// Configured.ISO.C mounts its ninth block device on B. Each letter gets
// its own records, even when the same disc or nested image backs several.
static void CheckBootDevices(uint64_t globals,auto word)
{
  for (char letter:std::string_view("ABMNOPTUV")) {
    const auto slot=globals+offsetof(CBlkDevGlbls,let_to_drv)+(letter-'A')*sizeof(uint64_t);
    const auto drv=word(slot);
    if (!drv || uint32_t(word(drv+offsetof(CDrv,dv_signature)))!=DRV_SIGNATURE_VAL ||
        uint8_t(word(drv+offsetof(CDrv,drv_let)))!=letter)
      throw std::runtime_error(std::string("Invalid drive record for ")+letter);
    const auto bd=word(drv+offsetof(CDrv,bd));
    const auto type=letter<'M'?BDT_RAM:letter<'T'?BDT_ISO_FILE_READ:BDT_ATAPI;
    if (!bd || uint32_t(word(bd+offsetof(CBlkDev,bd_signature)))!=BD_SIGNATURE_VAL ||
        uint32_t(word(bd+offsetof(CBlkDev,type)))!=type ||
        uint8_t(word(bd+offsetof(CBlkDev,first_drv_let)))!=letter ||
        bool(word(bd+offsetof(CBlkDev,flags))&BDF_READ_ONLY)!=(type!=BDT_RAM))
      throw std::runtime_error(std::string("Invalid block device for ")+letter);
    if (type==BDT_RAM && (!word(bd+offsetof(CBlkDev,RAM_dsk)) ||
        word(bd+offsetof(CBlkDev,max_blk))!=(letter=='A'?2048u:0x10000u)))
      throw std::runtime_error(std::string("Unexpected RAM disk size for ")+letter);
    if (type==BDT_ATAPI && (uint32_t(word(bd+offsetof(CBlkDev,base0)))!=0x170 ||
        uint8_t(word(bd+offsetof(CBlkDev,unit)))))
      throw std::runtime_error(std::string("Unexpected DVD port for ")+letter);
  }
}

// The guest builds one Distro.ISO.C with a fixed A drive and expressions
// for the allocated B drive and cache. Read the resulting in-memory records.
static void CheckBootSizes(uint64_t globals,bool large,auto word,bool mount=false)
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
  if (mount) {
    const auto m=drive('M'),name=word(m+offsetof(CBlkDev,file_dsk_name));
    if (uint32_t(word(m+offsetof(CBlkDev,type)))!=BDT_ISO_FILE_READ ||
        word(m+offsetof(CBlkDev,lock_fwding))!=dvd ||
        !word(m+offsetof(CBlkDev,file_dsk)) || !name)
      throw std::runtime_error("The nested boot image did not stay attached to T");
    constexpr char path[]="T:/Probe.ISO.C";
    for (size_t i=0;i<sizeof(path);i++)
      if (uint8_t(word(name+i))!=path[i])
        throw std::runtime_error("The linked path to the nested boot image changed");
  }
}
