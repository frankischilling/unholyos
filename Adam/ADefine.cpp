#include "../Kernel/KernelB.hpp"

extern "C" const uint8_t COREAP_16BIT_INIT[], COREAP_16BIT_INIT_END[];

bool LoadDocDefines()
{
  const auto *bfh=reinterpret_cast<const CBinFile *>(uintptr_t(MEM_BOOT_BASE)-
                                                     sizeof(CBinFile));
  const auto kernel=reinterpret_cast<uintptr_t>(bfh);
  const auto days=F64DivBits(F64FromI64(int64_t(Now()-Str2DateCpp("8/1/2003"))),
                             F64FromI64(int64_t{1}<<32));
  const auto years=F64DivBits(days,__builtin_bit_cast(uint64_t,365.24225));
  const struct {
    const char *name,*format;
    uint64_t value;
  } defs[]{
    {"DD_TEMPLEOS_AGE","%0.1f",years},
    {"DD_KERNEL","%08X",kernel},
    {"DD_KERNEL_END","%08X",kernel+bfh->file_size-1},
    {"DD_MP_VECT","%08X",MP_VECT_ADDR},
    {"DD_MP_VECT_END","%08X",MP_VECT_ADDR+
        uintptr_t(COREAP_16BIT_INIT_END)-uintptr_t(COREAP_16BIT_INIT)-1},
    {"DD_SYS_FIXED_AREA_BASE","%08X",SYS_FIXED_AREA},
    {"DD_SYS_FIXED_AREA_END","%08X",SYS_FIXED_AREA+sizeof(CSysFixedArea)-1},
    {"DD_MEM_HEAP_BASE","%08X",MEM_HEAP_BASE},
    {"DD_MEM_HEAP_LIMIT","%08X",MEM_HEAP_LIMIT},
    {"DD_MEM_MIN_MEG","%dMeg",MEM_MIN_MEG},
    {"DD_UNCACHED_ALIAS","%010X",dev.uncached_alias},
    {"DD_PHYSICAL_SPACE_END","%010X",MEM_PHYSICAL_SPACE-1},
    {"DD_MAPPED_SPACE_END","%010X",MEM_MAPPED_SPACE-1},
    {"DD_JIFFY_HZ","%dHz",JIFFY_FREQ},
  };
  if (!DefineLoadCpp("DD_TEMPLEOS_LOC","80,849",nullptr))
    return false;
  char buf[32];
  for (const auto &def : defs)
    if (!DefineLoadCpp(def.name,StrPrintJoin(buf,def.format,1,&def.value),nullptr))
      return false;
  return true;
}
