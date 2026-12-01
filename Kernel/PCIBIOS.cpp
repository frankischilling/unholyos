#include "KernelB.hpp"

extern "C" bool FarCall32(uint32_t entry);

static uint64_t PCILock()
{
  auto flags=GetRFlags();
  asm volatile("cli" ::: "memory");
  while (__atomic_fetch_or(&sys_semas[SEMA_FAR_CALL32].flags,1,__ATOMIC_ACQUIRE)&1)
    _YIELD();
  return flags;
}

static void PCIUnlock(uint64_t flags)
{
  __atomic_fetch_and(&sys_semas[SEMA_FAR_CALL32].flags,~uint64_t{1},__ATOMIC_RELEASE);
  SetRFlags(flags);
}

static uint32_t PCIConfig(uint32_t service,int64_t bus,int64_t dev,int64_t fun,int64_t rg,int64_t val=0)
{
  auto flags=PCILock();
  C32_EAX=service;
  C32_EBX=(uint32_t(bus)<<8)+(uint32_t(dev)<<3)+uint32_t(fun);
  C32_EDI=rg;
  if (service>=0xB10B)
    C32_ECX=val;
  uint32_t res=FarCall32(SYS_PCI_SERVICES) ? C32_ECX : UINT32_MAX;
  PCIUnlock(flags);
  return res;
}

extern "C" uint8_t PCIReadU8(int64_t bus,int64_t dev,int64_t fun,int64_t rg)
{
  return PCIConfig(0xB108,bus,dev,fun,rg);
}

extern "C" uint16_t PCIReadU16(int64_t bus,int64_t dev,int64_t fun,int64_t rg)
{
  return PCIConfig(0xB109,bus,dev,fun,rg);
}

extern "C" uint32_t PCIReadU32(int64_t bus,int64_t dev,int64_t fun,int64_t rg)
{
  return PCIConfig(0xB10A,bus,dev,fun,rg);
}

extern "C" void PCIWriteU8(int64_t bus,int64_t dev,int64_t fun,int64_t rg,int64_t val)
{
  PCIConfig(0xB10B,bus,dev,fun,rg,val);
}

extern "C" void PCIWriteU16(int64_t bus,int64_t dev,int64_t fun,int64_t rg,int64_t val)
{
  PCIConfig(0xB10C,bus,dev,fun,rg,val);
}

extern "C" void PCIWriteU32(int64_t bus,int64_t dev,int64_t fun,int64_t rg,int64_t val)
{
  PCIConfig(0xB10D,bus,dev,fun,rg,val);
}

extern "C" int64_t PCIClassFind(int64_t class_code,int64_t n)
{
  auto flags=PCILock();
  C32_EAX=0xB103;
  C32_ESI=n;
  C32_ECX=class_code;
  int64_t res=-1;
  if (FarCall32(SYS_PCI_SERVICES) && !(C32_EAX&0xFF00))
    res=((C32_EBX&0xFF00)<<8)+((C32_EBX&0xF8)<<5)+(C32_EBX&7);
  PCIUnlock(flags);
  return res;
}
