Bool pci_probe_locked,pci_reader_ready;

U0 PCIProbeHold(U8 *)
{
  while (LBts(&sys_semas[SEMA_FAR_CALL32],0))
    Yield;
  pci_probe_locked=TRUE;
  while (!pci_reader_ready)
    Yield;
  LBtr(&sys_semas[SEMA_FAR_CALL32],0);
}

U0 PCIBIOSProbe()
{
  U32 saved,route,id,service;
  I64 res=0,loc,b,d,f,flags;
  CTask *holder;
  if (sys_pci_busses==1 && sys_PCIBIOS_service_dir && sys_pci_services && !FarCall32(NULL))
    res|=1;
  if (PCIReadU8(0,0,0,0)==0x86 && PCIReadU16(0,0,0,0)==0x8086 &&
      PCIReadU32(0,0,0,0)==0x12378086)
    res|=2;
  loc=PCIClassFind(0x030000,0);
  if (loc>=0) {
    b=loc.u8[2]; d=loc.u8[1]; f=loc.u8[0];
    id=PCIReadU32(b,d,f,0);
    if (PCIReadU32(b,d,f,8)>>8==0x030000 && PCIClassFind(0x030000,1)==-1)
      res|=4;
    if (d && PCIReadU32(b,d-1,f+8,0)==id)
      res|=8;
    // The interrupt-line byte is writable on the emulated VGA device.
    saved=PCIReadU32(b,d,f,0x3C);
    route=saved^0x5A;
    PCIWriteU8(b,d,f,0x3C,route);
    if (PCIReadU32(b,d,f,0x3C)==route) res|=16;
    PCIWriteU16(b,d,f,0x3C,saved);
    if (PCIReadU32(b,d,f,0x3C)==saved) res|=32;
    PCIWriteU32(b,d,f,0x3C,route);
    if (PCIReadU32(b,d,f,0x3C)==route) res|=64;
    PCIWriteU32(b,d,f,0x3C,saved);
  }
  flags=GetRFlags;
  CLI
  service=sys_pci_services;
  sys_pci_services=0;
  if (PCIReadU8(0,0,0,0)==0xFF && PCIReadU16(0,0,0,0)==0xFFFF &&
      PCIReadU32(0,0,0,0)==0xFFFFFFFF && PCIClassFind(0,0)==-1)
    res|=128;
  PCIWriteU32(0,0,0,0x120,0x87654321);
  if (c32_eax==0xB10D && !c32_ebx && c32_edi==0x120 &&
      c32_ecx==0x87654321 && !(GetRFlags&0x200))
    res|=256;
  sys_pci_services=service;
  SetRFlags(flags);
  pci_probe_locked=FALSE;
  pci_reader_ready=FALSE;
  holder=Spawn(&PCIProbeHold,,,Gs->num,Fs);
  while (!pci_probe_locked)
    Yield;
  pci_reader_ready=TRUE;
  if (PCIReadU32(0,0,0,0)==0x12378086 && !((GetRFlags^flags)&0x200))
    res|=512;
  DeathWait(&holder);
  "PCI BIOS %X DONE\n",res;
}

PCIBIOSProbe;
