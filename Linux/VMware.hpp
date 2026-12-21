#pragma once

#include <charconv>
#include <stdexcept>
#include <string_view>

static unsigned VMwareCPUCount(std::string_view input)
{
  unsigned cpus=0;
  const auto end=input.data()+input.size();
  const auto parsed=std::from_chars(input.data(),end,cpus);
  if (parsed.ec!=std::errc{} || parsed.ptr!=end || cpus<1 || cpus>128)
    throw std::runtime_error("VMWARE_CPUS must be between 1 and 128");
  return cpus;
}
