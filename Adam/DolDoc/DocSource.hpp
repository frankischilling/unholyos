#pragma once

#include "DolDoc.hpp"

enum class DocSource { Default, Cpp, Nasm };

inline DocSource DocSourceMode(const char *name)
{
  const auto len=StrLen(name);
  if (len<4 || name[len-4]!='.')
    return DocSource::Default;
  const auto *ext=name+len-3;
  if ((ext[0]|32)=='c' && (ext[1]|32)=='p' && (ext[2]|32)=='p')
    return DocSource::Cpp;
  if ((ext[0]|32)=='a' && (ext[1]|32)=='s' && (ext[2]|32)=='m')
    return DocSource::Nasm;
  return DocSource::Default;
}

uint32_t *DocSourceHighlight(DocSource mode,CDocSettings &s,const char *src,
                             size_t len,uint32_t attr);
