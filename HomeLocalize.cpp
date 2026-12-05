#include "HomeSys.hpp"
#include "Kernel/KernelB.hpp"

#include <bit>

void HomeLocalize()
{
  KbdTypeMaticCpp(0);
  local_time_offset={};
  ms_hard.scale.x=ms_hard.scale.y=std::bit_cast<uint64_t>(0.5);
  ms_hard.scale.z=std::bit_cast<uint64_t>(1.0);
  const auto prescale=[](int64_t pos,uint64_t scale) {
    return F64ToI64(F64DivBits(F64FromI64(pos),scale),0x0C00);
  };
  ms_hard.prescale.x=prescale(ms_hard.pos.x,ms_hard.scale.x);
  ms_hard.prescale.y=prescale(ms_hard.pos.y,ms_hard.scale.y);
  ms_hard.prescale.z=prescale(ms_hard.pos.z,ms_hard.scale.z);
}
