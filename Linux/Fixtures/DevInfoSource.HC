I64 dev_old_pci=&PCIRep,dev_old_bios=&MemBIOSRep,dev_old_page=&MemPageRep;

#include "::/Adam/DevInfo.HC"

"Compiled reports %d\n",dev_old_pci!=&PCIRep && dev_old_bios!=&MemBIOSRep &&
      dev_old_page!=&MemPageRep;
#include "/DevInfoProbe.HC"
