#include "BootDVDIns.hpp"
#include "../../../Kernel/KernelB.hpp"

extern "C" void BootHDInsBodyHC();
extern "C" uint64_t BootInsHDRecord(uint8_t drv_let);
extern "C" int64_t BootInsBlkDevType(uint8_t drv_let);

extern "C" void BootHDInsBodyCpp(uint8_t drv_let)
{
  auto &dv=BootInsBuild(drv_let);
  switch (BootInsBlkDevType(dv.drv_let)) {
    case BDT_RAM:
    case BDT_ATA:
      BootInsMove("/Kernel/Kernel.BIN.Z","/Kernel.BIN.C");
      BootInsHDRecord(dv.drv_let);
      break;
    default:
      RaiseHolyC(0);
  }
}

extern "C" void BootHDInsCpp(uint8_t drv_let)
{
  BootInsRun(reinterpret_cast<uintptr_t>(BootHDInsBodyHC),drv_let);
}
