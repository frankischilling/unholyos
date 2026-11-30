#include "KernelB.hpp"

extern "C" bool FarCall32(uint32_t entry);

static uint32_t PCIRead(uint16_t fn, uint8_t bus, uint8_t device,
                        uint8_t function, uint8_t reg)
{
  CMemLock lock(sys_semas[SEMA_FAR_CALL32].flags);
  C32_EAX = fn;
  C32_EBX = (uint32_t{bus} << 8) | (uint32_t{device} << 3) | function;
  C32_EDI = reg;
  return FarCall32(SYS_PCI_SERVICES) ? C32_ECX : UINT32_MAX;
}

uint8_t PCIReadU8(uint8_t bus, uint8_t device, uint8_t function, uint8_t reg)
{
  return PCIRead(0xB108, bus, device, function, reg);
}

uint16_t PCIReadU16(uint8_t bus, uint8_t device, uint8_t function, uint8_t reg)
{
  return PCIRead(0xB109, bus, device, function, reg);
}

uint32_t PCIReadU32(uint8_t bus, uint8_t device, uint8_t function, uint8_t reg)
{
  return PCIRead(0xB10A, bus, device, function, reg);
}

int32_t PCIClassFind(uint32_t class_code, uint16_t index)
{
  CMemLock lock(sys_semas[SEMA_FAR_CALL32].flags);
  C32_EAX = 0xB103;
  C32_ECX = class_code;
  C32_ESI = index;
  if (!FarCall32(SYS_PCI_SERVICES) || (C32_EAX & 0xFF00))
    return -1;
  return ((C32_EBX & 0xFF00) << 8) | ((C32_EBX & 0xF8) << 5) | (C32_EBX & 7);
}
