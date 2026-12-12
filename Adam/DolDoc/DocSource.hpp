#pragma once

#include "DolDoc.hpp"

enum class DocSource { Default, Cpp, UnholyCpp, Nasm };

inline DocSource DocSourceMode(const char *name)
{
  const auto len=StrLen(name);
  if (len<4)
    return DocSource::Default;
  const auto *ext=name+len-3;
  if ((ext[1]|32)=='p' && (ext[2]|32)=='p') {
    const auto kind=ext[0]|32;
    if (len>=5 && ext[-2]=='.' && (ext[-1]|32)=='u' && (kind=='c' || kind=='h'))
      return DocSource::UnholyCpp;
    if (ext[-1]=='.' && kind=='c')
      return DocSource::Cpp;
  }
  if (ext[-1]=='.' && (ext[0]|32)=='a' && (ext[1]|32)=='s' && (ext[2]|32)=='m')
    return DocSource::Nasm;
  return DocSource::Default;
}

uint32_t *DocSourceHighlight(DocSource mode,CDocSettings &s,const char *src,
                             size_t len,uint32_t attr);
