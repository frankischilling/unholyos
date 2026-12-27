#pragma once

#include "TestMediaWrite.hpp"
#include <algorithm>

// Both VM runners use the same primary partition, two EBRs and raw last volume.
namespace ATATest {
constexpr size_t blk=512,first=2048,part_size=132130,gap=63;
constexpr size_t last_size=63*255-gap;
constexpr size_t ebr1=first+part_size,logical1=ebr1+gap;
constexpr size_t ebr2=logical1+part_size,logical2=ebr2+gap;
constexpr size_t sectors=logical2+last_size;

inline void Partition(Bytes &image,size_t table,size_t index,uint8_t type,
                      size_t offset,size_t size)
{
  size_t p=table*blk+446+index*16;
  image[p+4]=type;
  WriteLE(image,p+8,offset,4);
  WriteLE(image,p+12,size,4);
  WriteLE(image,table*blk+510,0xAA55,2);
}

inline Bytes Initial(const Bytes &original)
{
  Check(original.size()==ebr1*blk,"Wrong primary FAT32 image size");
  auto image=original;
  image.resize(sectors*blk);
  std::copy(original.begin()+first*blk,original.end(),image.begin()+logical1*blk);
  WriteLE(image,logical1*blk+28,logical1,4);
  WriteLE(image,(logical1+6)*blk+28,logical1,4);
  // DskPrt can leave the last cylinder outside the extended size field.
  Partition(image,0,1,15,ebr1,ebr2-ebr1);
  Partition(image,ebr1,0,0x8C,gap,part_size);
  Partition(image,ebr1,1,5,ebr2-ebr1,gap+last_size);
  Partition(image,ebr2,0,1,gap,last_size);
  return image;
}

inline void VerifyFormat(const Bytes &initial,const Bytes &formatted)
{
  const size_t p=ebr2*blk+446;
  Check(initial.size()==sectors*blk && formatted.size()==initial.size() &&
        formatted[p]==0x80 && formatted[p+4]==0x0B &&
        std::equal(initial.begin(),initial.begin()+p,formatted.begin()) &&
        std::equal(initial.begin()+p+1,initial.begin()+p+4,formatted.begin()+p+1) &&
        std::equal(initial.begin()+p+5,initial.begin()+logical2*blk,formatted.begin()+p+5),
        "Format changed bytes outside the selected partition or set the wrong type");
  Check(ReadLE(formatted,logical2*blk+510,2)==0xAA55 &&
        ReadLE(formatted,logical2*blk+32,4)==last_size,
        "Incorrect logical FAT32 boot sector");
  size_t fat1=(logical2+32)*blk,fat_sects=ReadLE(formatted,logical2*blk+36,4);
  Check(fat_sects==126 &&
        std::equal(formatted.begin()+fat1,formatted.begin()+fat1+fat_sects*blk,
                   formatted.begin()+fat1+fat_sects*blk),
        "Logical FAT32 mirrors differ");
}

inline void Cycle(Bytes &image)
{
  image[logical2*blk]=0x42;
  Partition(image,ebr2,1,5,ebr2-ebr1,gap+last_size);
}

inline std::string_view TypeCaller(std::string_view text)
{
  constexpr std::string_view entry="Except:Drv:DrvTypeSet+0x",caller=":&DeviceSetupProbe+0x";
  auto pos=text.find(entry);
  Check(pos!=text.npos,"Invalid partition type lost the DrvTypeSet frame");
  auto offset=[&](size_t prefix) {
    text.remove_prefix(pos+prefix);
    pos=text.find_first_not_of("0123456789ABCDEFabcdef");
    Check(pos && pos!=text.npos && text[pos]==':',"Missing partition caller offset");
    return text.substr(0,pos);
  };
  offset(entry.size());
  Check(text.substr(pos).starts_with(caller),"DrvTypeSet lost its HolyC caller");
  return offset(caller.size());
}
} // namespace ATATest
