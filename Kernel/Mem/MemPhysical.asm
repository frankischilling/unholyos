%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL Mem32DevInsHC,Mem32DevInitHC,Mem32DevAllocHC,Mem32DevFreeHC
GLOBAL Mem64DevAllocHC,Mem64DevFreeHC,UncachedAliasAllocHC,BIOSTotalMemHC,Scale2MemHC
EXTERN Mem32DevIns,Mem32DevInit,Mem32DevAlloc,Mem32DevFree
EXTERN Mem64DevAlloc,Mem64DevFree,UncachedAliasAlloc,BIOSTotalMem,Scale2Mem

SECTION .text
BITS 64
HOLYC_CPP Mem32DevInsHC,Mem32DevIns,1,1
HOLYC_CPP Mem32DevInitHC,Mem32DevInit,0
HOLYC_CPP Mem32DevAllocHC,Mem32DevAlloc,2
HOLYC_CPP Mem32DevFreeHC,Mem32DevFree,1
HOLYC_CPP Mem64DevAllocHC,Mem64DevAlloc,1
HOLYC_CPP Mem64DevFreeHC,Mem64DevFree,2
HOLYC_CPP UncachedAliasAllocHC,UncachedAliasAlloc,0
HOLYC_CPP BIOSTotalMemHC,BIOSTotalMem,0
HOLYC_CPP Scale2MemHC,Scale2Mem,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
