%include "Kernel/KernelA.inc"

GLOBAL PCIRepHC,MemBIOSRepHC,MemPageRepHC
EXTERN PCIRep,MemBIOSRep,MemPageRep
EXTERN PCILookUpSingle,PCILookUpDevs
GLOBAL PCILookUpSingleHC,PCILookUpDevsHC

SECTION .text
BITS 64

HOLYC_CPP PCILookUpSingleHC,PCILookUpSingle,5
HOLYC_CPP PCILookUpDevsHC,PCILookUpDevs,0
HOLYC_CPP PCIRepHC,PCIRep,0
HOLYC_CPP MemBIOSRepHC,MemBIOSRep,0
HOLYC_CPP MemPageRepHC,MemPageRep,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
