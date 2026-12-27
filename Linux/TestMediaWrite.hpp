#pragma once

#include "BootMedia.hpp"

inline void WriteLE(Bytes &bytes,size_t offset,uint64_t value,size_t width)
{
  if (offset>bytes.size() || width>bytes.size()-offset)
    throw std::runtime_error("Test patch is outside its file");
  for (size_t i=0;i<width;i++,value>>=8)
    bytes[offset+i]=value;
}
