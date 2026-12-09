#include "BootDVDIns.hpp"
#include "../../../Kernel/KernelB.hpp"

extern "C" int64_t CmpCpp(const char *filename,const char *map_name,
                          const char *out_name,uint8_t mapfile_drv_let);
extern "C" uint64_t BootInsDrv(uint8_t drv_let);
extern "C" void BootInsPutExcept(uint8_t catch_it);
extern "C" void BootInsBeep(int8_t ona,uint8_t busy);
extern "C" void BootDVDInsBodyHC();
extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);

static void BootInsCheckProject(const char *path)
{
  size_t size=0;
  auto *src=FileReadCpp(path,&size,nullptr);
  const bool present=src && size;
  Free(src);
  if (!present) {
    const uint64_t arg=reinterpret_cast<uintptr_t>(path);
    PrintCpp("Cannot read installer project: %s\n",1,&arg);
    RaiseHolyC(0);
  }
}

static void MakeAll()
{
  BootInsCheckProject("/Compiler/Compiler.PRJ.Z");
  BootInsCheckProject("/Kernel/Kernel.PRJ.Z");
  if (CmpCpp("/Compiler/Compiler","Compiler",nullptr,':') ||
      CmpCpp("/Kernel/Kernel","Kernel",nullptr,':'))
    RaiseHolyC(0);
}

CDrv &BootInsBuild(uint8_t drv_let)
{
  if (!BootInsDrv(drv_let))
    RaiseHolyC(0);
  auto &dv=*CurrentTask()->cur_dv;
  MakeAll();
  return dv;
}

void BootInsRun(uintptr_t body,uint8_t drv_let)
{
  if (!CallHolyC1Checked(body,drv_let)) {
    BootInsPutExcept(true);
    BootInsBeep(62,false);
  }
}

extern "C" void BootDVDInsBodyCpp(uint8_t drv_let)
{
  BootInsBuild(drv_let);
  BootInsMove("/Kernel/Kernel.BIN.Z","/0000Boot/0000Kernel.BIN.C");
}

extern "C" void BootDVDInsCpp(uint8_t drv_let)
{
  BootInsRun(reinterpret_cast<uintptr_t>(BootDVDInsBodyHC),drv_let);
}
